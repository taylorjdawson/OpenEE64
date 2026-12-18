"""Offline macOS v2 regression. Compile the real recorder and game RNG in a small driver."""
import contextlib
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import runtime_trace as trace


def rng_body(signature):
    text = (ROOT / "src/Low-Level Engine/Graphics Engine/GEBitmap.cpp").read_text()
    start = text.index(signature)
    return text[start:text.index("\n}", start) + 2]


COMMON = r"""
#include "RuntimeTrace.inl"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <time.h>
#include <thread>
#include <vector>
#include <sys/resource.h>
#include <signal.h>
struct URandom {
    uint32_t mSeed=1, mMultiplier=214013, mIncrement=2531011, mModulus=0x80000000;
    double Generate();
    // Model calls from other game units. Inlining lets Clang specialize
    // the benchmark for a known modulus and remove the division.
    __attribute__((noinline)) unsigned long NextInSeries();
};
""" + rng_body("double URandom::Generate()") + "\n" + rng_body("unsigned long URandom::NextInSeries()")

BENCH = COMMON + r"""
int main() {
    EE_TRACE_SESSION();
    URandom g;
    std::vector<uint64_t> costs;
    costs.reserve(12000);
    for (unsigned pt=0; pt<12000; ++pt) {
        auto start = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
        EE_TRACE(EETrace::emit(EETrace::Batch, pt, pt==0, 1, 1, 1, pt));
        if (!pt) {
            EE_TRACE(EETrace::emit(EETrace::LocalChecksum, 0, 777, 2, 0, 0, 0));
        }
        EE_TRACE(EETrace::input(1, 2, pt));
        EE_TRACE(EETrace::boundary(EETrace::Before, pt, &g, g.mSeed));
        for (int i=0; i<64; ++i) g.NextInSeries();
        EE_TRACE(EETrace::boundary(EETrace::After, pt+1, &g, g.mSeed));
        costs.push_back(clock_gettime_nsec_np(CLOCK_UPTIME_RAW)-start);
    }
    std::sort(costs.begin(), costs.end());
    printf("%u %llu %llu %llu %llu\n",g.mSeed,costs[6000],costs[11400],costs[11880],costs.back());
}
"""


def benchmark(root, flags, env):
    seeds = set()
    for name in ("compiled-out", "disabled", "detail", "summary"):
        exe = root / ("baseline" if name == "compiled-out" else "instrumented")
        if not exe.exists():
            extra = ["-DEE_NO_RUNTIME_TRACE"] if name == "compiled-out" else []
            subprocess.run([*flags, *extra, "-o", exe], input=BENCH, text=True, check=True)
        local = env.copy()
        if name in ("detail", "summary"):
            local.update(EE_RUNTIME_TRACE=str(root), EE_TRACE_PLAN="2:0:11999:0:11999:0:0",
                         EE_TRACE_MODE=name)
        result = subprocess.check_output([exe], env=local, text=True).split()
        seeds.add(result[0])
        print(name, "ns p50/p95/p99/max", *result[1:])
        if name == "detail":
            capture = trace.read(root / "capture-1.eet")
            assert not capture.errors and all(step["after_draws"] == 64 for step in capture.steps.values())
        elif name == "summary":
            capture = trace.read(root / "capture-2.eet")
            assert not capture.errors and capture.totals()[0] == 12000 and capture.totals()[-1] == 48001
        else:
            assert not list(root.glob("*.eet"))
    assert len(seeds) == 1


