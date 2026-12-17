# Network and lobby lifecycle

## Host observations

The host and client joined an AoC lobby over an overlay network, then encountered separate discovery and server-start problems. In one stalled Start Game attempt, the host had a connected lobby, dozens of unbound UDP sockets and no expected game-server TCP listener. The game's error log was empty. Restarting the game often restored startup. The source has a path that returns from failed server initialization without showing an error. Socket exhaustion is a plausible contributor to that incident, but the first failed operation was not captured.

The host separately reproduced three socket lifecycle defects with real macOS loopback sockets.

| Operation | Original behavior | Isolated candidate result |
|---|---|---|
| 40 failed LAN discovery attempts | 40 extra descriptors remained | Zero remained |
| 40 forced server startup failures | UDP socket could remain allocated | UDP released on each failure |
| Immediate rehost after closing a room | Bind error 10048 | 20 consecutive rehost cycles passed |

These tests support fixes for failure cleanup and address reuse. The host's experimental Network Test build included those changes and runtime diagnostics, plus the reply-check candidate below. It was **not** the build used for the matched 1.0.5.2 game and its source has not been published in this fork. A successful isolated loopback test does not establish two-peer game startup or cross-platform behavior.

The host also crashed after about 78 minutes while checking which peer had not answered. The fault involved an invalid iterator in `NEMessageManager::WhoHasNotRespondedNext`. An isolated candidate passed all 256 response combinations for eight states. See [the message manager](../../src/Low-Level%20Engine/Network%20Engine/NEMessageManager.cpp) and [server call sites](../../src/Low-Level%20Engine/Network%20Engine/NESynchronousServer.cpp). Delayed replies, departures, late responses and live host/client play remain to be tested.

## Discovery and adapter selection

The first successful lobby join used targeted room announcements over the overlay interface. A local test showed a socket bound to one specific IP missed broadcasts while a wildcard-bound socket received them. Host and client used different bind behavior. Unassisted broadcast discovery was not demonstrated. The LAN list also occasionally missed or duplicated a room and displayed a stale local address. These results do not yet distinguish a portable discovery defect from adapter selection and stale UI state.

Reproduce on both physical LAN and overlay interfaces. Capture the interface chosen for discovery, announcement receipt, room identity, expiry and actual join endpoint. Test join, leave, retry and rehost after both successful and failed starts. Deduplicate by stable session identity if a duplicate is reproduced. Keep machine-specific routing guidance outside a proposed engine fix.

The occasional inert Start Game button needs its own ready-state and file-transfer trace. Lobby connection alone does not prove that the simulation server has started. An earlier client report reached `NESynchronousClient::Main`, but its cause has not been paired with the host lifecycle tests. Keep the reply iterator, discovery cleanup, failed-start cleanup and rehost behavior as independently reviewable changes.
