# Age of AI handoff

**Evidence review · 2026-12-18** · [Plan](README.md) · [Reproduction](CHECKS.md) · [Incidents](../investigations/README.md)

**Next integrated check — A1 classic AI.** Verify that the upgraded native
AoC module actually loads with the correct converted data. Run seed 106
on Continental and Planets Small against the recovered Stability control.
Then create a new save, verify the file exists, quit, reload and confirm
that simulation advances. Keep one game process per Mac. Preserve original
profiles, saves and the playable 1.0.6 installation.

The linked snapshots are on fork branches. Local candidates mentioned
below are still under development. No combined Age of AI build or two-Mac
release has passed validation.

| Task | Evidence | Next step |
|---|---|---|
| [A0 · #1](https://github.com/taylorjdawson/OpenEE64/issues/1) | [Source and tests](https://github.com/taylorjdawson/OpenEE64/tree/dbd81c9d4a9afb902ca04d455d0a88c069905a62) recovered. [Build report](A0.md) | Keep this classic baseline separate. Late-game takeoff and visual shoreline checks remain open. |
| [A1 · #5](https://github.com/taylorjdawson/OpenEE64/issues/5) | Local `codex/a1-classic-control` compiled. Five focused checks passed. | Verify native activation, compare openings, save and reload, then test LAN. |
| [A2 · #2](https://github.com/taylorjdawson/OpenEE64/issues/2) | [Pinned inventory and checker](https://github.com/taylorjdawson/OpenEE64/blob/70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9/docs/age-of-ai/INVENTORY.md) published. Generator repair is local. | Resolve [the two missing chains in #6](https://github.com/taylorjdawson/OpenEE64/issues/6), adapters and simulation fallbacks. Keep the strict build check enabled. |
| A3 · AoC behavior | Waiting on A1 and A2 | Verify module order, economy, transport, attacks and recovery after reload. |
| [A4 · #3](https://github.com/taylorjdawson/OpenEE64/issues/3) | [Two-Mac protocol](https://github.com/taylorjdawson/OpenEE64/blob/6f5103f1f16a71d5d50e34fd45cd3ec7e93c9490/docs/age-of-ai/MULTIPLAYER.md) and [text log checker](https://github.com/taylorjdawson/OpenEE64/blob/6f5103f1f16a71d5d50e34fd45cd3ec7e93c9490/docs/age-of-ai/SYNC_PREFLIGHT.md) published. | Use the [capture helper](https://github.com/taylorjdawson/OpenEE64/blob/528face452e86f3455ef17944ee6e9de78bef79c/docs/age-of-ai/SYNC_CAPTURE.md) with independently verified settings, commands and fixed tick bounds. |
| [Diagnostics · #4](https://github.com/taylorjdawson/OpenEE64/issues/4) | [Trace design and limits](https://github.com/taylorjdawson/OpenEE64/blob/6f5103f1f16a71d5d50e34fd45cd3ec7e93c9490/docs/age-of-ai/DIAGNOSTICS.md) published. [Recorder v2 and offline results](LOCAL_TRACE.md) on local `codex/aoc-local-diagnostics`. [Long-run summaries](TRACE_RETENTION.md) on `codex/aoc-trace-retention`. | Confirm active AoC coverage and measure frame and tick latency with recording off and on. Keep uploads disabled. |
| A5 · release | Waiting on A4 | Run the full matrix on one pinned candidate. |

## Coordination

Issues #1–#3 are complete for their original scopes. Keep [#4](https://github.com/taylorjdawson/OpenEE64/issues/4)
for the recorder and timing checks, [#5](https://github.com/taylorjdawson/OpenEE64/issues/5)
for the classic candidate and controlled game tests, and [#6](https://github.com/taylorjdawson/OpenEE64/issues/6)
for engine bindings. Work on the text capture interval and engine bindings
can proceed offline. Coordinate the one game slot per Mac through #5.

## Findings that affect the next run

- **A0 and A1.** The A0 rebuild matched the packaged opening across six
  fields for 408 common ticks on each map. The logs ended at different
  ticks. This comparison predates strict metadata and interval checks.
  The A1 build selected 410 overrides. Its data conversion step was skipped.
  The focused tests cover paratroopers, terrain, join versions, minimap
  bounds and save layout registration. The paratrooper and terrain fixtures
  also passed against the generated module sources. A registration check
  cannot demonstrate a successful save.
- **A2.** The published inventory measures unmodified `00166b3` against
  engine `9a60716`. In a subsequent local probe all 55 translation units
  emitted intermediate code. Matching `$next` references increased from
  97 to 106 of 108 and the two observed cross-unit ABI conflicts cleared.
  `EEGameOptions::GetMapDimensions` and `EECivilizationManager::ApplyUpgrade`
  still lack the required engine marks. Seven adapters remain unbound and
  calls to fallback implementations remain. The build stopped before linking.
- **A4 and diagnostics.** All 17 preflight and 15 capture tests passed on
  synthetic inputs. Missing history makes a run inconclusive even when all retained
  samples match. The v1 recorder's 65,536 summary slots cannot span the
  [earlier 69,210-tick window](../investigations/simulation-divergence.md).
  The local v2 offline fixtures passed normally and under ASan/UBSan and
  TSan. The decoder rejects partial coverage even with a difference.
  [Build and test evidence](LOCAL_TRACE.md#offline-reproduction) covers
  recorder `b8fd791` on engine `9a60716` and a separate A1 overlay at
  `afaf119`. The follow-up tests reject shared missing batches and
  individually valid traces with unequal plans. The summary fixture
  retained 288,000 steps in 36,352 bytes per peer without loss and
  localized an early difference to the first 1,024-step block.
  Active hook coverage, game timings and paired tests remain open. The first
  divergent tick remains unknown.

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
