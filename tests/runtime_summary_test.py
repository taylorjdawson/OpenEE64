"""Offline macOS retention checks. Accelerate four hours at 20 PT/s without launching the game."""
import contextlib
import hashlib
import io
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import runtime_trace as trace

STEPS = 4 * 3600 * 20
SOURCE = r"""
#include "RuntimeTrace.inl"
#include <cassert>

int main(int argc, char** argv) {
    using namespace EETrace;
    assert(argc == 3);
    char mode = argv[1][0];
    unsigned steps = atoi(argv[2]);
    Session session;
    if (mode == 'D') {
        assert(!active);
        return 0;
    }
    if (mode == 'V') {
        assert(active && !recorder->summary);
        return 0;
    }
    assert(active && recorder->summary && !getenv("EE_TRACE_MODE"));
    const bool host = mode == 'H' || mode == 'R' || mode == 'U' || mode == 'O';
    unsigned seed = 0x5678abcd, delayed = 0;
    emit(LoadBegin);
    emit(LoadEnd);
    for (unsigned pt = 0; pt < steps; ++pt) {
        // Accelerated fixture only. Never add waiting to the game producers.
        if (pt % 128 == 0)
            while (recorder->head - recorder->tail > Capacity - 4096) usleep(1000);
        if (pt % 4 == 0) {
            unsigned ct = 100 + pt / 4;
            if (delayed && mode != 'U')
                emit(PeerChecksum, delayed, delayed * 7 + (mode == 'R'), 2);
            delayed = 0;
            bool request = ct % 5 == 0 || mode == 'O';
            unsigned inputs = 2 + (ct % 10 == 0 ? 10 : 0);
            if (mode == 'K' && (ct == 100 || ct == 101))
                request = !request;
            emit(Batch, ct, request, 4, inputs + host, host ? 52 : 7, pt);
            if (request) {
                if (host) {
                    emit(PeerChecksum, ct, ct * 7, 1);
                    if (mode != 'O')
                        delayed = ct;
                }
                emit(LocalChecksum, ct, ct * 7, host ? 1 : 2, 0, 0, pt);
            }
            for (unsigned j = 0; j < inputs; ++j)
                input(mode == 'M' && pt == 20 && j == 1 ? 99 : j + 1, 1 + j % 2, pt);
            if (host)
                emit(Input, 256, 0, 0, 0, 0, pt);
        }
        if (pt && pt % 6000 == 0) {
            emit(SaveBegin);
            emit(SaveEnd, mode == 'E' ? 9 : 0);
        }
        boundary(Before, pt, &seed, seed);
        seed = seed * 1664525u + 1013904223u;
        interval.draws = 1;
        boundary(After, pt+1, &seed, seed);
    }
    if (delayed && mode != 'U')
        emit(PeerChecksum, delayed, delayed * 7, 2);
    emit(Disconnect);
    emit(DisconnectResult);
    if (mode == 'X') {
        while (recorder->tail != recorder->head) usleep(1000);
        _exit(0);
    }
    if (mode == 'W') {
        while (active) {
            if (recorder->head - recorder->tail > Capacity - 256)
                usleep(1000);
            else
                emit(WaitTimeout);
        }
    }
    if (mode == 'L') {
        recorder->busy.test_and_set();
        emit(WaitTimeout);
        recorder->busy.clear();
    }
}
"""


def first_block():
    """Independent canonical encoding, including a restore before the first batch."""
    h = hashlib.sha256(b"OpenEE64/EES1/block" + bytes.fromhex("a1"*32) + struct.pack("<I", 0))

    def add(kind, pt, a=0, b=0, c=0):
        h.update(struct.pack("<5I", kind, pt, a, b, c))

    add(15, 0xffffffff)
    add(16, 0xffffffff)
    seed = 0x5678abcd
    for pt in range(1024):
        count = 0
        if not pt % 4:
            ct = 100 + pt//4
            add(4, pt, ct, int(not ct % 5), 4)
            if not ct % 5:
                add(5, pt, ct, ct*7)
            count = 2 if ct % 10 else 12
            for i in range(count):
                add(6, pt, i+1, 1+i % 2, i+1)
        add(2, pt, seed, 0, count)
        seed = (seed*1664525 + 1013904223) % (1 << 32)
        add(3, pt+1, seed, 1)
    return h.digest()


def verdict(host, client, expected, phrase=""):
    with contextlib.redirect_stdout(io.StringIO()) as output:
        status = trace.compare(host, client)
    assert status == expected and phrase in output.getvalue(), (host.errors, client.errors, output.getvalue())


