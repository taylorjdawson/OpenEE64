# A2 · macOS arm64 binding inventory

[Issue 2](https://github.com/taylorjdawson/OpenEE64/issues/2) · 2026-12-18 ·
[Handoff](STATUS.md) · [Checker](inventory.py)

**The binding check fails.** The arm64 engine exports every marked entry and
its base implementation. The AI still has unresolved override chains,
incompatible C signatures and simulation fallbacks. The counts below come
from an isolated export probe and diagnostic LLVM IR. There is no working
module or runtime evidence here.

## Reproduce

Use a fresh clone of this fork with this change, Apple Silicon, Xcode
(tested with Apple Clang 21.0.0), CMake, Ninja and Python 3.12 on PATH.
Set `PY` to that Python. The fork base was `baa4885c4605ece9fce0c4f1e83dc65ada5f7846`.
The checker compares tracked engine inputs with
[9a60716f21e50d35fa4853d861a6694c535b6311](https://github.com/Empire-Unearthed/OpenEE64/commit/9a60716f21e50d35fa4853d861a6694c535b6311)
and extracts only pinned [AI source](https://github.com/Grille/Empire-Earth-Age-of-AI/tree/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69)
from Git objects into temporary build storage. Keep retail data absent.
Run from the fork root with default toolchain and output directories.

```sh
git status -sb
git diff --exit-code 9a60716 -- src include tools
mkdir -p build
git clone https://github.com/Grille/Empire-Earth-Age-of-AI.git build/AgeOfAI
git -C build/AgeOfAI switch --detach 00166b3715e0dd40fb9b91caa3e5bdd9b4685e69
"$PY" -IB tools/fetch_posix.py sdl3 fonts wgpu
"$PY" -IB docs/age-of-ai/inventory.py --prepare -j 4
"$PY" -IB docs/age-of-ai/inventory.py build/AgeOfAI
"$PY" -IB docs/age-of-ai/inventory.py build/AgeOfAI --check
```

The last command must currently exit 1 with `Unresolved A2 bindings`.
Both inventory modes write the complete per-target signatures, missing names,
stub lists and caller locations to ignored `build/a2-inventory.json`. Inspect
`targets`, `problems` and `direct_calls`. A repeated caller means multiple
call sites. Keep the JSON local. For the original failure run this separately.

```sh
OPENEE64="$PWD" OPENEE64_TARGET=macos-arm64 "$PY" -IB build/AgeOfAI/scripts/build/gen_openee64.py
```

The measured run used the same SHA-checked SDL 3.4.18, Liberation 2.1.5
and macos-aarch64 wgpu v24.0.3.1 archives from a read-only cache. The
fetch command above also stages the other desktop wgpu packages.
`--prepare` uses [xbuild](../../tools/xbuild.py) with `--game ee --target macos-arm64 --incremental`
and stops immediately after linking `empire-earth`, before AoC, packaging
or execution. Fresh build 1,432/1,432 units at -O1. A repeat reused all
1,432. The retail table checks skipped absent data. The checker verifies
the paired file hashes from that step and requires a thin arm64 executable.

| Probe in `build/xbuild/macos-arm64/game` | SHA-256 on this run |
|---|---|
| `overridable.json` | `e82355a82594048a86b365a210ffe07730b1bb48886fac643bb107369360ce63` |
| `nm -gUj empire-earth \| LC_ALL=C sort` | `0b5039cad9ce1012b84b1b7a41c5dbfab110b19341f0d6cfe35e7efd1e341ae7` |

## What the generator reads

[openee64.sh](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/scripts/build/openee64.sh)
runs generation before selecting the POSIX build.
[Layer.overrides](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/scripts/build/gen_openee64.py#L293)
imports [undname](../../tools/undname.py) unconditionally. On Mac this
raises `AttributeError` at `ctypes.windll.dbghelp`. It then expects
`$OPENEE64_BUILD/exe/lib/overridable.json` (default build/clang-ee).
`both_decorations` looks only in build/xbuild/linux-x86_64/game for
Itanium names. Without that list it leaves Microsoft labels intact.
Its class-name heuristic loses primitive types and qualifiers.

The actual POSIX inputs are the two files above. [xbuild.native_exported](../../tools/xbuild.py)
strips one Mach-O underscore. [override_texts](../../tools/override_texts.py)
demangles the remaining Itanium name. [EEModOverride.h](../../include/ee/EEModOverride.h)
adds the underscore back for literal assembly labels. For each marked F,
F and F$base are program exports. F$next is a **module variable** provided
only for a matching definition by [override_entry](../../tools/override_entry.py).

## Diagnostic boundary

The checker feeds the target list and Itanium demangler into the pinned
generator and supplies Darwin labels at generation time. It preserves the
generator's installer selection. This uncovers **17 plain C helpers** that
stop generation. The probe records them, then models them as dropped to
measure the potential zero bodies. Fifteen have direct callers, including
`stock_add_gathered` and `morale_houses`. Review for keep.txt individually.

Using the POSIX module compiler flags, 50 of 55 units emitted IR initially.
The other five needed the following diagnostic accommodations. All failures
remain blockers. The checker regenerates a separate subset and supplies
declarations only. No generated file is patched and no module is linked.

| Unit | Failure and diagnostic treatment |
|---|---|
| ageofai.c | Declare missing `lstrcmpiA` (settings), `Sleep` and `g_present_frames` (display). Only the first remains a function import in emitted IR. |
| goal.cpp | Omit three heal-goal dest_z accessors. names.tsv maps the inherited member to `EEUnitGoal::0`, producing invalid member access. |
| player.cpp | Omit `player_stock_at`. The layout assertion rejects int[7] over EEPlayer::mResourceCaps, long[7] on LP64. Both `prio_refuses` and `found_own_ok` require it. Use checked element reads. |
| ui.cpp | Forward-declare ee_ui_dialog and ee_ui_dialog_ok. Omit `ui_dialog_init` after the ambiguous constructor call. |
| ui_forms.cpp | Omit `dialog_back_init`. The constructor wrapper fails conversion and its float pointer cannot represent a GEColor reference. |

## Override results

There are **39,019** distinct external program names, including data and
runtime symbols. All 514 marks (315 simulation, 94 AI, 105 presentation)
have both exports. The 87 marks.tsv rows describe 83 installers and 84
distinct qualified targets. Of these, 82 have exactly one mark (39 simulation,
32 AI, 11 presentation), two have none and zero have multiple marks.

Two names have multiple **exported** overloads. Only the two-long
`EECPPlayerInteractionManager::SendChat` is marked, excluding the overload
with a UWideString reference. Only the seven-argument
`EERandomMap::CreateRandomMap` starting with EEGameOptions* is marked,
excluding the five-argument void overload. Clang and module_scan matched
the selected definitions to `i1 (ptr, i64, i64)` and
`i64 (ptr, ptr, i64, ptr, i64, ptr, ptr)` respectively.

| Exact marked definitions | AI | Simulation | Presentation | Total |
|---|---:|---:|---:|---:|
| Generated | 12 | 8 | 1 | 21 |
| Hand-written | 29 | 47 | 9 | 85 |
| Total | 41 | 55 | 10 | 106 |

The 106 cover 76 table targets plus 30 additional functions. Zero lowered
signature mismatches among these definitions. Eight table targets lack a
matching override for different reasons.

- **Exported without a mark** — EECivilizationManager::ApplyUpgrade
  (civilization powers) and EEGameOptions::GetMapDimensions (map setup).
  Both have local definitions and unusable $next references.
- **Marked with zero installers** — EECPPersonnel::UnloadTransport,
  EECPResourceManager::FerryGatherers, EEComplexUnit::SetGoal and
  RTSUnit::FreeNode affect AI or simulation. RTSMiniMap::Ping is presentation.
- **Shared installer** — patch_citizens_wanted binds GetWantedCitizens,
  leaving EECPUnitManager::Update uncovered. Review intent before requiring
  both. Duplicate table rows alone do not imply overloads.

Of 108 distinct $next references, 97 match exactly (21 generated, 76 hand).
Besides the two unmarked functions, nine hand labels encode libstdc++
vector or pair names where libc++ uses `std::__1`. Each has an exact
arm64 override definition but refers to the wrong chain variable.

| Kind | Wrong $next spelling |
|---|---|
| AI | EECPBuildManager::StartBuilding, EECPResourceManager::{FindMines, GetIdleFarms, GetUnfinishedFarms} |
| Simulation | EEFormation::Arrange, EEMakeWallJunctions, EERandomMap::CreateRandomMap, EEUCBasicCitizen::FindNextResource |
| Presentation | EEBuildWallGhosts |

## Other calls and simulation risk

Of 663 distinct IR function declarations without a local definition, 496
match program exports, including PlatPathToNative. Of the remaining 167,
zero are non-runtime Itanium names under the engine classifier. The known
unresolved C calls are `lstrcmpiA`, `player_stock_at` (omitted above) and
`rd_lean_end` from test/control.c. The report retains all remaining names,
including LLVM intrinsics and system functions. System linkage, data imports,
callback pointees and runtime reachability remain unverified.

Two of 1,810 names with both declarations and definitions disagree on
lowered ABI. The landing hook expects `continent_mgr_shore_to_unload` to
return i32 but the adapter returns a pointer. The map-size installer passes
i32 to `patch_map_scales` while its generated no-op expects a pointer.
C linkage hides both conflicts. Opaque pointers also hide layout differences.

| Fallback family | Bodies in source | Distinct directly referenced | Direct sites | Targets called from dll/ai |
|---|---:|---:|---:|---:|
| missing.h zero or no-op | 5,315 | 598 | 1,209 | 29 |
| left_out.cpp failed installers | 231 | 187 | 191 | 14 |
| Two reviewed manual refusals | 2 | 2 | 3 | 1 |

Four zero bodies lack emitted definitions (spec_check, spec_imports, spec_log,
spec_select). Counts use direct call/invoke instructions before LLVM passes,
including test and disabled paths. They exclude indirect calls. The AI column
uses caller source locations and understates simulation exposure outside
dll/ai. No hit frequency or runtime effect was measured.

Review `tile_is_space` in dock selection and map generation, `stock_add_gathered`
in treaty sharing, `game_asg_queue_pop`, the five energy-wall accessors and
the carrier/landing installers first. The native branch of
[ag_launch](https://github.com/Grille/Empire-Earth-Age-of-AI/blob/00166b3715e0dd40fb9b91caa3e5bdd9b4685e69/dll/ai/attack.c#L747)
returns NULL for army.c's outdated-unit attack. Hand-written
`patch_formation_slots` deliberately returns zero while slot goals are absent.
These two manual cases are a reviewed sample.

## Smallest next change

Branch on OPENEE64_TARGET in the AI generator. Import undname only for
Windows. For POSIX read that target's game directory directly and emit
Darwin-aware labels from the exact marked names. Use the same selection
for the nine hand labels through a generated label header. Keep Windows
generation independent. Require a unique full signature before emitting a
binding, then compare the compiled name and lowered ABI with module_scan.
Do not substitute another overload or silently fall back to Linux.

The inventory's `--check` conservatively fails on any recorded gap or direct
fallback, including presentation. For the eventual module build, reject
missing or ambiguous required bindings, wrong chain variables, ABI conflicts
and any unresolved AI, simulation or unclassified call. Review individual
presentation exclusions explicitly and instrument indirect fallback hits.
Resolve the two unmarked targets with A1 before integration. Module load,
AoC ordering, game, persistence and LAN checks remain open.