SOURCE = COMMON + r"""
int main(int argc, char** argv) {
    using namespace EETrace;
    assert(argc == 2);
    char mode = *argv[1];
    errno = 47;
    Session session;
    assert(errno == 47);
    assert(active == (mode != 'D'));
    assert(!getenv("EE_RUNTIME_TRACE"));
    URandom g, other;
    bool host = mode == 'H';
    emit(LoadBegin);
    emit(LoadEnd);
    for (unsigned pt=10; pt<=12; ++pt) {
        emit(Batch, pt+9, pt==10, 1, 2, 2, pt);
        if (pt == 10) {
            emit(LocalChecksum, 19, 777, host ? 1 : 2, 0, 0, pt);
            if (host) {
                emit(PeerChecksum, 19, 777, 1);
                emit(PeerChecksum, 19, 777, 2);
            }
        }
        EE_TRACE(input(1, 2, pt));
        EE_TRACE(input(mode=='M' && pt==11 ? 4 : 3, 2, pt));
        EE_TRACE(boundary(Before, pt, &g, g.mSeed));
        double first = g.Generate();
        other.Generate();
        auto next = g.NextInSeries();
        if (pt == 10) {
            assert(first == 2745024.0 / 2147483648.0);
            assert(next == 1210316419);
        }
        EE_TRACE(boundary(After, pt+1, &g, g.mSeed));
    }
    printf("seed=%u\n",g.mSeed);
    emit(SaveBegin);
    emit(SaveEnd, mode == 'E' ? 9 : 0);
    emit(Disconnect);
    emit(DisconnectResult);
    if (mode == 'X') {
        while (recorder->tail != recorder->head) usleep(1000);
        _exit(0);
    }
    if (mode == 'P') {
        sleep(11);
    }
    if (mode == 'F' || mode == 'Z') {
        while (recorder->tail != recorder->head) usleep(1000);
        rlim_t limit = (2+recorder->tail.load())*64+(mode == 'F' ? 3 : 0);
        rlimit limits = {limit,limit};
        signal(SIGXFSZ, SIG_IGN);
        assert(!setrlimit(RLIMIT_FSIZE, &limits));
    }
    if (mode == 'S') {
        // A stalled sink consumes nothing. Fill the real queue without a reader.
        auto* slow = new Recorder;
        for (unsigned i=0; i<Capacity+5; ++i) slow->enqueue(Before,i,0,0,0,0,0);
        assert(slow->lost == 5 && slow->head == Capacity && slow->queue[0].pt == 0);
        delete slow;
    }
    if (mode == 'L') {
        recorder->busy.test_and_set();
        emit(Disconnect);
        recorder->busy.clear();
    }
    if (mode == 'T') {
        std::vector<std::thread> writers;
        for (int i=0; i<4; ++i)
            writers.emplace_back([]{ for (int j=0; j<30000; ++j) emit(WaitTimeout); });
        for (auto& writer : writers) writer.join();
    }
    if (mode == 'W') {
        while (active) {
            if (recorder->head-recorder->tail > Capacity/2) usleep(1000);
            else emit(WaitTimeout);
        }
    }
}
"""


def compare(left, right, result, message=""):
    with contextlib.redirect_stdout(io.StringIO()) as output:
        actual = trace.compare(left, right)
    assert actual == result and message in output.getvalue(), (left.errors, right.errors, output.getvalue())


def records(path):
    raw = path.read_bytes()
    return [raw[n:n+64] for n in range(0, len(raw), 64)]


def change(raw, field, value):
    data = list(trace.RECORD.unpack(raw))
    data[field] = value
    data[-1] = trace.integrity(trace.RECORD.pack(*data)[:-4])
    return trace.RECORD.pack(*data)


