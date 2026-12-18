"""macOS recorder QA for GUI launches, short exits and lost diagnostics sinks."""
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


SOURCE = r"""
#include "RuntimeTrace.inl"
#include <cassert>
#include <signal.h>
int main(int argc, char** argv) {
    using namespace EETrace;
    const char mode = *argv[1];
    if (mode == 'G') {
        close(0);
        close(2);
    }
    signal(SIGPIPE, SIG_DFL);
    signal(SIGXFSZ, SIG_DFL);
    int pipeFlag = fcntl(2, F_GETNOSIGPIPE);
    {
        Session session;
        assert(active == (mode != 'D'));
        if (mode == 'D')
            return 0;
        assert(!getenv("EE_RUNTIME_TRACE") && !getenv("EE_TRACE_PLAN")
               && !getenv("EE_TRACE_MODE") && !getenv("EE_TRACE_MANIFEST"));
        assert(recorder->fd > STDERR_FILENO);
        if (mode == 'G') {
            assert(write(2, "PRIVATE", 7) == -1);
            assert(open("/dev/null", O_RDONLY) == 0);
            assert(open(argv[2], O_WRONLY | O_CREAT | O_EXCL, 0600) == 2);
        }
        if (mode == 'F') {
            rlimit size = {128,128};
            assert(setrlimit(RLIMIT_FSIZE, &size) == 0);
        }
        if (mode == 'M')
            return 0;
        if (mode == 'H' || mode == 'C') {
            emit(LoadBegin);
            emit(LoadEnd);
            emit(Batch, 99, 0, 0, 0, 0, 999);
            emit(SaveBegin);
            emit(SaveEnd);
        }
        emit(Batch, 100, 1, 1, 0, 0, 999);
        emit(LocalChecksum, 100, 5, mode == 'H' ? 1 : 2, 0, 0, 999);
        if (mode == 'H') {
            emit(PeerChecksum, 100, 5, 1);
            emit(PeerChecksum, 100, 5, 2);
        }
        emit(Before, 1, 1, 0, 0, 0, 999);
        if (mode != 'T')
            emit(After, 2, 1, 0, 0, 0, 1000);
        if (mode == 'X') {
            while (recorder->tail != recorder->head) usleep(1000);
            exit(0);  // skips main's automatic objects
        }
    }
    assert(!active && recorder == nullptr);
    if (mode != 'G')
        assert(fcntl(2, F_GETNOSIGPIPE) == pipeFlag);
}
"""


def observations(root, exe, kind):
    folder = root / (kind + "-observe")
    folder.mkdir(mode=0o700)
    env = dict(os.environ, EE_RUNTIME_TRACE=str(folder), EE_TRACE_MODE=kind, EE_TRACE_MANIFEST="ab"*32)

    def run(mode, plan):
        return subprocess.run([exe, mode], env=dict(env, EE_TRACE_PLAN=plan),
                              text=True, check=True, capture_output=True, timeout=5).stderr

    for invalid in ("observe", "3:observe", "1:observe:", "1:4294967295:4294967295:0:1:0:0"):
        assert "failed to start" in run("D", invalid)
    assert not list(folder.iterdir())
    pair = []
    export = folder / "export"
    for role, mode in enumerate("HC", 1):
        assert "observation only" in run(mode, f"{role}:observe")
        path = folder / f"capture-{role}.eet"
        capture = trace.read(path)
        pair.append(capture)
        assert capture.errors == {trace.OBSERVATION}, capture.errors
        with contextlib.redirect_stdout(io.StringIO()) as log:
            capture.report()
            assert trace.private_summary(capture, export) == 2
            assert trace.private_summary(capture, export, compare_peer=True) == 2
        assert not export.exists()
        report = log.getvalue()
        for expected in ("999..", "observed CT 99..100", "saves=1 loads=1", "lost=0", trace.OBSERVATION):
            assert expected in report, report
    with contextlib.redirect_stdout(io.StringIO()):
        assert trace.compare(*pair) == 2
    assert "failed to start" in run("D", "2:observe")
    for mode in "TX":
        folder = root / (kind + "-observe-" + mode)
        folder.mkdir(mode=0o700)
        env["EE_RUNTIME_TRACE"] = str(folder)
        assert "observation only" in run(mode, "2:observe")
        capture = trace.read(folder / "capture-1.eet")
        assert capture.errors > {trace.OBSERVATION}, capture.errors


def main(root):
    exe = root / "session"
    flags = ["-fsanitize=address,undefined", "-fno-sanitize-recover=all"] if "--sanitize" in sys.argv else []
    if "--threads" in sys.argv:
        flags = ["-fsanitize=thread"]
    subprocess.run(["clang++", "-std=c++17", "-O1", "-Wall", "-Werror", *flags,
                    "-I", ROOT / "include", "-I", ROOT / "src/Empire Earth/Empire Earth",
                    "-x", "c++", "-", "-o", exe], input=SOURCE, text=True, check=True)
    for kind in ("detail", "summary"):
        observations(root, exe, kind)
        for mode in "DGFPBMTX":
            folder = root / (kind + mode)
            folder.mkdir(mode=0o700)
            env = dict(os.environ, EE_RUNTIME_TRACE=str(folder), EE_TRACE_MODE=kind,
                       EE_TRACE_MANIFEST="ab"*32, EE_TRACE_PLAN="2:999:999:100:100:0:0")
            if mode == "D":
                alias = root / (kind + "-alias")
                alias.symlink_to(folder)
                env["EE_RUNTIME_TRACE"] = str(alias) + "/"
            extra = root / (kind + "-reused")
            args = [exe, mode, extra]
            if mode in "PB":
                read, write = os.pipe()
                try:
                    if mode == "P":
                        os.close(read)
                    else:
                        os.set_blocking(write, False)
                        try:
                            while True:
                                os.write(write, b"x"*4096)
                        except BlockingIOError:
                            pass
                        os.set_blocking(write, True)
                    subprocess.run(args, env=env, stderr=write, timeout=5, check=True)
                finally:
                    if mode == "B":
                        os.close(read)
                    os.close(write)
            else:
                subprocess.run(args, env=env, timeout=5, check=True, capture_output=True)
            if mode == "D":
                assert not list(folder.iterdir())
                continue
            path = folder / "capture-1.eet"
            capture = trace.read(path)
            assert bool(capture.errors) == (mode in "FMTX"), (mode, capture.errors)
            if mode == "G":
                assert b"PRIVATE" not in path.read_bytes() and extra.stat().st_size == 0
            if mode == "F":
                assert path.stat().st_size == 128
        print(kind, "session checks passed", flags)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        main(Path(directory))
