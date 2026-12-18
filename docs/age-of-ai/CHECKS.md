# Reproducing the Age of AI assessment

[Status](STATUS.md) · [Milestone definitions](README.md)

Run from the OpenEE64 root. Record the exact revisions, target, settings,
seed, common ticks and first difference for each comparison. Keep local paths,
raw logs and player data out of the handoff. These examples assume macOS,
Xcode and a Python 3.12 environment with project dependencies. Set `PY` to
the absolute path of that Python interpreter.

## Public checkout

Check the remote owner before selecting a branch. For history comparisons
use a clone with the relevant commits available. At the assessed revisions
the counts were 78 and 13. The last command probes the Windows dependency
and is expected to fail on the assessed Mac at the `ctypes.windll` import.

```sh
git status --short --branch
git remote -v
git rev-parse HEAD
git rev-list --count baa2a92..9a60716
git rev-list --count baa2a92..2c0c792
git diff baa2a92..9a60716 -- 'src/RTS Engine/Map/RTSMiniMap.cpp'
find build -name overridable.json  # after building the host
"$PY" -IB -c 'import sys; sys.path.insert(0,"tools"); import undname'
```

## A0 · Recovered baseline

Use the [recovered branch and offline checks](A0.md) to reproduce the
build without the original patch bundle. The following alternative is
for independently reconstructing the same changes from the package.
Never apply these patches on top of the recovered branch.

### Optional reconstruction from private inputs

Use a clean, separate checkout at `baa2a92a58eedec93d07980ca8daf3d4d97ef619`.
Set `PKG` to the absolute path of the private 1.0.6 patch and test directory.
The manifest should cover three patches and five external fixture files.
Compare against the trusted build record. Stop on a mismatch or missing file.

```sh
(cd "$PKG" && grep -E 'patch$|tests/' SHA256SUMS | shasum -a 256 -c -)
git apply --check "$PKG/aoc-save-layout-v1.0.5.patch" "$PKG/minimap-guard.patch" "$PKG/stability-1.0.6.patch"
```

The next steps modify the isolated source tree. Review the patches and
fixtures first. Run each check separately and retain failures. The installed
1.0.6 reused the Minimap host and rebuilt the native module at `-O1`.
Compare the 409 overrides and the additional `EEPrepareSpaceCliffTextures`
helper. A full build may differ from that package.

```sh
git apply "$PKG/aoc-save-layout-v1.0.5.patch" "$PKG/minimap-guard.patch" "$PKG/stability-1.0.6.patch"
"$PY" -IB -u tools/xbuild.py game --game ee -j 4 --incremental
"$PY" -IB "$PKG/tests/paratrooper_regression.py"
"$PY" -IB "$PKG/tests/terrain_regression.py"
"$PY" -IB "$PKG/tests/aoc_join_version.py"
clang++ -std=c++17 -Iinclude -I"src/Art of Conquest/Mod" tests/aoc_save_layout_test.cpp "src/Art of Conquest/Mod/EEAoCSaveLayout.cpp" -o build/aoc_save_layout_test
build/aoc_save_layout_test
```

## A0–A1 · Short game comparison

Use a fresh writable data copy and output directory for each run. Set
`EXE`, `DATA` and `OUT` to absolute paths. Stage the correct AoC module in
the private data copy and check its identity and loaded overrides in the
game log. Run one game at a time per Mac. Writing the PT rate in the config
preserves the Mods section that the harness's `--pt-rate` option would replace.

```sh
mkdir -p "$OUT"
printf '[Mods]\nArt of Conquest = 1\n[Game]\nMin PTs per Second = 20\nMax PTs per Second = 20\n' > "$OUT/config.ini"
"$PY" -IB tools/harness/posix_game.py --exe "$EXE" --data "$DATA" --out "$OUT" \
  --exercise ai-game --seed 106 --ai-players 2 --sync --lockstep \
  --play-seconds 15 --map-type Continental
```

Repeat for `--map-type "Planets Small"`. Compare like maps and inputs using
`CONTROL` and `CANDIDATE` as output directories.

```sh
"$PY" -IB tools/harness/differential/sync_compare.py "$CONTROL/sync.log" "$CANDIDATE/sync.log"
```

An exit code of 0 covers six fields over the common ticks only. Check
duration and both end ticks. This opening comparison cannot prove a late
paratrooper launch, visual correctness, AI state parity or LAN stability.

## A2 · Proposed sequence after generator repair

Set `OPENEE64` and `AGE_OF_AI` to absolute paths of clean, pinned sources.
This sequence still needs validation. Inspect target metadata and unresolved
functions before attempting an AoC game.

```sh
(cd "$OPENEE64" && "$PY" -IB tools/xbuild.py game --game ee --target macos-arm64 -j 4 --incremental)
(cd "$AGE_OF_AI" && OPENEE64="$OPENEE64" PY="$PY" OPENEE64_TARGET=macos-arm64 JOBS=4 sh scripts/build/openee64.sh)
```

For A3–A5, follow the [release matrix](README.md) and the
[paired validation procedure](../investigations/README.md#shared-validation-procedure).
Record replay duration, map, AI count, settings, role swaps, join outcomes,
save creation, restored state and any first differing tick for each candidate.
