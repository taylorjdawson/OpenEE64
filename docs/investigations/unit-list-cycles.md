# Owner and tile unit-list cycles

Two client freezes reached different lists. Both stopped simulation progress while the UI remained responsive enough to appear stalled. The existence of a cycle is confirmed by read-only inspection. The operation that originally wrote the broken link remains unknown.

## Player owner list

In a restored match, the area-effect path reached `EEAEManager::Tick` and `EEForEachUnitOf` for player 4. The player's recorded count was 411 units. Forward traversal found 338 distinct nodes before a 131-node repeat. Backward traversal found 280, and the union of both directions contained 410 nodes. The repeated forward node's previous pointer did not point back to its forward predecessor. This is a structural contradiction, independent of the area effect's gameplay result.

An offline fixture using the actual list methods and a mock pool injected an early final release and reproduced the observed topology. The experimental guard preserved 411 nodes in that fixture. This demonstrates one way to create such a cycle, **not** that early release caused the live incident. The guard can stop or skip updates after detecting corruption, which could change multiplayer simulation.

Inspect [unit insertion and unlink](../../src/RTS%20Engine/Units/RTSUnit.cpp), [complex-unit lifetime](../../src/Empire%20Earth/Units/EEComplexUnit.cpp), player ownership transfer and loaded-pointer repair. Add checks at each writer for reciprocal next/previous pointers, head/tail, unique membership and count. Trace unit generation across pool checkout, invalidation and final release. Find the first failing transition before changing the simulation path.

## Naval AI tile list

At client tick 831565, naval AI ran `EECPASGSea::Update → Flee → EEGetPursuerOf`. A tile-list previous walk found 416 unique nodes and then returned to node 22, forming a 394-node cycle. The forward walk reached its head. A broken junction was observed near the start of the previous walk. This is a tile membership problem, separate from the player owner list above.

The isolated pursuer detector stopped nine malformed searches and matched 1004 healthy searches, including equal-distance and long-list cases. This validates detection in the fixture. It does not establish the writer or deterministic behavior when the real game skips pursuit. See [`EEGetPursuerOf`](../../src/Empire%20Earth/User%20Interface%20Thread/EEFOFindNewTargetNearOldTarget.cpp) and [tile `Link` and `Unlink`](../../src/RTS%20Engine/Units/RTSUnit.cpp).

The [experimental stability branch](https://github.com/taylorjdawson/OpenEE64/tree/experimental/aoc-stability-1) contains the local guards, fixture and limited checksum logging. It is based on the save fix alone and lacks the later minimap fix. Its offline tests passed. It has not been accepted as a matched multiplayer build. Fix the first broken writer and test both list directions, normal traversal order, pool reuse, save/reload and peer checksums before promoting any change.
