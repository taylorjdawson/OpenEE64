# A4 handoff · Close a controlled classic capture

[Capture helper](../../tools/harness/differential/sync_capture.py) · [Synthetic tests](../../tools/harness/selftest/test_sync_capture.py) · [Preflight](SYNC_PREFLIGHT.md) · [A0 source recovery](https://github.com/taylorjdawson/OpenEE64/issues/1) · [Fixed interval for #5](FIXED_INTERVAL.md)

Use this offline helper for a **new** default eight-column `EE_TEST_SYNC`
run. It creates a private `classic-sync-v1` sidecar for the paired preflight.
It cannot recover provenance for existing logs. It never starts the game,
edits the writer or transfers evidence.

## Inputs to agree before capture

Create a private UTF-8 JSON plan per side. Use the exact
[preflight metadata contract](SYNC_PREFLIGHT.md#metadata-contract) with
`log_sha256` **absent**. Include these three additional fields.

| Field | Required value |
|---|---|
| `first_pt`, `last_pt` | Inclusive unsigned completed physics tick bounds from the test design. Use the same interval on both sides. |
| `input_kind` | `commands` for a nonempty verified schedule or `verified-empty` only for an independently verified absence of external inputs. |

In particular, set the agreed pair ID, distinct A/B aliases, full engine
and AoC source pins, actual map, seed, physics rate, AI count, start identity,
`mode` of `classic`, `schema` of `classic-sync-v1` and `checksum_flags` of
`0x7f`. Preserve the exact plan bytes. No fields are optional or inferred.

The two expected SHA-256 values must come from the trusted test design.
At close supply **separate regular files** from independent verification on
this side. The helper checks exact byte digests, without normalizing text.

- `manifest_sha256` covers the [resolved simulation manifest](MULTIPLAYER.md#join-and-start)
  with build and patch identity, native overrides and order, data, rules,
  slots, settings and capture mode. Verify actual loaded components against
  the design. Exclude paths, names, signatures and other local details.
- `inputs_sha256` covers the ordered external command schedule, including
  PT, phase, slot, ordinal and normalized arguments. Verify what was applied
  independently of the text log. Even for `verified-empty` supply a verified
  zero-byte file and its digest. An absent recording, a zero input count or
  a lack of manual clicks cannot justify an empty schedule.

Use the same agreed encoding for planned and observed artifacts. Never
substitute a copy of the plan, the other side's evidence, a placeholder,
a digest string in a file or an empty file created to fill a gap. The helper
checks the supplied hashes and file identities. It cannot establish the
meaning or authenticity of arbitrary artifact bytes.

## Safe invocation for A0

Keep the A4 tooling outside the clean A0 checkout. Use an isolated writable
profile and data copy and one game process per Mac. Use an absolute Python
3.12 path in `PY`, this helper's checkout root in `A4`, a private local
directory outside Git in `PRIVATE_ROOT` and the verified plan path in
`PLAN`. Use absolute paths throughout. Run in a dedicated shell on a
filesystem supporting hard links.

**Before launch**, reserve the exact output path. Stop on any error.

```sh
set -eu
umask 077
: "${PY:?}" "${A4:?}" "${PRIVATE_ROOT:?}" "${PLAN:?}"
CAPTURE="$A4/tools/harness/differential/sync_capture.py"
OUT=$(mktemp -d "$PRIVATE_ROOT/classic.XXXXXXXX")
LOG="$OUT/sync.log"
"$PY" -IB "$CAPTURE" prepare "$LOG" --plan "$PLAN"
```

For the separately authorized controlled run, use this same `OUT` with
`--out "$OUT" --sync --lockstep`. Preserve the AoC config as described in
[CHECKS](CHECKS.md#a0a1--short-game-comparison). Keep custom checksum
and dump variables unset. The writer must open the reserved file in place,
as [the existing writer](../../src/Empire%20Earth/Empire%20Earth/EETestFixture.cpp)
does. Never replace it, concatenate runs or copy old rows into it. A gzip
writer may instead reserve a `.gz` path upfront. The standard harness
writes plain `sync.log`.

**A0 limitation.** The [recovery report at 6c10f28](https://github.com/taylorjdawson/OpenEE64/blob/6c10f28426bd393a94787ed6e42199a706bdffbe/docs/age-of-ai/A0.md#seed-106-opening-comparison)
records uneven endpoints and missing metadata on earlier runs. The seed
106, 15-second smoke check on Continental or Planets Small gives no
guaranteed final PT or verified input record. Do not use its observed
end tick to fill in a plan. Keep those smoke results
separate until a controlled runner supplies both bounds and evidence.
Use a separate pair for each map and revision.

**At close**, first verify successful completion, writer exit and no further
writes. Verify the actual build, settings, start state and inputs. Set
`MANIFEST` and `INPUTS` to the corresponding independent evidence paths.
Only then run this once in the same shell.

```sh
: "${MANIFEST:?}" "${INPUTS:?}"
"$PY" -IB "$CAPTURE" close "$LOG" --plan "$PLAN" \
  --manifest "$MANIFEST" --inputs "$INPUTS" --verified-closed
```

Exit 0 creates `$LOG.json` with the exact SHA-256 of the uncompressed log,
including line endings. Keep each plan with its local evidence. Repeat
independently on the other side. Where an authorized pair is already
available together, set `LEFT` and `RIGHT` to the two log paths and
`FIRST` and `LAST` to the predeclared common bounds.

```sh
"$PY" -IB "$A4/tools/harness/differential/sync_preflight.py" \
  "$LEFT" "$RIGHT" --expected "$FIRST" "$LAST"
```

## Failure and evidence boundaries

- Preparation requires an unused path. A private `.prepared` receipt binds
  the plan bytes and reserved log identity. Close claims it with an exclusive
  `.attempted` link before validation. Keep both private with the capture.
- Close rejects missing or inconsistent evidence, changed files during
  inspection, malformed rows, gaps, repeats, wrong endpoints and damaged
  gzip streams. The helper stages and validates a complete mode-0600 JSON
  file before linking it into place without overwrite.
- Exit 2 means stop. Preserve failures privately and start a new run in a
  fresh directory. Never remove markers, repair rows, change bounds or
  recreate a lost sidecar. A forced interruption can leave staging files.
- `--verified-closed` is an operator assertion. File checks can detect
  changes during reading but cannot prove writer exit or prevent deliberate
  substitution. A well-formed change before hashing needs independent
  evidence to detect. Sidecar creation alone establishes no paired result.
  Even matching samples cannot qualify LAN or prove full state equality.

## Local verification

Branch `codex/a4-capture-metadata` on preflight `6f5103f`. From the A4
checkout with Python 3.12.16, run

```sh
python3 -IB tools/harness/selftest/test_sync_capture.py -v
python3 -IB tools/harness/selftest/test_sync_preflight.py -v
```

All 15 capture tests and 17 existing preflight tests passed on synthetic
data. Tests cover exact LF and gzip CRLF hashes, paired timing-only matches
and simulation differences, missing facts, changed inputs, log corruption,
replacement, simultaneous closes, failed staging and refusal to overwrite.
The invocation blocks above also passed end to end with synthetic rows
and a timing-only difference. No private data, game launch, live writer,
binary recorder or LAN run was used.
The next blocker is independent manifest and applied-command evidence from
a fixed-interval classic runner on the [recovered A0 revision](https://github.com/taylorjdawson/OpenEE64/tree/dbd81c9d4a9afb902ca04d455d0a88c069905a62).