def main(root):
    exe = root / "recorder"
    flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"] if "--sanitize" in sys.argv else []
    if "--threads" in sys.argv:
        flags = ["-fsanitize=thread"]
    subprocess.run(["clang++", "-O2", "-std=c++17", "-Wall", "-Werror", *flags,
                    "-I", ROOT / "include", "-I", ROOT / "src/Empire Earth/Empire Earth",
                    "-x", "c++", "-", "-o", exe], input=SOURCE, text=True, check=True)

    # An invalid opt-in must never silently create a detailed capture.
    directory = root / "privacy"
    directory.mkdir(mode=0o700)
    env = dict(os.environ, EE_RUNTIME_TRACE=str(directory), EE_TRACE_MODE="typo",
               EE_TRACE_PLAN="1:0:3:100:100:0:1", EE_TRACE_MANIFEST="a1"*32)
    subprocess.run([exe, "D", "4"], env=env, check=True, capture_output=True)
    assert not list(directory.iterdir())
    env["EE_TRACE_MODE"] = "summary"
    del env["EE_RUNTIME_TRACE"]
    subprocess.run([exe, "D", "4"], env=env, check=True, capture_output=True)
    assert not list(directory.iterdir())

    def record(mode, steps=STEPS):
        folder = root / f"{mode}-{steps}"
        folder.mkdir(mode=0o700)
        role = 1 if mode in "HRUO" else 2
        env = dict(os.environ, EE_RUNTIME_TRACE=str(folder), EE_TRACE_MODE="summary",
                   EE_TRACE_PLAN=f"{role}:0:{steps-1}:100:{99+steps//4}:{(steps-1)//6000}:1",
                   EE_TRACE_MANIFEST="a1"*32)
        run = subprocess.run([exe, mode, str(steps)], env=env, text=True, capture_output=True, timeout=120)
        assert run.returncode == 0 and "Trace active, local summary" in run.stderr, run.stderr
        path = folder / "capture-1.eet"
        assert path.stat().st_mode & 0o777 == 0o600
        assert struct.pack("<I", 0x5678abcd) not in path.read_bytes()
        summary = trace.read(path)
        assert isinstance(summary, trace.Summary)
        return summary, path

    host, hp = record("H")
    client, cp = record("C")
    changed, _ = record("M")
    verdict(host, client, 0, "exact events unavailable")
    cli = [sys.executable, "-IB", ROOT / "tools/runtime_trace.py"]
    report = subprocess.check_output([*cli, hp, cp], text=True)
    assert "exact events unavailable" in report and str(root) not in report
    assert "lost=0" in report and "steps=288000" in report and "a1"*32 not in report
    # Summary and detail sessions consume the same two slots.
    env.update(EE_RUNTIME_TRACE=str(hp.parent), EE_TRACE_MODE="detail")
    subprocess.run([exe, "V", "4"], env=env, check=True, capture_output=True)
    other = hp.parent / "capture-2.eet"
    retained = other.read_bytes()
    assert retained[8:12] == b"EET2"
    env["EE_TRACE_MODE"] = "summary"
    refused = subprocess.run([exe, "D", "4"], env=env, capture_output=True, check=True)
    assert b"failed to start" in refused.stderr and other.read_bytes() == retained
    assert len(list(hp.parent.iterdir())) == 2
    verdict(host, changed, 1, "block starting at PT 0")
    assert host.blocks[1:] != changed.blocks[1:]  # role-specific counts
    assert [h[2] for h in host.blocks[1:]] == [c[2] for c in changed.blocks[1:]]
    assert len(host.blocks) == 282 and host.blocks[-1][1][0] == 256
    assert struct.pack("<8I", *host.blocks[0][2]) == first_block()
    assert hp.stat().st_size == cp.stat().st_size == 36352
    for side in (host, client):
        assert side.totals()[:6] == [288000, 72000, 14400, 216000, 47, 1]
        assert side.totals()[-1] > trace.LIMIT and not side.lost
        side.report()
    print("bytes per four-hour capture", hp.stat().st_size)
    for mode, expected in (("H", 0), ("R", 1), ("U", 2), ("O", 2)):
        a, _ = record(mode, 2048)
        if mode == "H":
            aligned = a
            short, _ = record("C", 2048)
            assert short.blocks[-1][1][0] == 0
        verdict(a, short, expected)
    verdict(host, short, 2)
    shifted, _ = record("K", 2048)
    assert not shifted.errors and shifted.totals() == short.totals()
    verdict(aligned, shifted, 2)
    failed, _ = record("E", 8192)
    control, _ = record("H", 8192)
    verdict(control, failed, 1, "PT 5120")
    crashed, _ = record("X", 8192)
    assert len(crashed.blocks) == 8 and crashed.lost is None
    verdict(control, crashed, 2)
    lost, _ = record("L", 8192)
    assert lost.lost == 1
    verdict(control, lost, 2)
    raw = cp.read_bytes()
    damaged = root / "damaged"
    for content in (raw[128:], raw[:-1], raw[:-64], raw[:-128], raw[:-256], raw+raw[-64:],
                    raw[:128]+raw[256:], raw[:128]+raw[256:384]+raw[128:256]+raw[384:],
                    raw[:200]+b"torn"+raw[204:]):
        damaged.write_bytes(content)
        verdict(host, trace.read(damaged), 2)
    damaged.write_bytes(hp.read_bytes()[:-64])
    verdict(trace.read(damaged), changed, 2, "PT 0")
    assert trace.private_summary(host, root/"blocks") == 0
    assert trace.private_summary(client, root/"blocks", compare_peer=True) == 0
    assert trace.private_summary(changed, root/"blocks", compare_peer=True) == 1
    assert trace.private_summary(host, root/"blocks", compare_peer=True) == 2
    assert trace.private_summary(host, root/"detail", 0) == 2
    assert trace.private_summary(crashed, root/"partial") == 2 and not (root/"partial").exists()
    verdict(host, trace.Capture(), 2, "cannot be mixed")
    if "--capacity" in sys.argv:
        full, path = record("W", 2048)
        assert full.totals()[-1] == trace.SUMMARY_LIMIT and full.lost == 1
        assert path.stat().st_size == 640
        verdict(control, full, 2)
        full.report()
    print("EES1 retention passed", flags)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        main(Path(directory))
