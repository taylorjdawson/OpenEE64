# Local macOS diagnostics · #4

[Handoff](STATUS.md) · [Paired incident](../investigations/simulation-divergence.md) · [Classic checks](CHECKS.md)

This experimental host records **one planned two-human match per process**.
Use a separate build with fresh profiles. No network client, telemetry service,
upload, crash handler or game data is part of this recorder. It is off by
default. Use only with both operators' consent. This is a local engineering
candidate, with no gameplay or performance qualification.

For the optional [long-run summary mode](TRACE_RETENTION.md) see its
separate evidence limits. The procedure below describes full-detail v2.

## Capture and review

1. Agree on a **unique private run manifest** including a fresh run ID,
   simulation build and module order, scenario, effective settings and
   checkpoint identity. Put the same bytes on each Mac. Leave out personal
   information. The supplied SHA-256 binds comparisons to the operator's
   plan. The recorder cannot verify effective settings or the loaded module.
2. Plan the exact inclusive pre-step PT and gameplay CT ranges and the
   number of completed save and load calls. PT means completed physics ticks
   **before** the next step, CT is the communications counter before dispatch.
   A step at PT 10 ends at completed PT 11. A CT may cover zero or several
   steps. Lobby CTs are outside this stream. A restart or rehost requires a
   fresh process. Exploratory sessions without known endpoints can identify
   observations but cannot qualify a comparison. Never retrofit bounds.
3. Use one dedicated, owner-only, local, non-synced directory per Mac,
   outside game and profile roots. Use the absolute path without a trailing
   slash. Keep the same root for the retention limit. Use an isolated
   candidate with its data root already configured. Leave all EE_TEST
   variables unset. The example numbers are synthetic. Replace them with
   the agreed plan. Use role 1 on the host and 2 on the client.

   ```sh
   umask 077
   mkdir -m 700 "$TRACE_ROOT"  # first use only
   run_hash=$(shasum -a 256 < "$PRIVATE_MANIFEST" | awk '{print $1}')
   EE_RUNTIME_TRACE="$TRACE_ROOT" EE_TRACE_MANIFEST="$run_hash" \
     EE_TRACE_PLAN="1:10:12:19:21:1:1" "$CANDIDATE"
   ```

   The seven decimal fields are role, first and last PT, first and last
   CT, saves and loads. This replaces the v1 filename interface. The
   launch variables are consumed before gameplay and cleared in the process.
   Watch stderr for `Trace active` and verify the new file grows after
   play begins. Startup failure, loss, capacity stop and write failure
   are reported there. A failed capture leaves play running. Stop by
   exiting normally. Check for `Trace closed`, persisted count and zero
   drops. Preserve an abrupt exit privately. Never treat its tail as known.
4. Inspect each closed file locally. Use Python 3.12 as in CHECKS.
   Generate a fresh private summary only after validating local coverage.
   Manually review before any private exchange. The tool never sends data.

   ```sh
   "$PY" -IB tools/runtime_trace.py "$LOCAL"
   "$PY" -IB tools/runtime_trace.py "$LOCAL" --blocks "$OUT"
   "$PY" -IB tools/runtime_trace.py "$LOCAL" --peer "$PEER_OUT"
   "$PY" -IB tools/runtime_trace.py "$LOCAL" --blocks "$DETAIL" --detail "$BLOCK_START_PT"
   "$PY" -IB tools/runtime_trace.py "$LOCAL" --peer "$PEER_DETAIL" --detail "$BLOCK_START_PT"
   ```

   Summary files contain role, block offsets, counts and SHA-256 digests
   of ordered 1024-step and 1024-CT blocks, required coverage and operation
   results. Detail adds field hashes for one selected PT block. The last
   line checks integrity. Hashes can expose low-entropy values and remain
   private. Compare both ways. For co-located synthetic fixtures only,
   `"$PY" -IB tools/runtime_trace.py "$HOST" "$CLIENT"` compares raw records.
   Keep real raw traces on the originating Mac.
5. For a shareable report, manually review the case alias, public build
   revisions, map class, planned and observed ranges, counts, coverage,
   loss, observed field and phase, result and next test. Leave out raw
   data, manifests, hashes, seeds, slots, names, addresses, chat, paths,
   saves and system reports. After review, within seven days, delete the
   chosen capture and its summaries on both Macs and verify removal.
   For example, with paths checked in the private directory, use
   `rm -i -- "$LOCAL" "$OUT"` and `test ! -e "$LOCAL" && test ! -e "$OUT"`.
   Include any detail and peer copies. Age-based cleanup is manual.

## Reading the evidence

A single-file exit 0 means local validation succeeded. Paired exit 0
means the recorded simulation fields agree over the planned interval.
Exit 1 means an observed difference. **Exit 2 means inconclusive** and
takes precedence over differences on partial evidence. The raw comparator
still reports observed differences on common samples. Missing coverage on
either Mac prevents a complete summary exchange. Never interpret a first
observed difference as the first divergent decision or a cause. Require a
known equal starting state, independently identical applied commands and
a repeat before narrowing a measured difference. Investigate CT differences
as CTs. A pre-step mismatch can arise during the preceding step or drain.

