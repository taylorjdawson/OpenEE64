# Aircraft carrier boarding crash

## Observed host failure

The host ran the matching AoC 1.0.5.2 build for about 95 minutes before a crash on 17 December 2026 at 10:24:32 UTC. The native macOS report records `EXC_BAD_ACCESS (SIGSEGV)`, an invalid read at address `0x38`, and `EEWorld::ResortUnit(RTSUnit*) +268` at `EEWorld.cpp:1874`. The call path includes AoC `EEComplexUnit::TakeOffMap() +136` at `EEComplexUnit.cpp:1061`. The host observed an aircraft boarding a carrier. `TakeOffMap` moves the unit to the `(-10000, -10000)` sentinel before the world reorders it.

At the fault, line 1874 evaluated the X coordinates of two neighboring list entries. One of those reads was through a null pointer. The crash report establishes the immediate null read. It does **not** establish which earlier mutation made the neighbor null, or whether the list was already damaged. The client's new out-of-sync dump was written in the same second. That is temporal correlation, not proof that the divergence caused the host crash.

The client dump recorded physics tick and completed tick 2144052, seed 310040817, 4561 processed inputs, one queued message and no steps remaining. It contained 2225 distinct unit IDs across owners 0–4. Fourteen units were at the off-map sentinel, including several aircraft-like entries. These are leads for comparison with the host, not confirmed crash participants. The host's OOS dump also recorded tick 2144052 and seed 310040817. That agreement does not establish that all simulation state matched.

The client retained two structurally valid 0.250 checkpoints at ticks 2084562 and 2009536. The newer file had been rewritten after the crash, so its identity was initially uncertain. A later read-only host inventory confirmed that its size and SHA-256 exactly match the host's pre-crash autosave. A private copy of the matching host checkpoint is therefore already on the client Mac. The older checkpoint remains a fallback.

## Source path and invariant

See [`EEWorld::ResortUnit`](../../src/Empire%20Earth/Empire%20Earth/EEWorld.cpp), [`RTSUnit::Link` and `Unlink`](../../src/RTS%20Engine/Units/RTSUnit.cpp), [the dummy list head](../../include/ee/RTSDummyHeader.h), and AoC [`EEComplexUnit::TakeOffMap`](../../src/Art%20of%20Conquest/Empire%20Earth/Units/EEComplexUnit.cpp). `ResortUnit` captures previous and next tile-list nodes, unlinks the complex unit, then walks for its sorted X position. A guard added only after `Unlink` could leave the unit absent from the list. A correction must preserve reciprocal links, exactly one membership, X ordering and stable behavior for equal X values.

## Reproduction and decision

1. Confirm the faulting operand against the host report and arm64 instruction, then record the neighboring nodes and list head before unlink. Preserve the original report privately.
2. Exercise the actual `ResortUnit`, `Link` and `Unlink` methods in an offline fixture for empty, singleton, head, middle, tail, equal X, detached and repeated boarding cases. Include a dummy sentinel and an off-map X coordinate.
3. Trace the first invalid reciprocal link with bounded diagnostics. Inspect aircraft landing, carrier destruction, repeated launch and other transports. Compare unit lifetime tags before attributing the fault to ordering.
4. Make the smallest correction to the first invalid state transition. Show a failing test before the change and a passing test after it. Verify ordering, membership, RNG and save/reload behavior.
5. Run a paired replay from one trusted host checkpoint with both peers on an identical build. Pass tick 2144052 while exercising carriers and missiles, then save and reload together.

Two earlier host crashes followed missile damage into `RTSMiniMap::Ping` with the same 14-frame stack and projected cell `(-3968, 31)`; the target had 136 and 448 hit points remaining in the respective reports. Applying the game's map transform to the off-map sentinel on a 160 by 160 map reproduced that cell. The minimap guard prevents its out-of-bounds battle-alert access. The carrier crash is a different immediate fault. A common lifecycle cause remains a hypothesis.
