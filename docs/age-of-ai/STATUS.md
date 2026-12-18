# Age of AI handoff

**Last evidence review · 2026-12-17** · [Plan and checks](README.md) · [Incidents](../investigations/README.md)

**Next task — A0.** Preserve the tested Stability 1.0.6 source and fixtures
on a clean fork branch. Recheck the three patch inputs against the private
build record before applying them to `baa2a92`. Keep the installed app intact and
exclude unrelated network experiments.
If the inputs are unavailable, record A0 as blocked and take the A2 inventory.

**Current scope.** The feasibility assessment is complete. The Mac module,
combined AoC behavior and two-Mac compatibility still need engineering and
tests. Keep existing matches on their matching builds.

| ID | State | Owner / branch | Next action or required evidence |
|---|---|---|---|
| [A0 · #1](https://github.com/taylorjdawson/OpenEE64/issues/1) | Ready | — | Reconstruct 1.0.6 and publish the reviewed source and fixture revisions on the fork. Repeat the focused checks. |
| A1 | Waiting on A0 | — | Rebuild the newer engine with AoC and classic AI. Check the minimap, save round trip and paired control. |
| [A2 · #2](https://github.com/taylorjdawson/OpenEE64/issues/2) | Ready for inventory | — | List required arm64 symbols and unresolved calls now. Build and test the optional module against A1. |
| A3 | Waiting on A1–A2 | — | Prove actual AoC behavior, module ordering and continued play after reload. |
| [A4 · #3](https://github.com/taylorjdawson/OpenEE64/issues/3) | [Protocol drafted](MULTIPLAYER.md), offline checks passed | — | Validate [diagnostics #4](https://github.com/taylorjdawson/OpenEE64/issues/4) on A1, then run the paired protocol on A3. |
| A5 | Waiting on A4 | — | Run the release matrix on one candidate and link the results before a release decision. |

A2 inventory and A4 test design can proceed independently of A0. Coordinate
shared engine changes with A1. Keep the existing
[simulation divergence](../investigations/simulation-divergence.md) investigation
separate and compare its findings against A1 and A4.

## Evidence at handoff

- **A0 · Source check.** All three patches and five external fixture files
  matched the recorded SHA-256 values. A dry run of all three patches against
  a temporary Git index at `baa2a92` passed. A clean rebuild is still pending.
- **A0 · Local build record.** Stability 1.0.6 used the Minimap host and a
  rebuilt AoC module. The original fixtures reproduced both faults. Patched
  sanitizer runs covered 1,024 AI launches and each of 13 texture load failures.
  Join matching and save registration passed. The published
  [earlier branch](https://github.com/taylorjdawson/OpenEE64/tree/35126c4f07de9cffb4c59bdb1b3e09ba9fb8e083)
  provides save and minimap history. Reconcile it with the private patch set.
- **A0 · Limited play.** Seed 106, two AI players, 412 ticks on Planets Small
  and 408 on Continental. Continental matched 1.0.5 across six fields for
  408 common ticks before the changed behavior. The sampled old saves passed a
  structural check. One copied save advanced 66 ticks in single player.
  Two 1.0.5 fixture runs produced no new save. A fresh 1.0.6 save and reload,
  exact late-game takeoff, visual cliff check and extended two-Mac play remain open.
- **A1–A2 · Source assessment.** Fork `develop` reviewed at `66e35cb` with engine
  `9a60716`. Patch dry runs and generator inspection found the issues in the
  [plan](README.md). No combined build or paired Age of AI result yet.
- **2026-12-18 · A4 · `codex/a4-multiplayer-diagnostics`.** [Offline results
  and commands](DIAGNOSTICS.md) at `baa4885` (engine `9a60716`) include
  12,594 sync and 66,358 join checks on macOS arm64, zero failures.
  Trace `a37a824` passed normal, ASan/UBSan and TSan fixtures. Synthetic
  comparisons confirmed that matching samples can omit history or checksums.
  No game, native AoC or AI execution, timing study or LAN trial. The
  [first divergence](../investigations/simulation-divergence.md) remains open.
  Next verify active capture and overhead on a separate classic candidate.
  Paired replay needs private inputs and two Macs.

## Updating this page

Use the linked issues to claim work and coordinate across clones. Keep this
table current with the owner or branch, observed state and next action.
Closing a scoped issue such as the A2 inventory leaves the rest of that
milestone open. Add a concise entry
below for each material outcome. Replace superseded summaries with links to
the durable evidence in Git. Keep raw captures private.

> YYYY-MM-DD · task ID · tested engine / AoC / AI revisions · branch or PR
>
> Change and reason. Command or test ID, configuration, measured result and
> scope. Failures, missing evidence or skipped checks. Blocker and next action.
