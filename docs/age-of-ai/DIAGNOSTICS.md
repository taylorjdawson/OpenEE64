# A4 · Local diagnostics and evidence limits

[Two-Mac protocol](MULTIPLAYER.md) · [Implementation #4](https://github.com/taylorjdawson/OpenEE64/issues/4) · [Paired incident](../investigations/simulation-divergence.md)

PT means completed physics tick. CT means communications tick. Keep the
two counters separate when investigating out-of-sync (OOS) reports.

## What exists

| Source | Evidence | Limits |
|---|---|---|
| Stability 1.0.6 lineage, [fixture at baa2a92](https://github.com/taylorjdawson/OpenEE64/blob/baa2a92a58eedec93d07980ca8daf3d4d97ef619/src/Empire%20Earth/Empire%20Earth/EETestFixture.cpp) | The [short harness](CHECKS.md) uses `--sync` to set `EE_TEST_SYNC`. The pre-step text log contains completed PT, current tick, seed, unit count, adjusted checksum and continent checksum, then input count and lead. | Extra world traversal, checksum computation (default flags 0x7f, input count subtracted), file write and flush per tick. No ring bound. The last two fields are ignored by `sync_compare.py`. Verify the rebuilt A0 separately. |
| [Trace v1 at a37a824](https://github.com/taylorjdawson/OpenEE64/blob/a37a8241a12a8dcdfb37d3285f7e3020643aaee8/docs/RUNTIME_TRACE.md) | Separate macOS experiment on `35126c4`. Opt-in binary samples of existing values plus optional list probes. | Outside the 1.0.6 recovery. Native AoC coverage remains unverified. No AI digest, whole-save result or complete command equivalence. |
| [Proposed A4 instrumentation](MULTIPLAYER.md#canonical-ai-comparison-proposed-v1) | PT-aligned AI and world comparisons, normalized commands, per-generator accounting and verified save outcomes. | Requires implementation and active path verification. A1 can exercise classic coverage first. M requires A3. |

The text comparator filters short rows, requires the same first completed
tick and compares the first six fields by row up to the shorter length.
Check row validity, uniqueness, continuity, endpoints and counts independently.
Keep this test-only log out of ordinary paired recording. Extra checksum
calls can advance the map checksum cursor. Preserve the engine's own OOS
handling throughout.

### Reading v1

- The [tick hook](https://github.com/taylorjdawson/OpenEE64/blob/a37a8241a12a8dcdfb37d3285f7e3020643aaee8/src/Empire%20Earth/Empire%20Earth/EETestFixture.cpp)
  samples completed PT after any input drain and save service, before the
  normal draw. It binds the physics generator at the first boundary. Only
  `Generate` and `NextInSeries` on that thread and generator count thereafter.
  Earlier draws, direct writes, reseeds and the AI's own RNG need separate
  coverage. The ordered input count and FNV digest cover broadcast type and
  originating slot before dispatch. Equal digests can hide different targets,
  parameters or slot-specific inputs.
- [DrainInput](https://github.com/taylorjdawson/OpenEE64/blob/a37a8241a12a8dcdfb37d3285f7e3020643aaee8/src/Empire%20Earth/Physics%20Thread/EEPhysics.cpp)
  samples the existing local checksum (low 32 bits, flags 1) when requested
  without a dump, before that batch's commands. The server also observes
  responses by CT and slot. Connect, disconnect, send-wait timeout and
  `RTSPhysics` load/save scope events are context. Scope exit also happens
  on error. The last recorded PT on another event can lag.
- The [recorder](https://github.com/taylorjdawson/OpenEE64/blob/a37a8241a12a8dcdfb37d3285f7e3020643aaee8/include/lle/RuntimeTrace.h)
  uses two independent rings of 65,536 × 64 bytes, at most 8 MiB per file.
  Detail and summary rotate independently. Even one summary per PT cannot
  cover the 69,210 steps from 450034 to 519244. Checksums and other events
  shorten that span. Sequence holes alone cannot identify which lane lost
  data. The next successful record carries the cumulative low 31 loss bits
  and a summary-loss flag. A final failed write can go unreported. Detail
  and bad-link budgets can suppress events without setting that flag.
- The [comparator](https://github.com/taylorjdawson/OpenEE64/blob/a37a8241a12a8dcdfb37d3285f7e3020643aaee8/tools/runtime_trace.py)
  checks record integrity and sorts by sequence. It compares common PTs
  (seed, draws, inputs, digest) and local CT checksums separately. It does
  not compare server responses, lifecycle, saves or AI. Exit 0 means retained
  samples agree, even with no CT on either side. Exit 1 means an observed
  difference and takes precedence over gaps. Exit 2 includes damage, summary
  loss or uneven keys without a difference, invalid data, repeated or
  decreasing keys and no shared PT. Both peers can miss the same prefix,
  tail or CT samples without triggering an error.

## Offline reproduction and results · 2026-12-18

From the fork root, set `PY` as in [CHECKS](CHECKS.md). Use a clean
`baa4885c4605ece9fce0c4f1e83dc65ada5f7846` checkout for the first build
(engine `9a60716f21e50d35fa4853d861a6694c535b6311`). Extract only fixture
inputs from the experiment. No branch switch, game, LAN or private inputs
are needed. Run the blocks in order in the same shell.

```sh
set -eu
umask 077
"$PY" -IB tools/xbuild.py synctest --target macos-arm64
mkdir -p build
scratch=$(mktemp -d "$PWD/build/a4.XXXXXXXX")
rev=a37a8241a12a8dcdfb37d3285f7e3020643aaee8
git archive "$rev" docs/RUNTIME_TRACE.md tests/runtime_trace_test.py \
  tools/runtime_trace.py include/lle/RuntimeTrace.h \
  "src/Low-Level Engine/Graphics Engine/GEBitmap.cpp" \
  "src/RTS Engine/Units/RTSUnit.cpp" | tar -xf - -C "$scratch"
cd "$scratch"
"$PY" -IB tests/runtime_trace_test.py
"$PY" -IB tests/runtime_trace_test.py --sanitize
"$PY" -IB tests/runtime_trace_test.py --threads
```

- `mod_sync_test` passed 12,594 checks and `mod_join_test` passed 66,358
  with zero failures. These cover file resolution and simulated package
  transport. The in-game loopback and real lobby remain untested.
- Normal, ASan/UBSan and TSan runs all exited 0. The fixture compiles
  extracted RNG and list functions with controlled nodes. It exercised
  disabled capture, permissions and exclusive creation, draw filtering,
  bad links and lifetime reuse, concurrent writers, loss and rotation
  (65,536 summary plus 64 detail records retained), and repeated-key
  rejection. Self-compare returned 0, changed input digest at PT 11
  returned 1, torn first record returned 2. Fixture write times cannot
  establish frame or tick impact.

Additional offline controls, still in the extracted directory. The first
probe starts with decoded synthetic events. The second uses the original
text comparator on synthetic rows.

```sh
"$PY" -IB - <<'PY'
import sys
sys.path.insert(0, "tools")
from runtime_trace import Event, Events, compare

def ticks(*keys):
    return Events(Event(k, 0, 0, 0x31544545, 1, k, 0, k, 1, 0, 0, 0, 0)
                  for k in keys)

assert compare(ticks(12, 13), ticks(12, 13)) == 0
assert compare(ticks(10, 12), ticks(10, 12)) == 2
right = ticks(10, 12)
right[-1] = right[-1]._replace(b=2, dropped=1 << 31)
assert compare(ticks(10, 11, 12), right) == 1
PY
cd - >/dev/null
rev=baa2a92a58eedec93d07980ca8daf3d4d97ef619
git show "${rev}:tools/harness/differential/sync_compare.py" > "$scratch/sync_compare.py"
printf '%s\n' '10 11 00000001 2 00000003 00000004 0 0' > "$scratch/a"
printf '%s\n' '10 11 00000001 2 00000003 00000004 9 1' '11 12 00000002 2 00000003 00000004 9 1' > "$scratch/b"
"$PY" -IB "$scratch/sync_compare.py" "$scratch/a" "$scratch/b"
```

Observed v1 results in order were 0 for equal PT 12–13 with no CT or
earlier context, 2 for a shared internal hole, and 1 for a seed mismatch
at 12 despite missing PT 11 and flagged loss. The text comparison returned
0 for one common row versus two rows, with different input count and lead.
All were expected. None establish full-run equality.

## Session procedure for a future candidate

These instructions describe a proposed recorder for #4. The environment
variables and decoder commands refer to v1.
Use a separate build and one consenting operator per Mac. No background
telemetry or automatic upload.

1. Before launch choose the exact run, PT interval and role aliases. Capture
   is off by default. On **each** Mac opt in for one process only, in a new
   local, non-synced directory (0700). Keep test fixture variables unset.
   V1 reads `EE_RUNTIME_TRACE` at first use. Give it a unique absolute
   filename outside game and profile directories. Leave `EE_TRACE_LINKS`
   unset. The open is exclusive, mode 0600. Relative paths, existing files
   and open failures silently disable v1. Verify a new growing file before
   resume. Require a visible armed, active, failed or losing-data indicator
   with counters on the candidate. Missing capture invalidates coverage.
2. Start before loading. Limit one match per v1 process. Use distinct run
   segments on a future recorder for rehost and reload. Stop by exiting
   normally, clear both variables before later launches and verify file
   closure. For a crash preserve the last readable segment. Never assume
   the last accepted event reached disk.
3. Decode v1 only with the pinned tool in the extracted directory. Inspect
   each closed file locally. The two-file invocation needs both inputs in
   one private workspace. Use it for co-located fixtures. Keep match traces
   on their respective Macs. For #4 compare locally computed SHA-256 hashes
   of ordered 1024-PT blocks (schema, bounds, counts and simulation fields
   only) via manually reviewed private summaries. Drill down to individual
   PT and field hashes in the first unequal block. Report unavailable
   comparisons as blocked.

   ```sh
   "$PY" -IB tools/runtime_trace.py "$LOCAL_TRACE"
   "$PY" -IB tools/runtime_trace.py "$HOST_TRACE" "$CLIENT_TRACE"
   ```

4. For #4 budget a 4 MiB preallocated queue per Mac and up to four
   32 MiB segments per session, at most two sessions. Include pinned failure
   windows in the cap. At capacity rotate only disposable segments, otherwise
   stop capture visibly. Share only a manually reviewed [case report](MULTIPLAYER.md#verdict-and-minimum-report).
   Never include names, addresses, host paths, chat, credentials, raw packets,
   save contents, traces, absolute timestamps, system reports or memory.
   Treat match IDs, content digests, seeds and slots as private unless
   synthetic or explicitly cleared. Delete the selected session directory
   and any private comparison summaries after review, within seven days, and
   verify removal on both Macs. V1 has no retention manager.

## Finding the first difference

For #4, emit a versioned run header with manifest, role, initial PT, schema
and coverage flags. Give every lane a segment number, sequence and committed
range, record integrity checks, explicit wrap/drop counters and a clean
footer with last produced and persisted keys. Validate lengths, schema and
ordering before comparing. A torn tail, missing footer, unexpected reset,
duplicate, partial segment, unpaired key or unexplained loss makes the
affected comparison **inconclusive**. Keep any observed mismatch visible.

1. For each segment verify both planned endpoints and every intervening PT.
   Align on completed PT, phase and ordinal, never wall time. Keep a separate
   CT-to-PT mapping at checksum generation. Match every requested CT to both
   local samples and server responses by slot. Do not assume one CT per PT
   or infer the first PT from a CT number. Report CT-only differences as
   such until narrowed.
2. Compare ordered external inputs at dispatch (count, slot, type, selected
   stable IDs, targets, coordinates and simulation flags hashed from approved
   typed fields), then state before and after each step. Distinguish targeted
   local UI traffic from simulation commands and AI output. Compare each
   engine and AI RNG state, interval draw count, seed changes, engine
   checksum where sampled, PT world digest and per-slot AI digest. Log
   request, start, serialization or restore boundary, version, completion
   code and verified file outcome for saves and loads using opaque ordinals.
3. Report the last matching boundary and earliest **observed** difference
   per stream. Different external inputs invalidate a controlled replay.
   If inputs agree, narrow by phase, stable RNG source ID and draw ordinal,
   then AI section, order and state transition. A pre-step difference can
   originate in the preceding step or the intervening drain. Never reseed,
   suppress OOS or change orders to force agreement.
4. Claim a first differing measured PT only with a known equal starting
   state, complete comparable coverage through that PT and a repeat with
   identical inputs. If rotation erased the prefix, rerun from the same
   checkpoint with sufficient capacity or shorter overlapping windows,
   verifying the same input and state history at each overlap. Prefer
   bounded per-block summary hashes from the start plus detailed windows
   on replay. Never stitch unrelated matches. A first measured difference
   still needs a reproduced causal transition before proposing a fix.

For a crash or suspected stall, record the last completed PT and CT on each
side, active phase, heartbeat, queue depth, oldest pending command and save,
timeout/retry, departure and disconnect results. During expected play,
flag 10 seconds without PT progress, sample again after 10 seconds and
distinguish pause, load, peer wait, growing backlog and stopped simulation.
Keep a local thread sample or crash report and build symbols privately.
Summarize only phase, exception category, relevant function and peer
progress. [List cycles](../investigations/unit-list-cycles.md), a
[carrier fault](../investigations/carrier-boarding.md) and an
[unresponsive save](../investigations/other-incidents.md) need independent
evidence. Missing phase exit alone can be loss.

## Instrumentation gates for #4

A v1 writer takes a try-lock, reads two clocks and issues synchronous
`pwrite` for each accepted event, potentially inside an engine lock.
Contention drops events. A stalled write can delay simulation or networking.
Prefer fixed-size records copied to bounded queues without waiting, allocation
or disk I/O under engine locks. Drain off-thread. Drop detail first and count
known losses. Treat an uncommitted crash tail as unknown. Test slow and full
storage, denied open, abrupt termination, truncation, unequal windows and
rotation on both sides. Capture failure must leave play and OOS checks intact.

Keep intrusive link checks out of normal sessions. Even an extra backlink
read can fault on a stale pointer. The recorder can still attempt reads after
its write budget runs out.
Reserve those probes for isolated instrumented fixtures with sanitizer
coverage. Never walk or repair suspect lists in a capture hook.

**Proposed acceptance budgets, unmeasured.** Compare the same optimized
candidate without hooks, with hooks disabled, and with summary capture
enabled. Include asymmetric recording on each side. Use the same independent
timing and state checks in every configuration. Verify that disabled
capture opens no file. For each role run five repetitions per configuration,
rotating order, with a 60-second warmup and ten minutes of fixed inputs,
including combat and save/reload. Hold frame cap, view, PT rate and workload
constant. Repeat on the long [A5](README.md) run.

- Per Mac record p50/p95/p99 and maximum frame, simulation-step and
  command-to-execution latency, missed tick deadlines, CPU, memory peak,
  bytes written, queue high-water mark and losses. Compare medians of run
  percentiles against the build without hooks on that Mac. Proposed limits
  for p95 and p99 increase are 2% disabled and 5% enabled. Report absolute
  differences for zero baselines. Investigate new deadline misses or stalls.
- Require identical applied inputs, decisions, RNG, state, save results and
  comparable checksums across configurations and peers, no new stalls, crashes or OOS,
  and no missing required summaries. A disabled run needs an independent
  comparison source. Without one, determinism remains unverified. Rework
  and repeat if the recorder changes the outcome or exceeds the budget.
