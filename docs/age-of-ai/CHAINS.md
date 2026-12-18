# A2 · simulation override chains on macOS arm64

[Issue 6](https://github.com/taylorjdawson/OpenEE64/issues/6) · local branch
`codex/a2-engine-chains` · [fixture](../../tests/mods/engine_chains.py) ·
[measurement](chain_inventory.py)

**Both chains resolve. The strict AI build still fails before linking.**
The candidate engine and native AoC are `5af95cbf2ecabd0f8b1e27129fe2ebed452f0347`,
based on A1 `afaf119c61cb0b240e967b2974bc5606ae05e15e`. Both runs use
the local Age of AI generator `ca262ebb8298e121622ead26906a79ef2c777b84`
and the inventory reader `70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9`.

## Ownership and order

Both entries belong to the classic host. Each changes simulation state.
Only the override header and a simulation mark were added to each source
unit. The two original function bodies and the native AoC module sources
are unchanged from A1.

- [ApplyUpgrade](../../src/Empire%20Earth/Civilization%20Builder/EECivilizationManager.cpp#L452)
  resolves a level and visits the category's unit set. The visitor calls
  `EEModApplyCivilizationLevel` before falling back to `ApplyUpgradeLevel`.
  Standalone AoC specializes the latter. Native AoC registers category
  27 and [its power callback](../../src/Art%20of%20Conquest/Mod/EEAoCCivilization.cpp#L110)
  for levels 38–60. That callback cannot intercept the outer operation
  before enumeration. The AI apply hook may consume a disabled power and
  delegates ordinary cases through `$next`. This leaves AoC's separate
  `HasPower` query unserved. The AI installer still checks `build_is("aoc")`
  while the AI startup selects the base game.
- [GetMapDimensions](../../src/Empire%20Earth/Empire%20Earth/EEGameOptions.cpp#L330)
  supplies both tile counts to creation, random generation and the editor.
  The host supports six standard sizes and a mod size lookup. Registering
  custom sizes alone cannot serve the existing AI wrapper, which calls
  through for all other sizes. AoC's [Create](../../src/Art%20of%20Conquest/Empire%20Earth/Empire%20Earth/EEGameState.cpp#L330)
  calls the host entry. A resolved chain does not repair the failed
  `patch_map_scales` installer.

Use **AoC first, Age of AI second** for a future combined test. Neither
manifest forces this order. [The loader](../../src/Empire%20Earth/Mods/EEModNative.cpp#L375)
lays overrides in resolved load order after each successful module start.
The last provider receives host calls first. Both modules define
`EEGameState::Create`. AI's `api/world.cpp` delegates through
`CreateUnderneath` to AoC's implementation in this order. AoC's own
definition does not delegate to a lower Create, so reversing the order
can bypass the AI start hook. For the two new entries themselves there
is no AoC override. Their AI `$next` points at the host base with just
these two participants. This is source and binary evidence. The combined
modules have not run together.

## Offline checks

The fixture extracts the two complete function bodies from the A1 Git
object and from the candidate, supplies controlled inputs and compiles
with the real mark rewriter, slot table and native loader code under
ASan and UBSan. Before adding the marks, the original behavior passed
and the candidate assertion failed on an empty mark set. The marked
fixture checks the six standard sizes, an unknown size, a rectangular
registered size, lookup failure, one successful visit and a player value
above 32 bits. Two synthetic providers exercise both orders, removal
from underneath and from the top, and final restoration of the originals.
It rejects a missing target and cosmetic overrides. Game objects, lookup,
unit enumeration, logging and mod discovery are test doubles.

## Rebuilt target

The [original diagnostic run](https://github.com/taylorjdawson/OpenEE64/blob/70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9/docs/age-of-ai/INVENTORY.md)
used `9a60716` with AI `00166b3`. A1 matched the original mark and
sorted export digests. The two newer measurements use real generation,
without the diagnostic substitutions or retries. The clean A1 build
compiled all 1,432 host units. The candidate recompiled exactly two,
relinked the host and rebuilt AoC with 8 new and 520 reused compile
steps. AoC linked 172 units on both runs. Its ordered list of 410
overrides stayed identical. Thirty names overlap the AI definitions,
including Create. The linked AoC imports GetMapDimensions and defines
neither new entry.

| Arm64 evidence | Original diagnostic | A1 + generator | Candidate + generator |
|---|---:|---:|---:|
| Host marks / exports | 514 / 39,019 | 514 / 39,019 | 516 / 39,023 |
| First-pass IR units | 50/55 | 55/55 | 55/55 |
| Matched generated + hand overrides | 21 + 85 | 21 + 85 | 21 + 87 |
| Matching $next references | 97/108 | 106/108 | 108/108 |
| Cross-unit ABI conflicts | 2/1,810 | 0/1,815 | 0/1,815 |
| Uncovered target names | 8 | 8 | 6 |
| Directly called zero bodies / sites | 598 / 1,209 | 582 / 1,177 | 582 / 1,177 |
| Directly called failed installers / sites | 187 / 191 | 187 / 191 | 187 / 191 |

The only new exports are each function's `$base` and `$slot`. The AI
module would supply both `$next` variables. The loader populates them
after module startup. The host's generated table, program exports and
AI IR agree on both simulation entries, including the receiver.

| Itanium name before Darwin's leading underscore | Lowered ABI | AI unit |
|---|---|---|
| `_ZN21EECivilizationManager12ApplyUpgradeEtl` | `i1 (ptr, i16, i64)` | `api/hooks.cpp` |
| `_ZN13EEGameOptions16GetMapDimensionsERlS0_` | `void (ptr, ptr, ptr)` | `api/setup.cpp` |

| Candidate artifact | SHA-256 on this run |
|---|---|
| empire-earth | `7e5d36323affddc9014aedaf7a18a03b2d379c533f45b05399decb1edfcca39c` |
| native/Mod/aoc.dylib | `5e659397de5eed8cd671130088b33156f9ae5724651050f264d151baaa6ca301` |
| overridable.json | `75342becae8c7b63dd24ba9ee919e808a385e9aca715174798d20b49b97ddd1f` |
| nm -gUj empire-earth, sorted with LC_ALL=C | `38e5f8703c4e32c14b51a9958503b7f4e44a4f5d47344600640cc3eaa7d52b6b` |

## Repeat offline

Use an empty disposable clone of this branch, Apple Silicon, Python
3.12 (tested 3.12.16), Apple Clang 21, CMake and Ninja on PATH. Set
`AI_REPO` and `INVENTORY_REPO` to local clones holding the commits above,
`DL` to a read-only cache for the project's SHA-checked SDL3, fonts and
wgpu archives, and `PY` to the Python executable. Keep game data absent.
Run from the root. The two inventory commands and the independent
generator gate **must currently exit 1**. Inspect the specific report
and final diagnostic each time before continuing.

```sh
mkdir -p build
git clone --no-hardlinks "$AI_REPO" build/AgeOfAI
git -C build/AgeOfAI switch --detach ca262ebb8298e121622ead26906a79ef2c777b84
git clone --no-hardlinks "$INVENTORY_REPO" build/Inventory
git -C build/Inventory switch --detach 70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9
cp docs/age-of-ai/chain_inventory.py build/measure.py
git switch --detach afaf119c61cb0b240e967b2974bc5606ae05e15e
"$PY" -IB tools/fetch_posix.py --dl "$DL" sdl3 fonts wgpu
"$PY" -IB tools/xbuild.py game --game ee --target macos-arm64 -j 4 --incremental
"$PY" -IB build/measure.py

git switch --detach 5af95cbf2ecabd0f8b1e27129fe2ebed452f0347
"$PY" -IB tools/override_entry.py check
"$PY" -IB tests/mods/engine_chains.py
"$PY" -IB tools/xbuild.py game --game ee --target macos-arm64 -j 4 --incremental
"$PY" -IB build/measure.py
"$PY" -IB build/AgeOfAI/scripts/build/openee64_posix.py "$PWD" macos-arm64 4 --check
```

The reader writes ignored `build/{a1,chains}-inventory.json` and uses
the candidate engine tools. Require `PASS A1 comparison` on the second
measurement followed by `Unresolved A2 bindings`. A failed comparison also
exits nonzero. The independent strict gate ends with `No module built`.
The loader fixture emits existing sprintf deprecation warnings. The
first configure attempt lacked CMake on PATH and passed after selecting
the workspace toolchain. The following A1 checks also passed, including
the two repeats on generated AoC texts.

```sh
for t in paratrooper_regression terrain_regression aoc_join_version minimap_guard_test; do
    "$PY" -IB tests/"$t".py || exit 1
done
clang++ -std=c++17 -Iinclude -I"src/Art of Conquest/Mod" tests/aoc_save_layout_test.cpp \
    "src/Art of Conquest/Mod/EEAoCSaveLayout.cpp" -o build/aoc_save_layout_test
build/aoc_save_layout_test
D=build/xbuild/macos-arm64/game/native/Mod/texts
"$PY" -IB tests/paratrooper_regression.py "$D/Empire Earth/Units/EEUCBuilding.cpp"
"$PY" -IB tests/terrain_regression.py "$D"
```

## A2 handoff for develop

The two #6 chains passed offline. Keep the build blocked. The seven
unbound adapters and all fallback call sites are unchanged from the
repaired generator on A1. First establish native gather provenance for
`stock_add_gathered` in treaty sharing so transfers cannot be counted as
income. The others are `edit_box_center_text`, `ui_control_vtable_copy`,
`ui_form_place`, `ui_form_set_design_size`, `ui_form_show` and
`ui_label_measure`.

Six table targets still lack overrides. Review `UnloadTransport`,
`FerryGatherers`, `SetGoal`, `FreeNode` and the shared installer for
`EECPUnitManager::Update` before presentation's `RTSMiniMap::Ping`.
The AI directory directly calls 25 zero-body targets and 14 failed
installers. The two reviewed manual fallbacks `ag_launch` and
`patch_formation_slots` still have three sites. Static calls include
disabled and test paths and exclude indirect calls.

Retail checks and AoC data conversion skipped absent inputs. No AI
link or deployment, game launch, activation, live module order, save
round trip, LAN comparison or cross-platform build was attempted.
Keep the classic control separate and verify expansion detection and
the other shared overrides before claiming combined behavior.