- The host samples before the normal tick draw and after the world flush,
  tick-end handlers and completed-counter increment. Count Generate and
  NextInSeries advances on the bound simulation thread and generator
  between boundaries. No extra world traversal, checksum calls, reseeding,
  link reads or list repair. Earlier draws, direct seed writes and other
  generators are outside coverage.
- Batch records include request flag, number of steps, input count and
  backlog. Ordered broadcast inputs record only type, originating slot and
  ordinal. Targeted traffic contributes count markers only. Never decode
  arbitrary payloads. Equal metadata can hide different targets, flags or
  coordinates. Canonical typed commands, per-generator source IDs, world
  hashes and versioned AI digests remain open. No AI module is present.
- Match every requested CT to the existing 32-bit response on both Macs
  and both slots on the server. Require at least one sample. A dump
  without a response makes this comparison incomplete. OOS logic is unchanged.
- SaveGame and the two saved-file loaders record begin and returned code,
  including failed opens. The multiplayer wrapper returns a tick, so it is
  unsuitable as a success indicator. Compare calls by ordinal, latest
  completed PT and result. A successful return requires independent file
  verification and joint reload. Check actual loading paths in the lobby.
- Connection and disconnect results, send-wait retries and repeated
  ten-second intervals without a new completed PT after progress starts
  are role-dependent context. They can differ without a simulation mismatch.
  Check pause, loading, network waits and departures independently. PT
  labels on asynchronous events may lag. A blocked writer can delay the
  heartbeat. A crash before the next batch can leave no recent evidence.

## Bounds and failure model

V2 uses a single append-only segment per process. Two exclusive 0600
slots (`capture-1.eet`, `capture-2.eet`) in a 0700 directory bound retention
to 64 MiB per root. A third attempt fails until manual deletion. No rotation
or overwrite. The 32 MiB limit includes two initial records and a reserved
footer, leaving 524,285 events. At two boundaries per step plus batches
and inputs this may stop before a long run ends. Plan shorter repeatable
windows from known checkpoints. Never splice unrelated runs.

The 4 MiB queue holds 65,536 records. Producers try once, count contention
and overflow, and perform no disk I/O. A worker polls and drains batches
with a 20 ms idle sleep. On normal shutdown producers stop before draining.
The worker syncs event data before writing the final record. There is no
power-loss guarantee. Treat a reported I/O error as incomplete even if
a footer appears readable. Summary and raw integrity checks detect accidental
damage only. Neither authenticates a file.

Every little-endian record is 64 bytes with a u64 segment sequence, u32
magic (EET2), kind, PT, ten u32 payload fields and FNV-1a over the first
60 bytes. Sequence zero starts the sole lane. The header carries PT bounds,
role and the run digest. The plan carries CT bounds, operation counts and
the v2 coverage mask. The footer gives produced and dropped counts, queue
high water, final PT and CT, and commit status. Unknown fields, unsupported
v1 traces, gaps, rotations, duplicate keys, partial writes, missing footer,
loss, reset and unequal coverage invalidate the affected comparison.

## Offline reproduction

From the clone root, with the pinned SDL3, wgpu and font inputs available
through tools/fetch_posix.py, CMake and Ninja on PATH, and PY set as in CHECKS.

```sh
"$PY" -IB tests/runtime_trace_test.py
"$PY" -IB tests/runtime_trace_test.py --sanitize
"$PY" -IB tests/runtime_trace_test.py --threads
"$PY" -IB tests/runtime_trace_test.py --stall
"$PY" -IB tests/runtime_trace_test.py --bench
"$PY" -IB tools/xbuild.py synctest --target macos-arm64
"$PY" -IB -u tools/xbuild.py game --game ee --target macos-arm64 -j 4 --incremental
```

No game launches in these commands. The test compiles the recorder with
the actual RNG methods and synthetic traffic. It exercises queue starvation,
concurrency, a real file size limit, abrupt exit, capacity, permissions,
private summaries and damaged streams. The optional timer test waits eleven
seconds. The microbenchmark includes one batch, one broadcast, two boundaries
and 64 advances per iteration. It excludes writer shutdown and rendering.

## Results · 2026-12-18

The recorder and build revision is `b8fd791` on `codex/aoc-local-diagnostics`.
The initial clone was at `baa4885` (engine `9a60716`). Develop advanced to
`6c10f28` with documentation changes only. Read the recovered A0
`dbd81c9` and the #3 protocol at `adcb38f`, subsequently carried at
`6f5103f`. Keep their source trees and the playable install separate.

- Ran the original fixture from `a37a824` in a scratch archive. With the
  original decoder's Event and Events types, equal retained PT 12–13 or
  10–11 from a planned 10–13 returned 0, as did two 65,536-sample windows
  starting at sequence 2. An unmatched endpoint returned 2, but adding a
  shared seed mismatch returned 1. V2 requires an intact start, committed
  end, matching plan and complete streams. The regression removes records
  even with sequence and totals repaired. Incomplete plus a changed seed
  reports the observed field and exits 2. A follow-up decoder check
  rejects context events inconsistent with the most recent completion
  and impossible queue peaks. Removing whole first, interior or last
  batches from both sides, stripping all checksum requests and responses,
  and pairing individually valid plans of different lengths all gave 2.
