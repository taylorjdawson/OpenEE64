# Age of AI handoff

**Local multiplayer · [#8](https://github.com/taylorjdawson/OpenEE64/issues/8).**
Classic and Age of AI each passed 400/400 sampled ticks in real local
matches on engine `4bb0879`, AI `fc6ca175`, seed 106 and two computers.
The classic client and the longer AI repeat client crashed during
shutdown. The harness did not check their exit statuses.
The AI client used all 11 AI files from the host. See the [run guide](../LOCAL_MP.md)
and [full results](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/STATUS.md#single-mac-multiplayer).
Reserve one idle Mac for the entire pair. Keep the single-player source
pins separate. Two-Mac LAN and coordinated reload remain open.

**A2 branch checkpoint · 2026-12-19.** See the [fork handoff](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/STATUS.md)
for current project priorities and the exact paired AI revision. Other rows
below describe the historical baseline.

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
| [A2 · #7](https://github.com/taylorjdawson/OpenEE64/issues/7) | 568 arm64 marks checked offline | — | Run the paired module controls and resolve remaining bindings before any game trial. |
| A3 | Waiting on A1–A2 | — | Prove actual AoC behavior, module ordering and continued play after reload. |
| [A4 · #3](https://github.com/taylorjdawson/OpenEE64/issues/3) | Ready for test design | — | Define compatibility fields and state comparison now. Verify join, replay and persistence on A3. |
| A5 | Waiting on A4 | — | Run the release matrix on one candidate and link the results before a release decision. |

A2 inventory and A4 test design can proceed independently of A0. Coordinate
shared engine changes with A1. Keep the existing
[simulation divergence](../investigations/simulation-divergence.md) investigation
separate and compare its findings against A1 and A4.

## Evidence at handoff

- **A2 · Engine events.** From `7ee717cf`, the clean `e534608a` build
  compiled 1,432 host units and 172 native AoC units. Nine presentation
  and 25 simulation entries preserve the previous 534 marks and add 79
  exports for 39,153 total. All 410 AoC chains match. The optional AoC
  archive preference at `f2f2c87` applies only to data preparation from
  two installs. The default order is unchanged. No retail data was used.
  With the [paired setup](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md),
  run these checks from the engine root.

  ```sh
  "$PY" -IB tools/override_entry.py check
  "$PY" -IB tools/xbuild.py game --game ee --target macos-arm64 -j 11
  for t in startup map_persistence
  do
      "$PY" -IB tests/mods/$t.py --check-target || exit 1
  done
  for t in mixer editor_placement ai_entries aoc_data_order
  do
      "$PY" -IB tests/mods/$t.py || exit 1
  done
  "$PY" -IB tests/mods/render_walk.py 7ee717cf
  ```

  Stock comparisons, compiled callers, save layout, join version, minimap,
  paratrooper and terrain regressions passed. A first probe before AoC
  linking lacked its binary. The completed build passed the full target
  checks. Use the paired handoff for AI results. No match ran.

- **A2 · Engine bindings.** On top of `e8ed25ed`, build `b06c037c`
  passed `python3 -IB tools/override_entry.py check` and
  `python3 -IB tools/xbuild.py game --game ee --target macos-arm64 -j 6 --incremental`.
  Run `python3 -IB tests/mods/ai_entries.py` with the resulting objects.
  All 522 previous marks and 39,044 exports survived. The twelve additions
  introduce six new globals and twelve pairs of entry slots and bases.
  All 410 AoC chains are unchanged. The map and diplomacy target checks,
  camera fixture, paratrooper regression and terrain comparison passed.
  The [pairing guide](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)
  tracks the AI results and remaining work. No match was started.

- **A2 · Graphs from e8ed25ed.** Three presentation entries wrap the
  long time series and post-game pruning and combination. The low-level
  methods retain their implementations. `python3 -IB tools/override_entry.py check`
  passed. Rebuild both modules and verify callers, values and the previous
  exports with the combined controls before adopting this branch. No live
  rendering test ran.


- **A2 · Map list.** Engine `affb0c04` adds a simulation mark to
  `EERandomMap::Initialize`. Source parity against `e8ed25ed` and
  `python3 -IB tools/override_entry.py check` passed. Against the coordinator's
  arm64 build at `b06c037c`, `python3 -IB tests/mods/map_list.py --check-target`
  verified the exports and startup caller. The [paired AI fixture](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/962d379cadf54f2ee6bd060d31cf5547a79018b3/tests/map_list.py)
  passed with `--check-target` after generation. It reproduced and then
  verified a fix for skipped message registration without a log stream.
  Scoped only. Run the combined strict check before live list, seed and LAN
  validation.

- **A2 diplomacy UI** on engine `e8ed25ed` and AI base `7242c578`.
  `"$PY" -IB tests/mods/diplomacy_button.py` passed the registered event
  factory check and rewrote a fixture with the stock virtual method.
  Only a current player opens the stock form. The actual main game
  events unit emitted the same presentation mark in arm64 LLVM IR.
  Rebuild and repeat with `--check-target` before pairing the AI override.
  No full build, module load or game trial in this worktree.


- A2 #7, camera and editor, based on engine `e8ed25ed` and AI
  `7242c578`. Run `python -IB tools/override_entry.py check` and
  `python -IB tests/mods/camera_range.py`. Both passed. The five
  affected arm64 units compile with seven presentation entries. The
  fixture checks camera defaults, existing mod declarations and editor
  creation and resize order. No full build, module load, game or LAN
  run here. Integration needs a fresh arm64 build and the AI adapters.


- **A2 · Attack subgroups.** The shared air and ground consumers could
  still read a unit after a slot released its last reference. The paired
  host now returns a borrowed unit only if it survives area and slot
  release. This simulation change also applies without a mod. Keep this
  candidate separate from classic and require matching peers.
  `python3 -IB tests/mods/subgroup.py` compares both loops to 06aca7e7
  for surviving units and runs last-owner cases under ASan and UBSan.
  Both passed. Rebuild as below. `tests/mods/ai_entries.py` requires the
  added host function and both compiled callers. All prior exports and
  410 AoC chains matched. Live queues and multiplayer remain unverified.


- **A2 · Pane clipping at 68c81b0.** Rebuilt the host and all native AoC
  units with the command below. Use `python3 -IB tests/mods/pane_clip.py`
  for nested scopes, mapped quads and text bounds. The entry checks now
  require the renderer to use the clip accessor, plus a host setter for
  the changed UIControl layout. All 39,041 previous exports, 522 marks
  and 410 AoC chains matched. Only two pane symbols were added. The
  original module and new engine have different control layouts. Always
  rebuild both together. No retail data, live UI or multiplayer test ran.


- **A2 · Engine source 3b705ba6.** Rebuilt the reference at 7ee247d5,
  then the combined host and native AoC using
  `python3 tools/xbuild.py game --game ee --target macos-arm64 -j 6 --incremental`.
  Run `python3 -IB tests/mods/ai_entries.py` to compare all 517 original
  marks and original host exports, verify the five new dispatch paths
  and check all 410 AoC chains. Also run each of `gather_credit.py`,
  `exit_credit.py` and `escape_sort.py` in tests/mods with `--check-target`.
  These checks passed after correcting the exit test's object filename.
  The paratrooper and terrain checks passed against the generated AoC
  sources. Retail data, module loading, gameplay and LAN remain untested.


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
