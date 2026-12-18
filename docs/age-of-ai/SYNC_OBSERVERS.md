# A4 · Observe a fresh classic opening for [#5](https://github.com/taylorjdawson/OpenEE64/issues/5)

Local `codex/a4-sync-observers` implementation `3151c33` on `1f8fd03`. **Synthetic
validation only.** The [observer](../../src/Empire%20Earth/Empire%20Earth/EETestSync.inl)
is opt-in for a test host. It has no uploader. Keep every artifact private
and outside Git. The release owner runs all builds and games separately.

## What counts as evidence

- `EEMStartLoading::Execute` verifies the pinned seed against the actual
  RNG immediately after seeding. `EERandomMap::CreateRandomMap` records each
  generator index, seed and connectivity outcome, including retries.
  `EEDataPreLoading::LoadGame` reads the world under its lock after successful
  file sealing, game creation and `StartGame`. This captures resolved epochs,
  actual players and speed, AoC rules and active override slots in host order.
- The supported setup is one local human in the first slot and 1–7 contiguous
  computers on Continental or Planets Small, with only native `unearthed.aoc`
  active and no mod options, layers or Sync declarations. Reject other
  setups. The module and data inventory still need independent verification.
- `EEPhysics::DrainInput` observes the physics rate, steps and message count
  of each turn. Every post-filter dispatch must have exactly one corresponding
  handler confirmation before returning. Only host enter/exit shift mode
  currently qualify. These handlers actually assign the player's shift flag.
  The observer checks that value, sender and message identity. Mismatched
  selection IDs can suppress execution, so dispatch alone cannot count.
- The test writer closes each frame after the row flush and before the next
  RNG step. The observer checks pending inputs, remaining steps, consecutive
  PTs, speed and local player. It buffers up to 4 MiB, then exclusively
  writes `sync.log.execution` at the last PT. The [offline decoder](../../tools/harness/differential/sync_observer.py)
  independently checks turn accounting, reconstructs every frame including
  zero counts, and creates the [fixed interval](FIXED_INTERVAL.md) evidence
  for capture-close. The raw header uses the new `fixed-v2` reservation.
- Unsupported inputs invalidate the run, including ordinary game orders,
  statistics messages, immediate selections, civilization operations,
  votes, save service and replay. This deliberately limits the first trial
  to a short opening. Wall-clock statistics can still make it inconclusive.
  Do not delete those messages or shorten a completed run to get a pass.

## Predeclare a pair

Use a separate design for each map. For the first trial use PT **0–15**
inclusive, seed 106, 20 PT/s, two AI players, Small, Easy and Very Fast.
This interval is a proposed smoke check. It has no live validation. Leave
the player idle and use the normal controlled runner without manual input.

Use absolute paths in a dedicated shell. `PY` is Python 3.12, `A4` the
tooling checkout, `BUILD` a private UTF-8 JSON build record and `SETTINGS`
the independently expected resolved settings. Agree both before either run.
If a fact cannot be established, stop qualification and keep exploratory
work separate. Never copy evidence from a trial into its own plan.

The build JSON has exactly `schema` set to `classic-build-v1`, `engine_revision`
and `aoc_revision` as full lowercase Git IDs, and four lowercase SHA-256
values. `host_sha256` and `module_sha256` cover the exact test host and
staged AoC native module. `data_sha256` covers the exact bytes of a separately
verified inventory of simulation content, including base and effective AoC
data, scripts, tables and map resources. Preserve matching inventory bytes
without names of users or absolute paths. `overrides_sha256` covers the
ordered override lines below, including LF. Verify against the independent
build tables. Source IDs include the observer change or its reviewed port.

`SETTINGS` is ASCII with one space between fields, decimal integers and LF
after every line. Use these records in order, without headings or blank lines.

| Line | Fields following the label |
|---|---|
| `map` | Generator index, unsigned 32-bit seed, connected flag. One line per attempt, ending on success. |
| `world` | Signed start seed, AI count, display name including any spaces. |
| `rules` | Tiles per side, size index, start epoch, end epoch, speed index, speed float32 bits as unsigned decimal, variant, resources, unit limit, wonders, difficulty, victory, teams locked, speed locked, reveal, cheats, recording, custom civs, option B407, carbon, unit improvements. Flags are 0 or 1. |
| `slot` | Zero-based active lobby index, type (1 human or 0 computer), team, option color, actual maximum starting citizens. One per player, in order. |
| `override` | Kind number and decorated name for each active override in host table order. No addresses. |

Use the [capture plan schema](SYNC_CAPTURE.md) per side. Set `manifest_sha256`
to the single digest printed below. The decoder hashes the exact settings
bytes and the canonical build JSON, then hashes the typed effective record.
Its canonical JSON is sorted, compact ASCII with final LF. Choose a separate
pair ID per map and sides A and B. Use the same pinned build on both sides.

