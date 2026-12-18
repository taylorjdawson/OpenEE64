# A4 handoff · Classic text log preflight

[Protocol](MULTIPLAYER.md) · [Evidence limits](DIAGNOSTICS.md) · [Checker](../../tools/harness/differential/sync_preflight.py) · [Synthetic tests](../../tools/harness/selftest/test_sync_preflight.py)

Use this offline check for **two closed, independently recorded classic AoC
logs of the same setup**. It answers whether the default `EE_TEST_SYNC`
fields agree over a specified interval. A match cannot certify LAN stability,
input equivalence, AI state, persistence or the cause of a divergence.

## Reproduce without game files

From the fork root with Python 3.12, using only the standard library, run

```sh
python3 -IB tools/harness/selftest/test_sync_preflight.py -v
python3 -IB tools/harness/selftest/test_sync_preflight.py --demo
```

The demo creates temporary synthetic log pairs and metadata, runs the actual
CLI with `--expected 10 12`, prints each report and checks its exit code.

| Observed demo | Coverage | Exit |
|---|---|---|
| Timing differs at PT 10, simulation fields match | 3 of 3 | 0 MATCH |
| Seed and checksum differ at PT 11 | 3 of 3 | 1 DIFFERENT |
| Right log skips PT 11, seed differs at PT 12 | 2 of 3 | 2 INCONCLUSIVE |

## Run on an authorized pair

Use one run segment per log. Establish the inclusive range of **completed**
physics ticks (PT) from the test plan before inspecting the logs. Set
`LEFT` and `RIGHT` to distinct private log paths, with the adjacent JSON
files described below. For a planned interval of 450034 through 519244 use

```sh
python3 -IB tools/harness/differential/sync_preflight.py "$LEFT" "$RIGHT" \
  --expected 450034 519244 --min-common 69211
```

The endpoints must match exactly. The checker never crops extra rows or
infers expected bounds from the observed intersection. Set `--min-common`
to the required positive sample count (default 2). Even a smaller minimum
cannot waive a gap or a missing endpoint. Without `--expected FIRST LAST`
the report is exploratory and always exits 2. This catches matching logs
that both lost the same prefix or tail. A time-limited harness run alone
does not establish a final expected PT.

Keep raw logs and metadata private, outside Git. Only compare private pairs
already available together with authorization. No automatic transfer or
upload occurs. Review the output before sharing the [case summary](MULTIPLAYER.md#verdict-and-minimum-report).

## Metadata contract

This checker introduces a separate record for each log. Append `.json` to
its filename, e.g. `sync.log.json` or `sync.log.gz.json`. The existing
POSIX harness does not generate these records. Its summary and lobby files
alone cannot establish the loaded simulation configuration.

Example for side A of the synthetic demo, with placeholder revision and
manifest values. Use actual verified values for a real pair. Each field is
required exactly once, in a flat UTF-8 JSON object of at most 16 KiB.
Unknown fields are rejected.

```json
{
  "schema": "classic-sync-v1",
  "pair": "synthetic",
  "side": "A",
  "mode": "classic",
  "engine_revision": "1111111111111111111111111111111111111111",
  "aoc_revision": "2222222222222222222222222222222222222222",
  "manifest_sha256": "3333333333333333333333333333333333333333333333333333333333333333",
  "map": "Continental",
  "seed": 106,
  "pt_rate": 20,
  "ai_players": 2,
  "start": "fresh",
  "inputs_sha256": "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
  "checksum_flags": "0x7f",
  "log_sha256": "c0783f38e04c5be06623056f4fcefdd402b2599c1c660b9d319917458d786fc4"
}
```

- Use distinct aliases A and B and one opaque pair ID (1–64 ASCII letters,
  digits, dots, underscores or hyphens). Keep real names, machine details
  and paths out. Each log has its own SHA-256 over the uncompressed bytes,
  including line endings. Bind it at capture close, before later handling.
  For a plain log use `shasum -a 256 < "$LEFT"`. For gzip hash the original
  bytes before compression. Recomputing a lost binding cannot prove origin.
- Every other value must agree. Use full lowercase Git SHAs for engine and
  native AoC. Hash the identical-format, independently resolved [simulation
  manifest](MULTIPLAYER.md#join-and-start) including patches, build options,
  module order, simulation data, rules, slots and effective settings. Include
  capture mode and distinguish paired sessions from repeated local runs.
  Exclude side-specific details. Use lowercase hex for every digest.
- Record the map label, signed 32-bit starting seed, positive integer PT rate,
  AI count (0–8), and `fresh` or the verified host checkpoint SHA-256.
  The start seed is separate from the RNG state sampled on each row.
  `inputs_sha256` covers the agreed ordered external command schedule
  (PT, phase, slot, ordinal and normalized arguments). Use the empty byte
  stream only for a verified no-input schedule. Missing provenance blocks
  a conclusive comparison. Do not copy metadata between runs to obtain a pass.

The check validates declarations and recomputes the log hash. It cannot
verify that the declared binaries actually ran, the same commands executed
or two identically labelled captures were independent. Keep C0 and C1 pairs
separate. For exploratory comparisons across revisions the existing
[sync_compare.py](../../tools/harness/differential/sync_compare.py) still
compares a common prefix.

## Interpret the report

The [writer](../../src/Empire%20Earth/Empire%20Earth/EETestFixture.cpp)
emits space-separated ASCII. The checker requires LF or CRLF even on the
last row. Completed PT, current tick and unit count are unsigned decimal.
Seed, adjusted world checksum and continent checksum are eight hex digits
each. Input count and lead are signed decimal timing observations only.
Custom flags and extra map-window columns are unsupported.

The checker streams in PT order and compares retained rows by completed PT.
It reports malformed and partial lines, repeated PTs, backward steps,
gaps, unequal endpoints and insufficient overlap. It retains the first
increasing sequence, skipping malformed or non-increasing rows and recording
the first error of each kind per side. A restart invalidates the run.
Counts and the earliest observed difference describe only retained samples.
For a damaged or misordered log, earlier evidence could be missing.

Exit 2 takes precedence over a visible difference if coverage, integrity or
compatibility is unresolved. A field difference on incompatible inputs has
no causal interpretation. With complete coverage and compatible metadata,
exit 1 identifies the first observed simulation mismatch and exit 0 reports
matching samples. The separate timing line changes neither result.

## Local evidence · 2026-12-18

Branch `codex/a4-replay-preflight`, based on A4 `adcb38f` and fork
`baa4885` (engine `9a60716`). All 17 synthetic tests passed with Python
3.12.16, including corrupt gzip, invalid metadata, changed log content,
shared gaps, missing bounds, malformed rows and an injected final checksum
difference across 69,211 rows. Only the interval of that last test comes
from the [paired incident](../investigations/simulation-divergence.md).
The streaming merge also agreed with an independent keyed comparison for
500 generated pairs with missing ticks, simulation and timing differences.

No game launch, private capture, binary trace, live LAN or AoC build was
tested. The next blocker is an authorized matched classic pair with
independent run records, known input provenance and predetermined PT bounds.
Validate those records on A1 before interpreting real replay differences.
