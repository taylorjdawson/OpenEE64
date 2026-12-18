# Four-hour summary capture · #4

[Status](STATUS.md) · [Capture procedure and v2 limitations](LOCAL_TRACE.md) · [Protocol](https://github.com/taylorjdawson/OpenEE64/blob/6f5103f1f16a71d5d50e34fd45cd3ec7e93c9490/docs/age-of-ai/DIAGNOSTICS.md)

**Offline only · 2026-12-18.** Branch `codex/aoc-trace-retention` preserves
`3d9eb5a` and incorporates the fork handoff through `cd1e44e`. The synthetic
four-hour workload fit in **36,352 bytes per peer**. One changed command
at pre-step PT 20 made the first 1,024-step block unequal. Without a
detailed replay, the evidence identifies only that block.

## Choose evidence before launch

Recording is off by default. The existing explicit opt-in without a mode,
or with `EE_TRACE_MODE=detail`, still produces a full-detail EET2 file.
For a long session add `EE_TRACE_MODE=summary` to the same per-process
environment. A mode alone arms nothing. An unknown value refuses capture.
Keep the [same private directory, run manifest, retention and deletion
rules](LOCAL_TRACE.md#capture-and-review) for both modes.

For a future authorized trial, set the exact seven-field plan before
starting the isolated candidate. The example below is the synthetic host
plan. It assumes CT 100 at start, exactly four steps per CT, 47 saves
and one load. Use role 2 for the corresponding client. Actual lobby,
timer and shutdown behavior still need verification. Do not assume the
fixture's counters will match a game.

```sh
EE_TRACE_MODE=summary EE_RUNTIME_TRACE="$TRACE_ROOT" EE_TRACE_MANIFEST="$run_hash" \
  EE_TRACE_PLAN="1:0:287999:100:72099:47:1" "$CANDIDATE"
```

Check stderr for `Trace active, local summary only` and the event capacity.
The file starts with a header and plan. At 20 steps/s a full block takes
51.2 seconds to accumulate. Exit normally to commit the final partial
block, coverage and footer. Verify the terminal counts and inspect each
closed file locally. Exchange only manually reviewed private block files
when authorized. No upload is built in.

```sh
"$PY" -IB tools/runtime_trace.py "$LOCAL"
"$PY" -IB tools/runtime_trace.py "$LOCAL" --blocks "$OUT"
"$PY" -IB tools/runtime_trace.py "$LOCAL" --peer "$PEER_OUT"
```

Single-file exit 0 means locally complete. Paired exit 0 means the recorded
block digests agree. Exit 1 reports an observed difference. Exit 2 means
inconclusive and takes precedence over mismatches. A co-located synthetic
pair can still show an unequal common block before a damaged tail.
Incomplete traces cannot export a private comparison file. The two formats
cannot be compared directly. EES1 refuses `--detail`. Reproduce the same
inputs from a trusted earlier checkpoint using short EET2 captures to
investigate an unequal block. Do not splice runs or infer a first divergent
action, exact RNG call, complete command equality or AI state from a digest.

## Storage and validation

- Both modes share the two exclusive 0600 file slots under one owner-only
  0700 directory. The 32 MiB per-file ceiling and 4 MiB producer queue
  remain in place. Summary mode adds fixed worker state, including up
  to 256 simultaneous unresolved checksum CTs. Overflow invalidates
  evidence. No producer performs hashing, disk I/O or waiting.
- The worker consumes the same numeric events and clears processed
  summary queue entries. It never writes those events to disk in EES1.
  Each block stores two 64-byte records with bounds, counts, cumulative
  loss and validation flags, and a domain-separated SHA-256 over ordered
  simulation metadata. It includes pre/post seeds and draws, broadcast
  types, originating slots and ordinals, CT batches and local checksums,
  and save/load boundaries and return codes. Exclude targeted traffic
  from the digest after accounting for its count. Connection, timeout
  and no-progress observations provide limited role-specific context.
  Original command arguments, state snapshots and packet contents are
  outside coverage. Keep hashes and all capture files private.
- The server joins replies by CT across block boundaries. Both slots must
  respond exactly once and agree with the sampled value. A server mismatch
  flag indicates a disagreement observed during capture. Responses may
  arrive later than their originating block. The final coverage digest
  binds the manifest, ordered CT-to-PT mapping, request schedule and client
  slot. Equal sample counts at different CTs cannot certify a match.
- Queue slots wrap. Disk blocks append from the beginning without rotation.
  A mandatory final block holds any remaining steps and late events, even
  at an exact multiple of 1,024. For S steps a complete file occupies
  `256 + 128 * (floor(S / 1024) + 1)` bytes. The summary ceiling is
  16,777,216 accepted events, about 58 events per step over the fixture
  duration. Even one malformed completion per event would use at most
  2,097,536 bytes. Capacity depends on traffic, not elapsed hours.
- At capacity capture stops on the next attempted event, flags the loss
  and leaves gameplay alone. A full queue or producer contention drops
  events and invalidates the result. A missing footer makes final loss
  unknown. An abrupt exit can lose the current block and queued work.
  Integrity and sequence checks detect accidental damage, not forgery.

## Reproduce without a game

Use the Python environment and build prerequisites from [CHECKS](CHECKS.md).
The test drives the actual macOS recorder at accelerated speed. Only the
fixture throttles at high queue occupancy to let the worker keep up.

```sh
for suite in runtime_summary runtime_trace
do
  "$PY" -IB "tests/${suite}_test.py" || exit 1
  "$PY" -IB "tests/${suite}_test.py" --sanitize || exit 1
  "$PY" -IB "tests/${suite}_test.py" --threads || exit 1
done
"$PY" -IB tests/runtime_summary_test.py --capacity
"$PY" -IB tests/runtime_trace_test.py --bench
"$PY" -IB -u tools/xbuild.py game --game ee --target macos-arm64 -j 6 --incremental
```

Both suites passed normally, under ASan/UBSan and separately under TSan.
The detail microbenchmark retained 48,001 events with no loss and equal
final seeds in all three modes. In a separate compatibility check, the
synthetic H/C driver from tests/runtime_trace_test.py wrote full-detail
pairs with each version's headers. Both the archived `3d9eb5a` and
current decoders accepted both pairs. No game performance was measured.

The macOS arm64 host and native AoC module built with 410 of 514
overrides. The final incremental build included both EES1 hash domains
in the host. Deep strict signature verification passed. Retail table
checks and data mod generation were skipped because this isolated build
has no converted game data. Active hook coverage remains unverified.

| Synthetic workload | Outcome |
|---|---|
| 288,000 steps at 20/s, 72,000 CTs, 14,400 checksums, 216,000 broadcasts with bursts, 47 saves, one load | 979,298 host and 878,498 client events, zero drops. Each retained 281 full blocks and a 256-step tail. Independent Python encoding matched the first block. |
| Repeated queue wraps, changed input at PT 20, changed save code at PT 6000 | First unequal blocks began at PT 0 and PT 5120 respectively. Subsequent input-test block hashes agreed. |
| Different CT requests with equal counts, missing peer response, 256-entry reply table exhausted, unequal plans | Inconclusive. A complete server reply mismatch returned 1. |
| Reordered, removed, torn or appended records, abrupt exit, final drop, same-role pair, mixed formats | Inconclusive. The abrupt-exit fixture retained eight full blocks with unknown tail loss. |
| 16,777,216 accepted events plus one attempted timeout | One loss, capture stopped, comparison inconclusive. Existing captures survived a third attempt. |

**Next gate.** Coordinate the game slot through #5. Verify active host
and native module paths, the real plan, queue occupancy, loss, matched
inputs, paired save/reload, long-run comparison and independent frame,
tick and command latency tails on both Macs. Include asymmetric capture.
No game, live telemetry or paired session ran during this step.
