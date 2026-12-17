# Runtime diagnostics on macOS

This prototype is off by default, including in release builds. It needs a build
containing these changes. Use a fresh process per peer, the same revision and
simulation settings, and one match from the same checkpoint. Record the build
revision and host/client roles separately. Never copy a trace into the game
folder or a public report.

## Capture and compare

Set these in the environment of a future diagnostic process only. Use a private
local directory and a new absolute filename for each run. For example, in the
shell that will run the executable directly:

```sh
export EE_RUNTIME_TRACE="$TMPDIR/host-01.eet"
# Optional for a short list-corruption investigation
export EE_TRACE_LINKS=1
```

Use a different file on the other Mac. Finder may not inherit the shell's
environment. The first hook attempts exclusive creation with mode 0600. An
existing file, relative path or open failure disables capture silently. Verify
a new file appears. To disable for subsequent launches, use
`unset EE_RUNTIME_TRACE EE_TRACE_LINKS`. There is no live toggle. Leave the
test fixture variables unset. In particular, EE_TEST_SYNC walks the world and
computes additional checksums. This recorder only observes existing values.

After exit or a crash, keep the original files private. The OS may purge temporary
files. Preserve needed traces in private storage before rebooting. From the repo:

```sh
python3 -IB tools/runtime_trace.py host-01.eet
python3 -IB tools/runtime_trace.py host-01.eet client-01.eet
```

The first form prints events in writer order. Look for the earliest bad_link,
the preceding operation on that lifetime and an unmatched phase start. A missing
end can also mean loss. The second compares the common pre-step physics ticks
and, separately, local checksums by communications tick (CT). Exit 1 indicates
an observed difference, 2 covers invalid or incomplete comparisons, 0 means
matching retained samples. A mismatch takes precedence over gaps. No checksum
samples on either side permits a tick-only comparison. Repeated or decreasing
keys are ambiguous and rejected. Rotation can remove the initial divergence.
A matching window cannot certify lockstep.

## v1 events

Two independent circular regions of 65,536 records each share one file (8 MiB
maximum, potentially sparse). Each little-endian record is 64 bytes, Python
`<QQQ10I`. It contains a process sequence, monotonic and Unix nanoseconds,
magic 0x31544545, kind, last recorded tick (initially UINT32_MAX), loss word,
five unsigned payload words and FNV-1a over the first 60 bytes. The low 31 loss
bits count skipped or failed writes modulo 2^31. The high bit flags any lost
summary event. A later successful write reports loss. Sequence gaps also arise
when one region wraps before the other. Hash checks detect most torn writes.

| Kind | Payload in order |
| --- | --- |
| 1 tick | Completed physics ticks, current seed, draws since previous boundary, broadcast input count and ordered digest |
| 2 local, 3 peer | CT, existing low 32 checksum bits, originating slot. Peer samples are server observations. |
| 4–7 connect/disconnect | Client attempt and return for each, result code on return |
| 8 timeout | Server send-to-all wait attempt number, including the terminal timeout |
| 9–12 load/save | Enter and leave RTSPhysics load, then corresponding save kinds. Leave includes errors. |
| 13 bad_link | Unit ID, reason, lifetime tag |
| 32–39 detail | Reset, invalidate, free node, owner insert/remove, tile link/unlink, resort. Unit ID (zero at reset), reserved, lifetime tag |

The tick hook follows input draining and precedes the normal tick draw. The
first boundary binds the generator, so earlier draws are unavailable. Only
Generate and NextInSeries on that thread and generator count. Reseeding and
direct state writes do not. The input digest starts at 2166136261 each interval
and applies `(hash XOR (type | slot << 8)) * 16777619` modulo 2^32 for each
non-targeted message before dispatch. Identical metadata can hide different
payloads. No message bodies, player names, addresses, pointers, credentials,
retail content or save bytes are recorded. Seeds, slots, unit IDs and timestamps
can still reveal match activity. There is no upload.

Align peers by simulation keys. Monotonic time measures local intervals only.
Wall time can jump and includes clock skew and network delay. Compare wall
offsets at several shared CTs only as rough context. The tick on other events
can lag, especially while processing the next batch or loading.

## Mutation evidence and costs

With EE_TRACE_LINKS=1, the recorder checks the fields the writer is about to
overwrite, without a traversal. Reasons 1/2 are the owner successor/predecessor
backlinks, 4/8/16 the tile successor/dummy head/predecessor, 32/64 a displaced
owner/tile successor on insertion and 128/256 tile/owner self-insertion. These
are observations of unexpected state, potentially during reconstruction.
A stale pointer can fault at the extra read. Nothing repairs links or skips work.
Reset assigns a process-local lifetime tag via a 16,384-entry direct-mapped table
(256 KiB on arm64). Collisions can yield zero. Lost resets can leave stale tags.
These are reset generations, not authoritative pool ownership.

A writer takes one atomic try-lock and drops on contention. Each accepted event
uses two clock reads and a synchronous pwrite, without stdio buffering, signal
handlers or fsync. The OS can stall a writer even inside an engine lock.
Process crashes usually leave completed writes readable. Power loss, disk
errors and a final incomplete event can lose evidence. Detail is limited to 64
writes per recorded tick plus eight fault records in the summary region, with
the same allowance before the first tick. The cap limits writes, not attempted
checks. Normal summary traffic scales with actual engine events. Old files
are never deleted. The cap is per file. Disabled hooks still check recorder
state and RNG calls compare a thread-local pointer. Other platforms compile
these hooks out.

## Offline validation and remaining work

Run `python3 -IB tests/runtime_trace_test.py` on macOS, then repeat with
`--sanitize` and separately `--threads`. The test extracts the actual RNG
and list functions into a controlled fixture and exercises rotation, concurrent
writes, corruption, input differences and lifetime reuse. Its local write timing
does not predict frame latency.

Before upstream adoption, measure disabled and enabled frame tails on matched
Macs, confirm native AoC hook coverage, and compare a controlled save/reload
and a long paired run. If writes perturb timing, test a bounded background
queue with explicit loss and crash-tail accounting. Add stable source IDs for
RNG call sites, canonical per-command numeric fields after privacy review,
allocator checkout/return tags, owner bucket and pointer-repair events, and
whole-save result codes. Avoid inferring these from object addresses or
serializing arbitrary messages. Port the sink and verify each platform before
enabling elsewhere.