def main(root):
    exe = root / "offline"
    flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"] if "--sanitize" in sys.argv else []
    if "--threads" in sys.argv:
        flags = ["-fsanitize=thread"]
    command = ["clang++", "-std=c++17", "-O2", "-Wall", "-Werror", *flags,
                    "-I", ROOT / "include", "-I", ROOT / "src/Empire Earth/Empire Earth",
                    "-x", "c++", "-"]
    subprocess.run([*command, "-o", exe], input=SOURCE, text=True, check=True)
    env = dict(os.environ, EE_TRACE_MANIFEST="a1"*32, EE_TRACE_LINKS="1")
    env.pop("EE_RUNTIME_TRACE", None)
    env.pop("EE_TRACE_MODE", None)

    def run(mode, folder=None, plan=None, status="Trace closed"):
        local = env.copy()
        if folder:
            folder.mkdir(mode=0o700, exist_ok=True)
            local.update(EE_RUNTIME_TRACE=str(folder), EE_TRACE_PLAN=plan or
                         ("1" if mode == "H" else "2") + ":10:12:19:21:1:1")
        result = subprocess.run([exe, mode], env=local, capture_output=True, text=True, timeout=40)
        assert result.returncode == 0 and status in result.stderr, result
        assert str(root) not in result.stderr
        return result.stdout

    if "--bench" in sys.argv:
        benchmark(root, command, env)
    seed = run("D", status="")
    run("S", root / "stalled")
    if "--stall" in sys.argv:
        run("P", root / "pause")
        paused = trace.read(root / "pause/capture-1.eet")
        assert not paused.errors and ("no_progress", 13, 10) in paused.context
    pair = root / "pair"
    assert run("H", pair) == run("C", pair) == seed
    host_file, client_file = sorted(pair.iterdir())
    assert all(p.stat().st_mode & 0o777 == 0o600 for p in pair.iterdir())
    run("D", pair, status="failed to start")
    invalid = root / "invalid"
    run("D", invalid, "bad", "failed to start")
    link = root / "link"
    link.symlink_to(invalid)
    run("D", link, status="failed to start")
    invalid.chmod(0o755)
    run("D", invalid, status="failed to start")
    assert not list(invalid.iterdir())
    host, client = map(trace.read, (host_file, client_file))
    assert host.steps[10]["after_draws"] == 2
    assert host.steps[10]["inputs"] == [(19, 1, 2), (19, 3, 2)]
    compare(host, client, 0)
    cli = [sys.executable, "-IB", ROOT / "tools/runtime_trace.py", host_file]
    report = subprocess.check_output([*cli, client_file], text=True)
    assert "fields agree" in report and "steps=3" in report
    assert str(root) not in report and "1210316419" not in report and "777" not in report
    assert subprocess.run([*cli, host_file], capture_output=True).returncode == 2
    compare(host, host, 2)
    for detail in (None, 10):
        a, b = (root / f"{role}-{detail}" for role in ("host", "client"))
        assert trace.private_summary(host, a, detail) == trace.private_summary(client, b, detail) == 0
        assert a.stat().st_mode & 0o777 == 0o600
        assert trace.private_summary(host, b, detail, compare_peer=True) == 0
        assert trace.private_summary(client, a, detail, compare_peer=True) == 0
        assert trace.private_summary(host, a, detail, compare_peer=True) == 2
        a.write_bytes(a.read_bytes()[:-5])
        assert trace.private_summary(client, a, detail, compare_peer=True) == 2
        assert "1210316419" not in a.read_text()
        assert ("10 after_draws " in a.read_text()) == (detail == 10)
    for mode, status in (("M", "closed"), ("E", "closed"), ("X", "active"), ("F", "failed"), ("Z", "failed"),
                         ("L", "dropped=1"), ("T", "closed"), ("W", "size limit")):
        directory = root / mode
        run(mode, directory, status=status)
        path = directory / "capture-1.eet"
        if mode == "W":
            assert path.stat().st_size == 32*1024*1024
            with path.open("rb") as stream:
                stream.seek(-64, 2)
                end = trace.RECORD.unpack(stream.read())
                assert end[2] == 18 and end[6] == 1
            continue
        other = trace.read(path)
        if mode == "T":
            assert other.footer[0] == host.footer[0] - 2 + 120000
        compare(host, other, 1 if mode in "ME" else 2,
                {"M": "PT 11 inputs", "E": "save/load"}.get(mode, ""))
        if mode == "M":
            assert trace.private_summary(other, root / "changed", 10) == 0
            assert trace.private_summary(host, root / "changed", 10, compare_peer=True) == 1
        if mode == "L":
            assert other.footer[2] == 1
        if mode in "XFZ":
            assert other.footer is None
    temp = root / "damage"

    def edit(rows):
        temp.write_bytes(b"".join(rows))
        return trace.read(temp)

    left, right = records(host_file), records(client_file)
    for mutate in (lambda r: r[1:], lambda r: r[:-1], lambda r: r[5:] + r[:5],
                   lambda r: r[:6] + r[7:], lambda r: r + r[-1:],
                   lambda r: r[:-1]+[r[-1][:-1]], lambda r: [change(r[0], 3, 9)] + r[1:],
                   lambda r: [change(r[0], 4, 13)] + r[1:],
                   lambda r: r[:1]+[change(r[1], 5, 22)]+r[2:],
                   lambda r: [b"torn"+r[0][4:]]+r[1:]):
        compare(edit(mutate(left)), edit(mutate(right)), 2)
    # Repair sequence and totals so that only semantic coverage can detect these cuts.
    def reseal(rows):
        peak = min(trace.RECORD.unpack(rows[-1])[8], len(rows)-3)
        rows[-1] = change(change(rows[-1], 4, len(rows)-3), 8, peak)
        return edit([change(row, 0, j) for j, row in enumerate(rows)])

    for kind in (2, 3, 4, 5, 6, 7, 13, 14, 15, 16):
        i = next(i for i, row in enumerate(left) if trace.RECORD.unpack(row)[2] == kind)
        compare(reseal(left[:i] + left[i+1:]), client, 2)

    def without_checksums(rows):
        result = []
        for row in rows:
            kind = trace.RECORD.unpack(row)[2]
            if kind not in (5, 7):
                result.append(change(row, 5, 0) if kind == 4 else row)
        return reseal(result)

    compare(without_checksums(left), without_checksums(right), 2, "absent coverage")

    def without_step(rows, pt):
        # Remove a complete batch, including its step and all inputs, on both peers.
        begin = next(i for i, row in enumerate(rows) if trace.RECORD.unpack(row)[2:4] == (4, pt))
        end = next(i for i, row in enumerate(rows) if trace.RECORD.unpack(row)[2:4] == (3, pt+1))
        cut = rows[:begin] + rows[end+1:]
        if pt == 12:
            cut[begin:] = [change(row, 3, 12) for row in cut[begin:]]
            cut[-1] = change(change(cut[-1], 9, 12), 10, 20)
        return reseal(cut)

    for pt in (10, 11, 12):
        a, b = without_step(left, pt), without_step(right, pt)
        assert {"CT coverage", "PT coverage"} <= a.errors & b.errors
        compare(a, b, 2)
        compare(host, b, 2, "uneven")
    # A valid segment from a shorter plan still cannot certify the longer peer.
    short = right[:1] + [change(right[1], 5, 20)] + right[2:]
    short[0] = change(short[0], 4, 11)
    shorter = without_step(short, 12)
    assert not shorter.errors
    compare(host, shorter, 2, "uneven")
    for kind, field, value, status, note in (
            (0, 6, 0, 2, "manifest"), (7, 5, 888, 1, "response difference"),
            (5, 5, 888, 1, "CT checksum 19"), (3, 5, 9, 1, "after_draws"),
            (2, 3, 11, 2, "Inconclusive"), (4, 4, 20, 2, "Inconclusive"),
            (13, 3, 12, 2, "Inconclusive"), (18, 8, 4096, 2, "Inconclusive"),
            (18, 12, 1, 2, "Inconclusive")):
        i = next(i for i, row in enumerate(left) if trace.RECORD.unpack(row)[2] == kind)
        rows = left.copy()
        rows[i] = change(rows[i], field, value)
        compare(edit(rows), client, status, note)
    i = next(i for i, row in enumerate(right) if trace.RECORD.unpack(row)[2] == 2)
    right[i] = change(right[i], 4, 42)
    compare(host, edit(right[:-1]), 2, "PT 10 seed")
    compare(host, edit(right), 1, "PT 10 seed")
    print("runtime trace v2 passed", flags)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        main(Path(tmp))
