# Age of AI handoff

**Evidence review · 2026-12-19** · [Plan](README.md) · [Reproduction](CHECKS.md) · [Incidents](../investigations/README.md)

**Two-repository development.** Start with the [checkout guide](PAIRING.md)
and [source manifest](pair.json). Track native work in [#7](https://github.com/taylorjdawson/OpenEE64/issues/7).
Use the [AI fork](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI)
for adapters and mod code. This engine fork owns the tested pair.

**Classic AI 1.0.7 with optional local diagnostics.** Read the
[build and test record](BUILD_107.md) before starting a run. Use one game
per Mac and the same private package on both peers. Keep Stability 1.0.6
and personal profiles intact. Paired LAN, long sessions and save/reload
remain unverified for the separate AI candidate.

| Task | Evidence | Next step |
|---|---|---|
| [A0 · #1](https://github.com/taylorjdawson/OpenEE64/issues/1) | [Source and tests](https://github.com/taylorjdawson/OpenEE64/tree/dbd81c9d4a9afb902ca04d455d0a88c069905a62) recovered. [Build report](A0.md) | Keep this classic baseline separate. Late-game takeoff and visual shoreline checks remain open. |
| [A1 · #5](https://github.com/taylorjdawson/OpenEE64/issues/5) | [Combined source](https://github.com/taylorjdawson/OpenEE64/tree/d7593628fe92b0d88f5abd11466957158845258e) and [test record](BUILD_107.md) | Verify a new two-Mac match and a coordinated save and reload. |
| [A2 · #7](https://github.com/taylorjdawson/OpenEE64/issues/7) | [Repeated local opening](PAIRING.md#results-and-next-work) | [Repeat on Planets Small](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2/docs/handoffs/a2-module-layout.md). |
| A3 · AoC behavior | AoC-first activation and early economy verified locally | Exercise transport, attacks, epochs and recovery after reload. |
| [A4 · #3](https://github.com/taylorjdawson/OpenEE64/issues/3) | [Two-Mac protocol](https://github.com/taylorjdawson/OpenEE64/blob/6f5103f1f16a71d5d50e34fd45cd3ec7e93c9490/docs/age-of-ai/MULTIPLAYER.md) and [fixed trial](https://github.com/taylorjdawson/OpenEE64/blob/6bfde00df17f8ea7fa4ad3d1081b18a125909f4f/docs/age-of-ai/SYNC_OBSERVERS.md) | Independently pin content, settings, override order and builds before the PT 0–15 trial. Observer code is separate from 1.0.7. |
| [Diagnostics · #4](https://github.com/taylorjdawson/OpenEE64/issues/4) | [Local launcher and instructions](https://github.com/taylorjdawson/OpenEE64/blob/d7593628fe92b0d88f5abd11466957158845258e/tools/macos107/Readme.txt) | Check paired coverage, long games and frame, tick and input latency with recording on and off. Keep uploads disabled. |
| [Local multiplayer · #8](https://github.com/taylorjdawson/OpenEE64/issues/8) | [Two-peer test harness](#single-mac-multiplayer) | Tick checks passed. Investigate client shutdown crashes and check both exit codes. |
| A5 · release | Waiting on A4 | Run the full matrix on one pinned candidate. |

## Single-Mac multiplayer

Use the [run guide](https://github.com/taylorjdawson/OpenEE64/blob/50993e5c8c83cc27f6c84570ab51fbbcdaf37c93/docs/LOCAL_MP.md)
and [tested engine](https://github.com/taylorjdawson/OpenEE64/tree/4bb0879438d601f459425dba524914305ee55646)
on `codex/mp-local` with the same [AI source](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/tree/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2).
This is a test branch. Keep pair.json and the installed single-player app
unchanged. Reserve one idle Mac via #5 for one coordinator and its two
loopback peers. Do not overlap with any other game. Post aggregate results
to #8 and keep the full session directory private.

The 13 staging, 10 comparison and six coordinator tests passed, along
with a two-process TCP and UDP test. The busy-machine guard detected a
running game. Simulated peers exercised the failure cases, including a
first mismatch at tick 47 and cleanup after a join timeout.

On arm64 the 39,400 host exports are unchanged. The native module checks
verified all 410 AoC and 286 Age of AI chains, with no AI ABI conflicts.
All 13 AI binding tests passed. The host checks initially flagged the
two test-only insertions in UI and lobby code. They passed after pinning
each inserted block and retaining the rest of each source comparison.
The terrain and paratrooper checks also passed. Signed peer staging
passed for both profiles after excluding two converter logs before signing.
The optional build-time retail table checks had no source tables.

**Live results · 2026-12-19.** Engine `4bb0879` and AI `fc6ca175` ran
on one Apple Silicon Mac. Each direct-IP match used seed 106, two idle
human slots, two computers, a 45-second phase timeout and fresh profiles.
Use separate 32-port blocks for back-to-back trials. The first AI preflight
refused a busy port in the classic block before either game started.
A fresh output with `--port 43100` succeeded.

| Match | Port base | Matching host and client ticks | Evidence |
|---|---|---|---|
| Classic AoC | 43000 | 400/400 | Both peers activated 410 AoC overrides. |
| AoC with Age of AI | 43100 | 400/400 | Both activated 410 AoC and 286 AI overrides. The client used all 11 host files (188,764 bytes). Both peers recorded AI takeover and economy updates for slots 3 and 4. |
| Age of AI repeat | 43200 | 1,600/1,600 | About two game minutes. Each peer recorded 11 economy updates for each computer. |

**Correction · 2026-12-21.** The table measures synchronization only.
The classic client and the 1,600-tick AI client both crashed during
shutdown after completing their captures. Both reports match the test
executable and the corresponding client runs. Both main threads were
shutting down while the socket polling thread faulted in `PlatEventSet`
called from `PollThread`. A late notification during teardown is plausible.
The exact cause and whether it also affects ordinary exits are unknown.
No matching report was found for the short AI trial. Its clean exit
cannot be confirmed from the saved summary.

In `4bb0879`, `Peer.stop()` waits for each child but ignores the exit
status, so a final tick comparison can return PASS after a crash.
Record both peer exit outcomes separately, reject crashes and forced
kills, and repeat the three trials above. Compare normal in-game quit
with harness termination. Keep reports and logs private.

All six sampled fields also matched across the two AI runs for the first
400 ticks on each side. To repeat this check, compare columns 1–6 of the
two host sync logs for ticks 0–399, then do the same for the clients.
Compare the full host and client logs within each match separately.
The independent comparison after shutdown checked all six sampled fields
from tick zero. Server lead differed as expected and is timing evidence.
The direct-IP test leaves the multiplayer menu guard unchanged. It does
not cover two-Mac LAN, human orders, long games or save and reload.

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
- **A2.** [Engine 8d58aaa4](https://github.com/taylorjdawson/OpenEE64/tree/8d58aaa406f3ac4c73510f480beaa0f22520204d) and
  [AI fc6ca175](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/tree/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2)
  linked on arm64. All 286 AI overrides matched, with no ABI conflicts
  or direct calls to generated placeholders or failed installers. The engine
  retains the original 410 expansion chains. A signed local bundle passed
  the host import and override checks. Thirteen binding tests, 56 offline
  fixtures and four project checks passed. Two fresh trials showed takeover
  and settlement placement by both computers. All six simulation fields
  matched over 993 shared ticks. See [the results](PAIRING.md#live-opening-on-one-mac).
  Use one game per Mac. Reserve the game slot on #5 and use fresh copies.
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
