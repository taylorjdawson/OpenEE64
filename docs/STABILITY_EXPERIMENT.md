# Stability experiment 1

Research branch only. Based on v1.0.5 with the AoC save registration fix.
This reproduces the earlier experiment and omits the later minimap guard.
Use the patches/aoc-macos-1.0.5.2 branch for the multiplayer baseline.

The guards stop a cyclic pursuer search, stop an area effect at a broken
owner link and defer suspicious pool releases. They do not repair the
original mutation. Skipping work may change the simulation or retain units.
Do not mix these changes into a multiplayer session without verifying order,
unit lifetime, resource use and determinism on both peers. The experimental
build writes local Stability.log and Stability-sync.log files. Keep them private.

Run these offline fixtures with BASE pointing at a separate checkout of
v1.0.5 and the current directory at this branch's repository root.

```sh
python3 -IB tests/verify-owner.py "$BASE" "$PWD"
python3 -IB tests/verify-pursuer.py "$BASE" "$PWD"
```

The fixtures simulate list damage. They do not establish what caused the
observed corruption. The original cyclic search is expected to time out.
