# Art of Conquest saves and loading

## New saves

On macOS the native AoC override table carries the LLVM/Itanium key `_ZN8EEPlayer4SaveEmmR6FSFile`. The v1.0.5 layout check recognized only the Windows decorated key, so it could leave AoC writing the base game's layout. The focused fix recognizes both names and registers AoC layout version 0.250 when the complete save override group is present. The fixture fails against v1.0.5 and passes with the patch. The native build carried all 29 grouped save functions and 409 overrides. New files passed structure checks, and a two-player reload reached gameplay. See [the patched registration](https://github.com/taylorjdawson/OpenEE64/blob/62325e8/src/Art%20of%20Conquest/Mod/EEAoCSaveLayout.cpp) and [its regression](https://github.com/taylorjdawson/OpenEE64/blob/62325e8/tests/aoc_save_layout_test.cpp).

This registration fixes new saves made with the patched build. Older files written with a mixed 0.231 header and AoC content can crash in `EEPlayer::LoadUnit`. One older recovery copy also required a Space epoch numbering correction and removal of five duplicate epoch names. That was a file-specific investigation, not a general migration algorithm. Preserve originals and test any conversion only on copies. Do not change the header version alone and assume the payload matches. See [`EEPlayer::LoadUnit`](../../src/Empire%20Earth/Player/EEPlayer.cpp), [save layout handling](../../src/Empire%20Earth/Persistent/EESaveLoad.cpp) and [epoch serialization](../../src/Empire%20Earth/Tech%20Tree/EETechTree.cpp).

## Loading heap failure

In a client Save Test process that had already returned to the lobby, macOS detected a corrupt free block during an allocation in `EEAddBuildingRegion`, reached through `PlaceQueuedUnits` and AoC `CreatePlayers`. This was a repeated-load context. An allocator's detection site does not reveal the earlier invalid write. Two preserved versions of the checkpoint had the same physics tick 1349165 and seed 319046058 but different bytes, and both passed 0.250 structural checks. Structure alone cannot prove that all pointers and gameplay state will load safely.

The next test should compare a fresh process with a process that has loaded, left the lobby and loaded again from a copied checkpoint. Use an AddressSanitizer build that covers both the base executable and native AoC module. Verify that coverage, then capture the **first** invalid access. Exercise cleanup, queued placement, pointer repair and new load. A narrow fix belongs upstream only after the writer or lifetime error is identified.

## Replay protocol

For multiplayer, copy a trusted **host** checkpoint and load it through the LAN lobby with the original player slots, AI, map and speed. A command-line local load changes the multiplayer path and is not equivalent. Keep the source checkpoint. Have both peers issue orders, complete combat, save under a new name and reload together. Compare simulation tick and RNG state before claiming a recovered game.