- The v2 driver passed normally, with ASan/UBSan, with TSan and with the
  pause test. A real 32 MiB segment stopped with counted loss. Zero-byte
  and three-byte footer writes, abrupt exit and a final failed enqueue
  were all inconclusive. Local digest comparisons matched across roles,
  rejected same-role and torn summaries and localized a changed input.
  The offline sync and join suites passed 12,594 and 66,358 checks.
- One optimized synthetic trial, nanoseconds per iteration, 12,000
  samples. All modes finished at the same RNG seed. Enabled recorded
  48,001 events without loss. The tight generator loop magnifies the
  cost of checking capture state on every draw. The enabled tail also
  includes queue page faults and scheduling noise. No frame, gameplay
  latency or determinism claim follows from this test.

| Mode | p50 | p95 | p99 | Maximum |
|---|---:|---:|---:|---:|
| Compiled out | 84 | 125 | 125 | 209 |
| Disabled | 209 | 250 | 250 | 292 |
| Recording | 333 | 334 | 1,125 | 20,500 |

- The first build needed SDL3. The pinned dependency fetcher accepted
  the local download cache. An interim link mixed source revisions during
  editing and lacked EETrace::emit. The subsequent arm64 build compiled
  all 1,432 units, built the native AoC module (172 units, 410 of 514
  overrides) and passed deep strict signature verification. A separate
  scratch export of #1's A1 `afaf119` with the same C++ diagnostics
  produced the same counts and signature result. A1's five focused
  checks and the trace fixture passed there. Neither build supplied
  retail tables or converted data. Data-dependent checks and data mod
  generation were skipped. Neither app is a playable distribution.
- On both builds, nm showed the host recorder and physics symbols, the
  RNG object's trace state and the module's imports of both host RNG
  advances and SaveGame. The module selection includes EEPhysics::Save
  and Load, while Tick and DrainInput remain host paths. Static selection
  cannot show an active installed override or an actual recorded call.

To reproduce the A1 overlay, set A1 to a read-only repository containing
`afaf119`. From this branch export a clean copy and apply only #4 source,
test and tool changes to it. Set DL to a verified download cache.

```sh
mkdir -p build
scratch=$(mktemp -d "$PWD/build/trace-a1.XXXXXXXX")
git -C "$A1" archive afaf119 | tar -xf - -C "$scratch"
git diff 6c10f28 HEAD -- src include tests tools > "$scratch/trace.patch"
(
  cd "$scratch"
  patch -f -p1 < trace.patch || exit 1
  "$PY" -IB tools/fetch_posix.py --dl "$DL" sdl3 wgpu fonts
  "$PY" -IB -u tools/xbuild.py game --game ee --target macos-arm64 -j 6 --incremental
  for name in runtime_trace_test paratrooper_regression terrain_regression minimap_guard_test aoc_join_version
  do
    "$PY" -IB "tests/$name.py" || exit 1
  done
  clang++ -std=c++17 -Iinclude -I"src/Art of Conquest/Mod" tests/aoc_save_layout_test.cpp \
    "src/Art of Conquest/Mod/EEAoCSaveLayout.cpp" -o build/aoc_save_layout_test
  build/aoc_save_layout_test
  out=build/xbuild/macos-arm64/game
  codesign --verify --deep --strict "$out/Empire Earth.app"
  nm -gU "$out/empire-earth" | c++filt | grep EETrace
  nm -u "$out/mods/Art of Conquest/aoc.dylib" | c++filt | grep -E 'URandom::|SaveGame\('
)
```

## Pending game gates

Coordinate with #5 before taking the single game slot. Verify converted
data, actual module identity and winning overrides, pre/post counts,
bound RNG draws, broadcast and targeted inputs, CT responses, save/load
entry and result, disconnect and waiting paths. Confirm the exact plan
is achievable, including startup, pause and shutdown. Exercise failed
storage during play. Preserve OOS handling and inspect crashes locally.

Follow [#3's measurement plan](https://github.com/taylorjdawson/OpenEE64/blob/6f5103f1f16a71d5d50e34fd45cd3ec7e93c9490/docs/age-of-ai/DIAGNOSTICS.md).
Compare compiled-out, disabled, enabled and asymmetric capture on identical
inputs using independent state and timing evidence. Measure p50/p95/p99/max
frame, step and command latency, misses, CPU, memory, bytes and loss. Check
the proposed 2% disabled and 5% enabled p95/p99 limits with repeated runs.
Test both roles, fresh saves on both Macs, joint host-copy reload, uninterrupted
continuation, departures, stalls and sustained land, naval and space matches.
The cap cannot guarantee four hours of detailed coverage. Validate the
[summary mode](TRACE_RETENTION.md) under load before qualifying endurance. The historical
450034–519244 replay requires the compatible private host checkpoint and
inputs. No root cause, AI or two-Mac validation is claimed.
