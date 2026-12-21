# OpenEE64 and Empire Earth: Age of AI on Apple Silicon

[Status](STATUS.md) · [Source pins](pair.json) · [Port work in #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [AI contributor guide](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/main/AGENTS.md)

**Local single-player checkpoint, 2026-12-19.** Two seeded openings
verified that both computers ran Age of AI with Art of Conquest.
A separate [single-Mac multiplayer build](STATUS.md#single-mac-multiplayer)
matched the recorded ticks, but two clients crashed during shutdown.
Two-Mac LAN remains unverified.
[Classic 1.0.7](BUILD_107.md)
remains separate with the original AI.

| Repository | Responsibility | Starting point |
|---|---|---|
| [OpenEE64](https://github.com/taylorjdawson/OpenEE64) | Engine, native AoC, extension points, diagnostics, packaging, LAN validation and the tested pair | `develop` for coordination, [engine source](https://github.com/taylorjdawson/OpenEE64/tree/8d58aaa406f3ac4c73510f480beaa0f22520204d) for this test |
| [Empire Earth: Age of AI](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI) | Computer strategies, unit behavior, settings, native adapters, generator and AI fixtures | `main` for orientation, [Mac source](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/tree/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2) for this test |

The AI generator reads marks and exports from the selected engine build.
Its C++ adapters translate those calls for the mod. Changing either side
can invalidate the other. Keep the repositories separate and leave classic
builds usable without an AI checkout. The engine's `develop` branch owns
the single revision manifest. Branch tips can move.

## Start in an empty directory

Use Git, Python 3.12 and the Apple Silicon toolchain. Keep full history for
the comparison fixtures. These commands use fresh directories. Inspect
existing worktrees before reusing them. Set PY to an absolute executable.

```sh
git clone --branch codex/a2-engine-module https://github.com/taylorjdawson/OpenEE64.git OpenEE64
git clone --branch codex/a2-integration https://github.com/taylorjdawson/Empire-Earth-Age-of-AI.git AgeOfAI
export OPENEE64="$PWD/OpenEE64" AI="$PWD/AgeOfAI" OPENEE64_TARGET=macos-arm64
git -C "$OPENEE64" show origin/develop:docs/age-of-ai/pair.json > pair.json
"$PY" -IB - <<'PY'
import json, os, subprocess
from pathlib import Path
pair = json.loads(Path('pair.json').read_text())
if pair['target'] != os.environ['OPENEE64_TARGET']:
    raise SystemExit('wrong target')
for key, folder in [('engine', 'OPENEE64'), ('ai', 'AI')]:
    item = pair[key]
    def git(*args):
        return subprocess.check_output(['git', *args], cwd=os.environ[folder], text=True).strip()
    if git('remote', 'get-url', 'origin') != 'https://github.com/' + item['repository'] + '.git':
        raise SystemExit('unexpected origin for ' + key)
    if git('status', '--porcelain'):
        raise SystemExit('preserve changes in ' + key)
    git('switch', '--detach', item['commit'])
    if git('rev-parse', 'HEAD') != item['commit']:
        raise SystemExit('wrong revision for ' + key)
    print(key, item['commit'], pair['stage'])
PY
```

The engine pin predates this page. Read the latest handoff with
`git -C "$OPENEE64" show origin/develop:docs/age-of-ai/STATUS.md`.
To start work, branch from the selected revision in the repository you
own. Use a new `codex/` branch and record the task in the engine issue.

## Reproduce the offline checks

Quick test with no game or engine build required. It compiles extracted
native functions with synthetic tiles under ASan and UBSan.

```sh
(cd "$AI" && "$PY" -IB tests/space_terrain.py)
```

For the complete check use Xcode, CMake, Ninja and the SHA-checked package
cache. Prepare the reference inventory in a separate engine clone using
[the chain procedure](https://github.com/taylorjdawson/OpenEE64/blob/f2d4f692618623cd7fe6969ea10104463d30d8cb/docs/age-of-ai/CHAINS.md#repeat-offline).
Use the AI fork for AI_REPO and the engine fork for INVENTORY_REPO.
Run the A1 measurement first. For the second measurement switch to
`f2d4f692618623cd7fe6969ea10104463d30d8cb` in place of `5af95cb`.
The handoff commit has identical code and the exact revision expected by
the integration test. Require the A1 comparison to pass before using its
output. Never substitute the latest inventory for the reference.

Follow [the paired build commands](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2/docs/handoffs/a2-treaty-income.md#reproduce-in-isolated-checkouts)
with the selected OPENEE64 and AI sources. Build the engine and run the
generator before the treaty fixture. A fresh AI checkout lacks the
generated headers that fixture includes. A2_READER points to the
separate inventory checkout at `70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9`.
A2_CONTROL points to the comparison clone's `build/chains-inventory.json`.
Keep generated output private. Once the engine and control are prepared,
run the [integrated checks](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2/docs/handoffs/a2-integration.md#reproduce)
from the AI root. Confirm all thirteen binding tests ran without skips.

## Results and next work

The engine retains all 660 earlier marks and 39,378 earlier exports.
The seven new entries bring the totals to 667 marks and 39,400
exports. The engine compiled 1,432 units and the expansion built
172 units with the same 410 overrides. Paratrooper, terrain, minimap,
save layout and join version checks passed offline. The full retail
table trees were unavailable. Local staging verified converted data
from a separate installation and omitted its saves and profiles.

The first build let AoC replace the entire physics tick. The expansion
body would skip the host's player and tick-end notifications. The tested
build intercepts the calls from the scheduler and catch-up loop and
keeps the virtual tick intact. The checks require the original set of
AoC overrides. Test and optional code remain in the audit.

**Rebuild the host, expansion and AI together.** The new UIControl layout
stores pending and copied clip bounds. Diplomacy uses typed controls and
a host setter. The draw pass intersects nested clips and restores the
previous one. The [subgroup check](https://github.com/taylorjdawson/OpenEE64/blob/8d58aaa406f3ac4c73510f480beaa0f22520204d/tests/mods/subgroup.py)
compares the air and ground loops with `06aca7e7` for surviving units and
exercises final releases under sanitizers. A queue slot can release the
last owner after removing area references. Both consumers now skip those
units. This changes simulation in this candidate even with the mod absent.
Use a distinct matching build on both peers. Classic 1.0.7 stays separate.

The strict check passed for 69 AI units, 286 overrides and all 286
next labels. All eight former blockers cleared. The audit found no ABI
conflicts or direct calls to generated placeholders or failed installers.
The engine owns model acquisition under its locks. The four aircraft
impact calls, manager update and unit death chain to stock behavior.
Wall skirts have a native path. Folded wall extensions lack a renderer
and remain disabled. The historical reader still groups overloads and
flags two manual paths by name. The binding suite checks the exact
overload and the compiled paths.

The packaged 71-unit module and expansion shared 48 override targets.
Before launch, the signed bundle check verified 755 AI and 2,160
expansion imports from the executable. Keep binaries and data private.
A clean clone of the pinned AI revision against this host passed all
thirteen binding tests, rebuilt with the following command and passed
the same signed bundle check after private staging.

```sh
cd "$AI" || exit 1
export PY OPENEE64 OPENEE64_TARGET=macos-arm64
JOBS=8 sh scripts/build/openee64.sh
```

The editor can add flat colors through a six-digit RGB field. The fixture
covers Enter after panel deletion. Verify real focus, resize, clipping,
orders and save/reload. The full gradient dialog remains unavailable and
undo can lose unit state. Local selection, walls and herd updates need
matching peers. Check AoC power queries before the first cleanup tick.
The host controls actual quake movement and audio rate. Test Option drag
and presentation timing in a separate live session.

Player teardown now clears borrowed references before destruction.
Personality colors apply only at computer slot creation. The postgame
summary clips invalid or reversed ranges to the active epoch chain.
The [interval test](https://github.com/taylorjdawson/OpenEE64/blob/8d58aaa406f3ac4c73510f480beaa0f22520204d/tests/mods/epoch_span.py)
checks valid intervals against stock. The renderer releases effect
references under the host world lock. Check real wall, farm and wreck
geometry later. Leave concurrent collection, copied rendering and
during-step rendering disabled. No reported crash was reproduced.

Use `A2_ENGINE_CALLS=1` to locate callers if any gaps reappear.
See the [integration checks](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2/docs/handoffs/a2-integration.md#reproduce)
and [trial procedure](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/fc6ca175f4ee8845afb3dc0efc2f57e74cca75b2/docs/handoffs/a2-module-layout.md).

## Live opening on one Mac

Use fresh writable copies, one game per Mac and a reservation on #5.
An isolated classic control with no AI module matched the earlier 1.0.7
Continental control on all 470 shared ticks. A first AI trial on `af162393`
revealed a missing spaceship collision registration and reads of two
unused stock slots. The current trial checker rejects that run. The fix
in `42f1221e` keeps the earlier speed registrations and sets unused CSV
columns to zero. Only documentation changed between that fix and the pin.

Two new trials used seed 106, Continental Small, Easy, Very Fast, 20
physics ticks per second, lockstep, one human and two computer slots.
Both logged all 410 AoC overrides followed by 286 AI overrides, including
48 over AoC. Both computer players switched to Age of AI and placed
settlements. Use the private checker after each trial.

| Trial | Harness play seconds | Logged ticks | Economy rows per computer during sampling | Final computer populations |
|---|---:|---:|---:|---:|
| First | 44 | 993 | 12 | 9 and 9 |
| Repeat | 48 | 1,075 | 13 | 9 and 10 |

Require contiguous tick numbers starting at zero. With FIRST and REPEAT
set to the two private output directories, run

```sh
"$PY" -IB "$OPENEE64/tools/harness/differential/sync_compare.py" "$FIRST/sync.log" "$REPEAT/sync.log"
```

Ticks 0 through 992 matched across the six simulation fields including
seed, units and checksum. Wall-clock inputs and lead are excluded. The
harness ended its own processes. Clean shutdown, later epochs, live
spaceship contact, transport, attacks and recovery after a save still
need testing. Try Planets Small next. The Windows overload test uses
synthetic metadata. No LAN or long-game result is implied.

## Handoff and upstream work

- Use [engine issues](https://github.com/taylorjdawson/OpenEE64/issues) for both
  repositories. Claim a narrow scope and list both source commits and the
  branch. Reserve game use through #5. Run one game per Mac with isolated
  profiles and preserve the playable installation.
- Publish reviewed source changes to the appropriate fork first. Verify
  the remote commits. Update this record, STATUS.md and pair.json together
  on engine develop for each new tested pair. Record failing checks, skipped
  platforms, remaining blockers and next ownership. Leave experimental
  branches outside the manifest until tested. Never upload game files,
  binaries, private settings, logs, recordings or saves.
- Keep portable fixes and tests separate from fork-specific choices. For
  an upstream candidate, replay the minimal change on a clean branch of
  the relevant original project, document dependencies, and rerun its
  contribution checks. For example, the terrain predicate is small, but
  its inventory assertions depend on the Mac generator changes. Split
  those assertions from any independent submission. Coordinate engine
  changes before dependent AI submissions. Obtain explicit approval
  before opening any upstream PR.
