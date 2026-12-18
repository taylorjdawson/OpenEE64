# A4 handoff · Fixed classic sync interval for [#5](https://github.com/taylorjdawson/OpenEE64/issues/5)

**Offline only.** The [test writer](../../src/Empire%20Earth/Empire%20Earth/EETestFixture.cpp)
can close an exact predeclared interval. The [capture helper](../../tools/harness/differential/sync_capture.py)
checks it against run evidence. The [native observer follow-up](SYNC_OBSERVERS.md)
adds a narrow test-only path. **A stock run is inconclusive.** Never create
the missing files by copying plans, replay scripts or prior results.

## Fixed v1 contract for an independent observer

Use the [capture plan and privacy rules](SYNC_CAPTURE.md) with a fresh
POSIX `ai-game`, 1–7 AI players, an independently pinned schedule in
`INPUTS` and matching bounds on both sides. Include the fixture patch in
the build identity. Agree the very first completed-PT value and inclusive
last PT **before** either run. `EEPhysics::Init` sets the counter to zero.
Never derive bounds from either log. Reserve a new output directory per side.

```sh
set -eu
umask 077
: "${PY:?}" "${A4:?}" "${PRIVATE_ROOT:?}" "${PLAN:?}" "${INPUTS:?}"
CAPTURE="$A4/tools/harness/differential/sync_capture.py"
OUT=$(mktemp -d "$PRIVATE_ROOT/fixed.XXXXXXXX")
LOG="$OUT/sync.log"
INTERVAL=$("$PY" -IB "$CAPTURE" prepare "$LOG" --plan "$PLAN" --fixed)
```

For a separately authorized run, prefix only the [configured runner command](CHECKS.md#a0a1--short-game-comparison)
with `EE_TEST_SYNC_INTERVAL="$INTERVAL"`. Use this same `--out "$OUT"`,
`--sync --lockstep` and the planned seed. Preserve the AoC config. Leave
`EE_TEST_SYNC_FLAGS` and `EE_TEST_SYNC_DUMP` unset. [posix_game.py](../../tools/harness/posix_game.py)
inherits the environment. Its wall timer, sampled telemetry and shutdown
delay cannot choose exact endpoints. Allow enough time to reach the bound.

The writer opens the reserved empty file in place. It checks each
`mNumTicksDone` before writing and closes immediately after flushing the
last row. A wrong start, gap, repeat or I/O failure ends capture. Later
callbacks still run the pinned-save check. The simulation can continue.
Unset interval preserves legacy capture. No rows are skipped or trimmed.

After verified successful exit and evidence review, close once.

```sh
"$PY" -IB "$CAPTURE" close "$LOG" --plan "$PLAN" --fixed \
  --manifest "$OUT/effective.json" --inputs "$INPUTS" --verified-closed
```

Close requires the same plan, mode and file, exact rows, a successful
`summary.json` with final ticks reaching the bound, and single lockstep,
seed and completion receipts in `game.log`. A reported late replay input
also fails. Missing or inconsistent evidence yields exit 2 and no sidecar.
Keep failed runs private and start fresh. Never retry through legacy mode.
After two successful closes, use [paired preflight](SYNC_PREFLIGHT.md) with
`--expected FIRST LAST`. Pair only identical revisions and manifests.
A0 versus A1 remains exploratory. Compare each map separately.

## Required independent observations

1. **Effective settings.** Have a test observer write `$OUT/effective.json`
   from loaded state. The lobby choices, config and seed request only
   describe intent. Observe `EEDataPreLoading::LoadGame` after synced files
   are sealed, game creation succeeds and the world starts. Cross-check
   `EEMStartLoading::Execute` after the seed pin and each communication
   tick's actual physics rate in `EEPhysics::DrainInput`. Reject changes or
   unresolved values. Use UTF-8 JSON up to 16 KiB with exactly `schema`
   set to `classic-effective-v1`, the plan's typed `mode`, `engine_revision`,
   `aoc_revision`, `map`, `seed`, `pt_rate`, `ai_players`, `start`,
   `checksum_flags` and three lowercase SHA-256 digests. `build_sha256`
   covers the loaded build, patches and ordered native overrides,
   `data_sha256` the sealed simulation content and `settings_sha256` the
   resolved rules, slots, map options, speed and test modes. Preagree
   canonical encodings. Exact file bytes must match `manifest_sha256`.
2. **Applied commands.** Observe committed external operations after
   `EETestFixtureReplayInputs` filtering at the selection, removal and
   message handlers in `EEPhysics::DrainInput`. Include immediate UI
   selections and between-tick execution such as `ReplayGate`'s `umsg`.
   Track each effective operation once, including before the first row.
   Queue submission, replay completion, idle UI and the log's cumulative
   input count cannot prove application. Fail on missing coverage, lost
   events, unknown handlers or ambiguous ordering. Seal each frame at
   `EETestFixtureTick` in `EEPhysics::Tick`, after any drain and save service,
   before the next clock and RNG step. PT here counts completed steps.

The second observer must write `$OUT/sync.log.observed` with single ASCII
spaces and LF endings. Its header is `classic-applied-v1 BINDING MANIFEST`.
Insert the entire `sync.log.prepared` contents (`fixed-v1` plus its token)
and the actual effective file's SHA-256. Then emit one `PT COUNT` line per
planned PT, including explicit zero counts. Follow each with exactly
`COUNT` lines of `PT PHASE SLOT ORDINAL SHA256` in execution order.
Phase is `between` or `drain`, slot is 0–7, ordinal starts at zero per PT,
and the lowercase digest covers canonical operation type and arguments.
The command lines alone, including LF, must hash to the planned
`inputs_sha256` and match the independent schedule. A verified empty
schedule requires a zero-byte schedule file and every zero-count frame.

**Follow-up.** See [native opening observations](SYNC_OBSERVERS.md) for
canonical serialization and handling of immediate versus queued effects.
File checks cannot authenticate a producer. Measure enabled versus disabled
behavior and overhead before relying on live results. Classic checksums
touch the map cursor and last checksum, and writes still flush synchronously.

## Reproduce offline

Branch `codex/a4-fixed-interval` based on `528face`. From the clone root
with Python 3.12 and a C++17 compiler, run

```sh
python3 -IB -m unittest discover -s tools/harness/selftest -p 'test_sync_*.py'
```

All 42 synthetic tests passed. The [10 new tests](../../tools/harness/selftest/test_sync_interval.py)
compile the writer directly against stub physics. Five callbacks for PT
10–14 produced exactly the three legacy rows for 10–12. Matching pairs
passed, an injected difference survived at PT 11, and failed writes,
incomplete observations or mismatched settings blocked completion.
The full fixture passed the macOS arm64 syntax check. No live build,
game, real logs, save/reload, LAN or binary recorder tests were used.
