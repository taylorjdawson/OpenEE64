# Other observed incidents

These failures have distinct immediate signatures. None has a verified production fix.

## AI research with no building

The client reached `EEComplexUnit::QueueResearch` with a null building pointer from AoC `EECPUnitManager::StartProduction`, for a technology request after candidate filtering. Test no candidates, all candidates full, mixed candidates and non-land cargo filtering. If no valid building remains, production should defer without charging resources, changing counts, adding an order or advancing RNG. Verify the exact empty path before proposing a change. See [the AoC unit manager](../../src/Art%20of%20Conquest/Empire%20Earth/AI%20Thread/EECPUnitManager.cpp).

## Delayed commands and failed saves after a stall

In a long client session, the original host left and AI controlled its units. The client continued for about an hour before a freeze. A one-off debugger bypass allowed the process to respond, but orders and save requests did not complete as expected and the game appeared sped up. The client later crashed. That intervention did not recover a trustworthy game state. A sampling interval showed a large communications backlog falling slowly while commands waited. Reproduce this in a disposable session with a departing host, queued orders and a named save. Confirm the save reaches disk, passes structural checks and reloads before calling it durable. Never treat a responsive UI as proof that simulation or persistence recovered.

## Lobby viewport and shutdown

The LAN interface was clipped or shifted after window resizing and a fullscreen transition. Restarting the game restored a usable view. Exercise Retina logical and drawable dimensions, pointer mapping, lobby-to-game transitions and returns in a fresh test app. Separately, client exit reports reached `PlatNativeImage` and `WONSkin` destruction during cleanup. A later exit report reached `UList::Clear` through AI path-sector destruction. These are distinct immediate stacks. A scale-map destruction order is suspected for the image failure, but a shared cause has not been demonstrated. Reproduce repeated open/close and clean exit under sanitizers before changing object lifetime. See [WON skin code](../../src/Empire%20Earth/WONAPI/WONGUI/WONSkinComposition.cpp) and [window management](../../src/Empire%20Earth/WONAPI/WONGUI/PlatWindowManager.cpp).

Local trackpad remapping, display preferences and per-Mac app packaging are setup concerns. They are not evidence for a gameplay engine fix.
