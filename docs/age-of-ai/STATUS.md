# Age of AI handoff

**Evidence review · 2026-12-19** · [Plan](README.md) · [Reproduction](CHECKS.md) · [Incidents](../investigations/README.md)

**Two-repository development.** Start with the [checkout guide](PAIRING.md)
and [source manifest](pair.json). Track native work in [#7](https://github.com/taylorjdawson/OpenEE64/issues/7).
Use the [AI fork](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI)
for adapters and mod code. This engine fork owns the tested pair.

**Classic AI 1.0.7 with optional local diagnostics.** Read the
[build and test record](BUILD_107.md) before starting a run. Use one game
per Mac and the same private package on both peers. Keep Stability 1.0.6
and personal profiles intact. Paired LAN, long sessions and Age of AI
remain unverified.

| Task | Evidence | Next step |
|---|---|---|
| [A0 · #1](https://github.com/taylorjdawson/OpenEE64/issues/1) | [Source and tests](https://github.com/taylorjdawson/OpenEE64/tree/dbd81c9d4a9afb902ca04d455d0a88c069905a62) recovered. [Build report](A0.md) | Keep this classic baseline separate. Late-game takeoff and visual shoreline checks remain open. |
| [A1 · #5](https://github.com/taylorjdawson/OpenEE64/issues/5) | [Combined source](https://github.com/taylorjdawson/OpenEE64/tree/d7593628fe92b0d88f5abd11466957158845258e) and [test record](BUILD_107.md) | Verify a new two-Mac match and a coordinated save and reload. |
| [A2 · #7](https://github.com/taylorjdawson/OpenEE64/issues/7) | [Editor controls, simulation, camera and render records](PAIRING.md#results-and-next-work) checked offline. Strict check blocks linking. | Pick a [work area](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/22c001beedc973a363ead9e5374a8703da6ed2fa/docs/handoffs/a2-integration.md#next-split). Report the remaining calls after each change. |
| A3 · AoC behavior | Waiting on A1 and A2 | Verify module order, economy, transport, attacks and recovery after reload. |
| [A4 · #3](https://github.com/taylorjdawson/OpenEE64/issues/3) | [Two-Mac protocol](https://github.com/taylorjdawson/OpenEE64/blob/6f5103f1f16a71d5d50e34fd45cd3ec7e93c9490/docs/age-of-ai/MULTIPLAYER.md) and [fixed trial](https://github.com/taylorjdawson/OpenEE64/blob/6bfde00df17f8ea7fa4ad3d1081b18a125909f4f/docs/age-of-ai/SYNC_OBSERVERS.md) | Independently pin content, settings, override order and builds before the PT 0–15 trial. Observer code is separate from 1.0.7. |
| [Diagnostics · #4](https://github.com/taylorjdawson/OpenEE64/issues/4) | [Local launcher and instructions](https://github.com/taylorjdawson/OpenEE64/blob/d7593628fe92b0d88f5abd11466957158845258e/tools/macos107/Readme.txt) | Check paired coverage, long games and frame, tick and input latency with recording on and off. Keep uploads disabled. |
| A5 · release | Waiting on A4 | Run the full matrix on one pinned candidate. |

## Coordination

Issues #1–#3 are complete for their original scopes. Keep [#4](https://github.com/taylorjdawson/OpenEE64/issues/4)
for the recorder and timing checks, [#5](https://github.com/taylorjdawson/OpenEE64/issues/5)
for paired testing. [#6](https://github.com/taylorjdawson/OpenEE64/issues/6)
closed after both missing engine chains became available. Claim the game
slot through #5 before launching a test.

## Findings that affect the next run

- **A0 and A1.** The Stability rebuild matched the previous package over
  408 common ticks on both maps. Opening comparisons only cover shared
  ticks. See [1.0.7](BUILD_107.md) for the separate candidate.
- **A2.** [Engine 976a9e18](https://github.com/taylorjdawson/OpenEE64/tree/976a9e1846b19c93db379f65322ae08efc646930) and
  [AI 22c001be](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/tree/22c001beedc973a363ead9e5374a8703da6ed2fa)
  matched 240 overrides with zero ABI conflicts. The host has 624
  marks and the same 410 AoC chains. Thirteen binding tests, 44 offline
  fixtures and four project checks passed. The strict check still reports
  180 called placeholders and 47 failed installers, down by 98 and 67
  respectively. Engine callers account for 2 and 27. Test-only callers
  account for 169 placeholders. The editor/UI and camera/audio groups
  have zero direct targets. Live behavior, including wall appearance,
  RGB editing, audio and camera handling, remains unverified. Use
  matching builds for any simulation trials.
  See [the original inventory](https://github.com/taylorjdawson/OpenEE64/blob/70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9/docs/age-of-ai/INVENTORY.md)
  and [engine comparison](https://github.com/taylorjdawson/OpenEE64/blob/f2d4f692618623cd7fe6969ea10104463d30d8cb/docs/age-of-ai/CHAINS.md)
  for the historical controls. No A2 changes ship with 1.0.7.
- **A4 and diagnostics.** The separate observer branch passed 50 offline
  tests. PT 0–15 is a proposed short trial limited to supported messages.
  Summary recording uses 1,024-step blocks. A crash may lose the unfinished
  block. Observations without planned coverage cannot establish sync or
  identify the first divergent tick in the [previous incident](../investigations/simulation-divergence.md).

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
