# OpenEE64 and Empire Earth: Age of AI on Apple Silicon

[Status](STATUS.md) · [Source pins](pair.json) · [Port work in #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [AI contributor guide](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/main/AGENTS.md)

**Offline checkpoint, 2026-12-19.** The host and AoC build. The AI module
still fails the strict check before linking. [Classic 1.0.7](BUILD_107.md)
runs separately and keeps its original AI.

| Repository | Responsibility | Starting point |
|---|---|---|
| [OpenEE64](https://github.com/taylorjdawson/OpenEE64) | Engine, native AoC, extension points, diagnostics, packaging, LAN validation and the tested pair | `develop` for coordination, [engine source](https://github.com/taylorjdawson/OpenEE64/tree/7ee717cf400790379cf1dce95612cdbe3c537742) for this test |
| [Empire Earth: Age of AI](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI) | Computer strategies, unit behavior, settings, native adapters, generator and AI fixtures | `main` for orientation, [Mac source](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/tree/9311594191e3ce06accf5634a78d09d3c6b60c52) for this test |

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
git clone --branch codex/a2-engine-bindings https://github.com/taylorjdawson/OpenEE64.git OpenEE64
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

Follow [the paired build commands](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/9311594191e3ce06accf5634a78d09d3c6b60c52/docs/handoffs/a2-treaty-income.md#reproduce-in-isolated-checkouts)
with the selected OPENEE64 and AI sources. Build the engine and run the
generator before the treaty fixture. A fresh AI checkout lacks the
generated headers that fixture includes. A2_READER points to the
separate inventory checkout at `70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9`.
A2_CONTROL points to the comparison clone's `build/chains-inventory.json`.
Keep generated output private. Once the engine and control are prepared,
run the [integrated checks](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/9311594191e3ce06accf5634a78d09d3c6b60c52/docs/handoffs/a2-integration.md#reproduce)
from the AI root. Confirm all thirteen binding tests ran without skips.

## Results and next work

The paired arm64 host preserved all 522 previous marks and 39,044
previous exports. One new simulation entry and eleven presentation
entries bring those counts to 534 marks and 39,074 exports. All 172
AoC units built with the same 410 overrides. Paratrooper, terrain,
minimap, save layout and join version checks passed offline. No
retail tables or game data were used.

**Rebuild the host, expansion and AI together.** The new UIControl layout
stores pending and copied clip bounds. Diplomacy uses typed controls and
a host setter. The draw pass intersects nested clips and restores the
previous one. The [subgroup check](https://github.com/taylorjdawson/OpenEE64/blob/7ee717cf400790379cf1dce95612cdbe3c537742/tests/mods/subgroup.py)
compares the air and ground loops with `06aca7e7` for surviving units and
exercises final releases under sanitizers. A queue slot can release the
last owner after removing area references. Both consumers now skip those
units. This changes simulation in this candidate even with the mod absent.
Use a distinct matching build on both peers. Classic 1.0.7 stays separate.

The AI branch compiled all 57 units to intermediate code. All 139
override references matched with zero ABI conflicts. Thirteen binding
tests, 32 offline fixtures and four repository checks passed. The strict
check exited 1 before linking. Called placeholders fell from 460 to 374
and failed installers from 168 to 155. Neither AI nor screen files call
these targets directly. A clean AI clone reproduced the checks and the
same strict report against the paired host. The historical reader still
groups two ResearchNode overloads and flags manual paths by name. The
compiler checks the actual calls and exact classic overload.

Map setup now preserves ordering, same-name scripts and full-width load
errors in the fixture. The diplomacy button and camera controls share
a hotkey adapter. The graph fixture uses the paired engine's sampling
rule. Rendering uses typed lists and poses. Keep the optional concurrent
walk disabled pending ownership checks. Test real form lifetimes, chat
delivery and map identity on matching peers after linking.

Use `A2_ENGINE_CALLS=1` with the [binding tests](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/9311594191e3ce06accf5634a78d09d3c6b60c52/docs/handoffs/a2-integration.md#reproduce) for
the owner and direct callers of each remaining engine target. The
[work split](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/9311594191e3ce06accf5634a78d09d3c6b60c52/docs/handoffs/a2-integration.md#next-split) assigns 190 placeholders and 131 failed
installers once across four areas. Continue with editor placement and
undo, map persistence, mixer events and the host render walk. Check all
callers of shared names. Keep optional and test paths in the audit.
Directory counts can overlap.

No module loading, gameplay, save/reload or paired LAN test ran. The
Windows overload selection test uses synthetic metadata. Reserve game
use on #5 after linking. Check AoC activation order, carrier cleanup,
training payments, targeting, casts and repair behavior before LAN.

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
