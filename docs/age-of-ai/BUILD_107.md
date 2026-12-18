# Art of Conquest 1.0.7 · classic AI with local diagnostics

[Handoff](STATUS.md) · [Candidate source](https://github.com/taylorjdawson/OpenEE64/tree/d7593628fe92b0d88f5abd11466957158845258e) · [Player instructions](https://github.com/taylorjdawson/OpenEE64/blob/d7593628fe92b0d88f5abd11466957158845258e/tools/macos107/Readme.txt) · [Stability control](A0.md)

## Scope · 2026-12-18

Apple Silicon, engine and native AoC from `d7593628fe92b0d88f5abd11466957158845258e`
on `codex/diagnostics-1.0.7`. Classic AI only. The Age of AI port and
controlled observer experiments stay on separate branches. Keep 1.0.6
installed. Never mix builds in a match. Check the ZIP digest privately
on both Macs because the v1.07 version string alone cannot identify all
builds with that label.

The [untraced A1 control](https://github.com/taylorjdawson/OpenEE64/tree/afaf119c61cb0b240e967b2974bc5606ae05e15e)
is a separate source revision. The off run below used the combined build
with recording disabled. A latency comparison with the uninstrumented
control is still outstanding.

The installer takes verified converted data from each player's matching
Stability 1.0.6 app. It creates an independent profile and locally signs
the app. Apple notarization and public binary distribution are out of
scope. No personal profiles or saves belong in the package. Start a new
game and keep exports, recordings and other local evidence private.

## Rebuild and package

Use an isolated checkout of the candidate, Python 3.12, the pinned POSIX
dependencies and a new private output directory. Supply PY, DL and OUT
as absolute paths. Run these in the candidate checkout. The packager
verifies the input signature, normalizes checkout paths in staging and
checks that instruction bytes are unchanged. The installer checks local
asset hashes and refuses existing destinations.

```sh
"$PY" -IB tools/fetch_posix.py --dl "$DL" sdl3 wgpu fonts
"$PY" -IB tools/xbuild.py game --game ee --target macos-arm64 -j 7 --incremental
"$PY" -IB tools/macos107/package107.py --game build/xbuild/macos-arm64/game \
  --extra 'tools/macos107/Play with Diagnostics.command' \
  --extra tools/macos107/Readme.txt --extra tools/runtime_trace.py \
  --output "$OUT/AoC-Diagnostics-1.0.7.zip"
ditto -x -k "$OUT/AoC-Diagnostics-1.0.7.zip" "$OUT/unpacked"
"$OUT/unpacked/AoC-Diagnostics-1.0.7/Install Diagnostics.command" --target "$OUT/test"
(cd "$OUT/test" && shasum -a 256 -c SHA256SUMS)
codesign --verify --deep --strict "$OUT/test/Empire Earth - AoC Diagnostics.app"
```

## Offline checks

- All five focused tests passed. Run `tests/paratrooper_regression.py`,
  `tests/terrain_regression.py`, `tests/minimap_guard_test.py` and
  `tests/aoc_join_version.py` with Python and compile the layout test below.
- `tools/xbuild.py synctest --target macos-arm64` passed 12,594 and 66,358
  checks. These exercise synthetic conditions.
- Run `tests/runtime_trace_test.py`, `tests/runtime_summary_test.py` and
  `tests/runtime_session_test.py` separately with no flag, `--sanitize`
  and `--threads`. All nine runs passed.
- The build selected 410 of 514 marked functions from 172 AoC units.
  Checks requiring original retail tables and fresh data conversion were
  skipped. Gameplay used the verified converted Stability assets.

```sh
clang++ -std=c++17 -Iinclude -I'src/Art of Conquest/Mod' \
  tests/aoc_save_layout_test.cpp 'src/Art of Conquest/Mod/EEAoCSaveLayout.cpp' \
  -o "$OUT/save-layout" && "$OUT/save-layout"
```

## Running an isolated comparison

Use one process per Mac. For each run make fresh writable copies of the
installed executable (EXE) and Resources directory (DATA), a fresh home
and a new private directory (RUN). Set MAP to Continental or Planets Small.
Use a private temporary directory and set HOME and CFFIXED_USER_HOME to
the fresh home. Clear inherited EE_ variables. Select recording separately
for each process, leaving it disabled for the control.

```sh
printf '[Mods]\nArt of Conquest = 1\n[Game]\nSkip Intro Movies = 1\nMin PTs per Second = 20\nMax PTs per Second = 20\n' > "$RUN/config.ini"
# Optional observation for the traced repeat. Use summary for a longer run.
mkdir -m 700 "$RUN/trace"
export EE_RUNTIME_TRACE="$RUN/trace" EE_TRACE_PLAN=1:observe EE_TRACE_MODE=detail
export EE_TRACE_MANIFEST="$(uuidgen | shasum -a 256 | awk '{print $1}')"
"$PY" -IB -c 'import sys
sys.path.insert(0, "tools/harness")
import posix_game as g
g.Game.capture = lambda *args: None
sys.exit(g.main())' --exe "$EXE" --data "$DATA" --out "$RUN" \
  --exercise ai-game --seed 106 --ai-players 2 --sync --lockstep \
  --map-type "$MAP" --map-size Small --difficulty Easy --game-speed 'Very Fast' \
  --play-seconds 18 --capture-every 0
"$PY" -IB tools/harness/differential/sync_compare.py "$CONTROL" "$RUN/sync.log"
"$PY" -IB tools/runtime_trace.py "$RUN/trace/capture-1.eet"
```

For the control omit the three exports and the final reader command.
For Planets Small use 54 seconds and summary mode. Confirm activation,
override count, layout and version in the private Mods log. Compare to the
[A0 rebuild](A0.md) on the same map. Check contiguous tick numbers before
comparing. The first six fields exclude wall-clock inputs and lead.
Unequal endpoints and missing planned metadata limit these comparisons
to shared opening ticks. The local observation reader deliberately returns
2 for an inconclusive comparison.

## Save and reload procedure

The initial lockstep test queued a request at PT 155 but no file appeared
during the run. Do not infer a successful save from that message. For a
separate Continental run use normal timing without `--lockstep`, set
`EE_TEST_SAVE_AT_PT=155` and `EE_TEST_SAVE_NAME=Check107`, then pause via
Game Options at the end of the play interval. Wait for the file and verify
it using the Stability layout checker. Quit, clear the save request
variables and copy only that save into a new test profile. In a fresh
process select Single Player, Load Game and the copied save. Verify the
restored PT and continued advancement in the second log.

The first successful restore resumed at PT 490 and the prototype recorder
missed the load because menu restores bypass the in-game helper. The
candidate instruments the saved-game branch of game state creation as well.

## Packaged results

The private installer created a separate test target and passed checksum
and signature checks. Tests used copies of its executable, module and
resources. Each run had its own writable data, home, config and output.
The native module started with 410 overrides, registered layout 250 and
selected v1.07.

| Test | Recorded result | Limit |
|---|---|---|
| Continental, off | 471 ticks. All six fields agreed with the Stability rebuild over 408 shared ticks. No trace created. | Unequal endpoints |
| Continental, detail | All six fields matched the off run over 468 shared ticks. All 468 steps were readable. | No clean footer after harness termination. Final loss unknown. |
| Continental save, detail | PT 0–482, one successful save, layout 250 with 11 chunks. Closed with zero drops. | Paused before shutdown |
| Single Player load, detail | A separate process restored PT 483 and ran through 571. One successful load, zero drops and a clean footer. | No multiplayer restore |
| Planets Small, summary | All six fields matched the Stability rebuild over 410 shared ticks. The sync log contained 1,192 ticks. | Harness shutdown left one 1,024-step block. The remaining 168 steps were absent from the capture. |
| Planets Small, summary with pause | Paused after the same 54-second play interval. All six fields matched the first run for 1,192 ticks. Two blocks retained 1,197 steps and 2,597 events with zero drops and a clean footer. | Unplanned single-player observation. The reader still flagged stream validation or reply overflow and missing response coverage. |

The local launcher rejected a concurrent game. All four choices routed
correctly in a mock. The real launcher started AoC in summary mode and
closed at the menu with zero drops. The final side-by-side installation
passed signature and checksum verification and started with empty user
and save folders. The previous installation remains in place.

## Next checks

1. Use the same private ZIP on two Macs. Check a new match, refusal of
   older versions, host changes and coordinated save/reload. Record consent
   before collecting diagnostics. Preserve captures locally. With two
   occupied slots, move a reviewed capture before starting another.
2. Compare ordinary application exits with harness termination across
   repeated trials. Inspect the stream flag and peer coverage independently
   of the footer. Investigate unpaused save timing. Measure frame, tick
   and input latency against the separate A1 control. Keep #4 open.
3. Exercise late-game aircraft orders, visually inspect shoreline rendering
   and run the sustained LAN protocol. Keep #5 open. The local game slot
   is released. No two-Mac or extended-gameplay claim follows from these tests.