```sh
set -eu
umask 077
: "${PY:?}" "${A4:?}" "${BUILD:?}" "${SETTINGS:?}"
TOOLS="$A4/tools/harness/differential"
"$PY" -IB "$TOOLS/sync_observer.py" --build "$BUILD" --settings "$SETTINGS" --rate 20
```

Use the independently designed zero-byte schedule for an idle trial,
`input_kind` of `verified-empty` and its SHA-256. Empty is a prediction until
all 16 frames confirm it. For a future shift-only schedule the canonical
command line is `PT drain 0 ORDINAL SHA256` with LF, where the hash covers
`shift 1` or `shift 0` with LF. The handlers ignore the wire timestamp.
The runner has no deterministic shift injector. Do not supply replay.

## Future controlled invocation for the release owner

Use one fresh writable profile and data copy per run, one process per Mac.
Set `PLAN`, `INPUTS`, `PRIVATE_ROOT`, `EXE`, `MODULE`, `DATA`, `INVENTORY`
and `MAP` for this side. Recheck the loaded module and actual content against
the approved inventory. Use a test executable containing all seven instrumented
translation units. An unmodified release cannot emit evidence.

```sh
: "${PLAN:?}" "${INPUTS:?}" "${PRIVATE_ROOT:?}" "${EXE:?}" "${MODULE:?}"
: "${DATA:?}" "${INVENTORY:?}" "${MAP:?}"
unset EE_TEST_SYNC_FLAGS EE_TEST_SYNC_DUMP EE_TEST_REPLAY EE_TEST_SAVE_AT_PT
OUT=$(mktemp -d "$PRIVATE_ROOT/observed.XXXXXXXX")
LOG="$OUT/sync.log"
INTERVAL=$("$PY" -IB "$TOOLS/sync_capture.py" prepare "$LOG" --plan "$PLAN" --fixed --observe)
test "$INTERVAL" = 0:15
printf '[Mods]\nArt of Conquest = 1\n[Game]\nMin PTs per Second = 20\nMax PTs per Second = 20\n' > "$OUT/config.ini"
EE_TEST_SYNC_OBSERVE=1 EE_TEST_SYNC_INTERVAL="$INTERVAL" \
  "$PY" -IB "$A4/tools/harness/posix_game.py" --exe "$EXE" --data "$DATA" --out "$OUT" \
  --exercise ai-game --seed 106 --ai-players 2 --sync --lockstep --play-seconds 15 \
  --map-size Small --map-type "$MAP" --difficulty Easy --game-speed 'Very Fast'
```

Only after successful exit, loaded-file verification, stable outputs and
independent review of any failure indicators, close once in the same shell.

```sh
"$PY" -IB "$TOOLS/sync_capture.py" close "$LOG" --plan "$PLAN" --fixed --observe \
  --manifest "$BUILD" --inputs "$INPUTS" --host "$EXE" --module "$MODULE" \
  --data-record "$INVENTORY" --verified-closed
```

Exit 2 means inconclusive. Keep failures private. Start fresh without
changing the previous plan or rows. After two successful closes, set
`LEFT` and `RIGHT` to the two authorized local log paths and run

```sh
"$PY" -IB "$TOOLS/sync_preflight.py" "$LEFT" "$RIGHT" --expected 0 15
```

## Validation and remaining gaps

```sh
python3 -IB -m unittest discover -s tools/harness/selftest -p 'test_sync_*.py'
SYNC_TEST_SANITIZE=1 python3 -IB tools/harness/selftest/test_sync_observer.py
```

All 50 synthetic tests passed with Python 3.12.16. The eight observer tests also
passed with ASan and UBSan. They compile the native observer, actual writer
and actual shift handlers against stub world state and scripted events.
The PT 0–15 pair matched across 16 rows. Asking for PT 16 made the same
pair inconclusive. Tests also cover identical enabled/disabled fixture rows,
ordered shifts, missing and repeated commits, changes of speed, rate, rules,
host, mod, data and override identity, incomplete observations and refusal
to overwrite. All seven changed translation units passed macOS arm64
syntax checks with the project's game flags. No full build or game was run.

**Next blocker.** The release owner must independently establish the build,
inventory, expected resolved settings and override order. The helper hashes
the supplied files and checks the host against the runner summary. It cannot
attest which module bytes the loader mapped or prove inventory completeness.
Confirm hook coverage in a disposable test build and compare enabled and
disabled runs for timing and determinism. The observer adds reads, locking,
allocation and a synchronous final write. The classic writer still flushes
every PT. Live scheduling, alternate handlers, AI state, cross-version
parity, save/reload and LAN remain unverified. No binary recorder is used.
