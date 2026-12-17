# Art of Conquest multiplayer investigations

This index preserves the engineering facts gathered during two Apple Silicon Mac sessions in December 2026. It supplements [the build and play handoff](https://github.com/taylorjdawson/OpenEE64/blob/patches/aoc-macos-1.0.5.2/docs/AOC_MAC_MULTIPLAYER_HANDOFF.md). A new investigator can start from the published `patches/aoc-macos-1.0.5.2` branch at `35126c4f07de9cffb4c59bdb1b3e09ba9fb8e083`. That revision contains the new-save layout and minimap fixes. Later documentation commits do not change those gameplay patches.

The reports below distinguish an observed failure, an isolated reproduction, and a hypothesis. The host's original incident records and the client's local analysis were reviewed to prepare these summaries. The paired game was played with Art of Conquest enabled and NeoEE disabled. The host and client each built the same gameplay patches. Their local code signatures may differ. A previously completed two-to-three-hour match is evidence that this setup can run for hours. It does not establish that later saves or builds are stable.

| Investigation | Confirmed result | Next evidence needed |
|---|---|---|
| [Carrier boarding](carrier-boarding.md) | Host faulted in `EEWorld::ResortUnit` while an aircraft was taken off map | First broken list transition and a failing engine fixture |
| [Simulation divergence](simulation-divergence.md) | Peers reached the same tick with different RNG states | First divergent tick, input and RNG call sites |
| [Unit-list cycles](unit-list-cycles.md) | Client had separate owner-list and tile-list cycles | Writer that first breaks either list |
| [Network lifecycle](network-lifecycle.md) | Host isolated socket leaks, rehost failure and a reply iterator fault | Integration tests with two peers and repeated startup |
| [Saves and loading](saves-and-loading.md) | New AoC layout works in focused tests, older mixed files and a loading heap fault remain | Version-aware recovery and first invalid heap write |
| [Other incidents](other-incidents.md) | AI, shutdown, viewport and stalled-input failures have distinct signatures | Focused reproduction for each |

## Source and privacy boundary

The source of the host observations was its local game, macOS incident reports and its Codex investigation. The source of the client observations was its own game, read-only process inspection, out-of-sync dumps and copied checkpoints. Some incidents are known only from one peer. The raw reports, full unit tables, player identities, network addresses, retail data, saves, logs and process memory remain on the respective Macs. This repository contains their derived findings and test plans. A fresh clone is sufficient to continue source analysis and build the published branches. A byte-for-byte copy of the pre-carrier-crash host checkpoint is already preserved privately on the client Mac. Replaying that incident still requires access to that private file, which a public clone cannot provide.

The host's network test build is not in this fork. The client stability experiment is published as `experimental/aoc-stability-1` at `7259995178174168f0193fec8aabc4b6707ef50f`. The bounded trace experiment is published as `experimental/aoc-runtime-trace` at `a37a8241a12a8dcdfb37d3285f7e3020643aaee8`. Both are research branches. Their focused tests do not establish multiplayer compatibility.

## Shared validation procedure

Keep the previous playable installation and checkpoint. Use the same source commit, native AoC module, converted game data, mod order and gameplay settings on both Macs. Start one process per Mac. Rehost a copy of a host checkpoint in a LAN lobby with the original player slots. Verify orders, combat, a new save and a joint reload. Repeat transport boarding and launching, missile impacts, delayed peer responses and immediate rehosting. Compare the first differing physics tick and complete a long match before calling a release stable. A lobby connection and one successful load are narrower results.

For each candidate, first reproduce the original failure with a focused test, then show that the test passes after the minimal correction. Run the macOS game and native AoC builds plus relevant network, sanitizer and save tests. Review CI for Windows and Linux effects. Keep private evidence out of public issues and pull requests.
