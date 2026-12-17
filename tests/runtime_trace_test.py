"""macOS offline regression. No game, game files, or networking required."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import runtime_trace as trace

# Exercise the actual RNG advances and unlink writes against controlled nodes.
def body(file, signature):
    text = (ROOT / "src" / file).read_text()
    start = text.index(signature)
    return text[start:text.index("\n}", start) + 2]


rng = "Low-Level Engine/Graphics Engine/GEBitmap.cpp"
unit = "RTS Engine/Units/RTSUnit.cpp"
source = r"""
#include "lle/RuntimeTrace.h"
#include <cassert>
#include <thread>
#include <vector>
#include <cstdio>
struct URandom {
    uint32_t mSeed=1, mMultiplier=214013, mIncrement=2531011, mModulus=0x80000000;
    double Generate();
    unsigned long NextInSeries();
};
struct RTSUnit;
struct Node { RTSUnit *mNext=nullptr, *mPrev=nullptr; };
struct RTSUnit {
    RTSUnit *mNext=nullptr, *mPrevious=nullptr;
    Node node;
    Node* mTileNode=&node;
    unsigned mUnitID=42;
    void InsertAfter(RTSUnit*);
    void Link(RTSUnit*);
    void RemoveFromList();
    void Unlink();
};
struct RTSDummyUnit { RTSUnit* mFirst; };
RTSDummyUnit* RTSDummyHead(RTSUnit*) { return nullptr; }
""" + "\n".join([body(rng, "double URandom::Generate()"),
                body(rng, "unsigned long URandom::NextInSeries()"),
                body(unit, "void RTSUnit::InsertAfter("),
                body(unit, "void RTSUnit::Link("),
                body(unit, "void RTSUnit::RemoveFromList()"),
                body(unit, "void RTSUnit::Unlink()")]) + r"""
int main(int argc, char** argv) {
    using namespace EETrace;
    auto& r = recorder();
    if (argc == 1) { assert(r.fd == -1); return 0; }
    assert(r.fd >= 0);
    URandom g, other;
    boundary(10, &g, g.mSeed);
    double first = g.Generate();
    other.Generate();
    assert(first == 2745024.0 / 2147483648.0);
    assert(g.NextInSeries() == 1210316419);
    input(1, 2);
    input(argc == 3 ? 4 : 3, 2);
    boundary(11, &g, g.mSeed);
    r.emit(LocalChecksum, 19, 777, argc);
    RTSUnit u, v;
    unit(Reset, &u, 0);
    u.mNext = &v;
    v.mPrevious = &u;
    u.RemoveFromList();
    assert(!v.mPrevious);
    u.mNext = &v;
    u.RemoveFromList();
    u.node.mNext = &v;
    u.Unlink();
    assert(!u.node.mNext);
    RTSUnit w;
    v.mNext = &w;
    u.InsertAfter(&v);
    assert(w.mPrevious == &u);
    v.node.mNext = &w;
    u.Link(&v);
    assert(w.node.mPrev == &u);
    unit(Reset, &u, 0);
    for (int i=0; i<100; ++i) unit(TileLink, &u, 42);
    r.emit(SaveBegin);
    if (argc == 4) {
        std::vector<std::thread> threads;
        for (int i=0; i<4; ++i)
            threads.emplace_back([&]{ for (int j=0; j<5000; ++j) r.emit(Connect); });
        for (auto& t : threads) t.join();
        auto start = now(CLOCK_MONOTONIC);
        for (unsigned i=0; i<=capacity; ++i) boundary(i, &g, 1);
        printf("ns per boundary %.1f\n", double(now(CLOCK_MONOTONIC)-start)/(capacity+1));
    }
}
"""

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    exe = root / "offline"
    flags = ["-fsanitize=address,undefined"] if "--sanitize" in sys.argv else []
    if "--threads" in sys.argv:
        flags = ["-fsanitize=thread"]
    subprocess.run(["clang++", "-std=c++17", "-O2", "-Wall", "-Werror", *flags,
                    "-I", ROOT / "include", "-x", "c++", "-", "-o", exe],
                   input=source, text=True, check=True)
    env = dict(os.environ, EE_TRACE_LINKS="1")
    env.pop("EE_RUNTIME_TRACE", None)
    subprocess.run([exe], env=env, check=True)
    files = [root / name for name in ("left", "right", "wrapped")]
    for i, path in enumerate(files):
        env["EE_RUNTIME_TRACE"] = str(path)
        subprocess.run([exe] + ["run"] * (i + 1), env=env, check=True)
        assert path.stat().st_mode & 0o077 == 0
        subprocess.run([exe], env=env, check=True)  # refusal to overwrite
    left, right, wrapped = map(trace.read, files)
    assert left[1].c == left[1].d == 2
    assert [r.b for r in left if r.kind == 13] == [1, 4, 32, 64]
    assert [r.c for r in left if r.kind == 32] == [1, 2]
    assert left[-1].dropped > 0
    assert trace.compare(left, left) == 0
    assert trace.compare(left, right) == 1
    assert len(wrapped) == 65536 + 64
    assert len(set(r.seq for r in wrapped)) == len(wrapped)
    assert wrapped[-1].tick == 65536
    assert files[-1].stat().st_size <= 8388608
    with files[0].open("r+b") as f:
        f.write(b"torn")
    torn = trace.read(files[0])
    assert torn == left[1:]
    assert trace.compare(torn, left) == 2
    try:
        trace.index(left + left, 1)
        raise AssertionError("accepted repeated ticks")
    except ValueError:
        pass
