# OpenEE64 and Empire Earth: Age of AI on Apple Silicon

[Status](STATUS.md) · [Source pins](pair.json) · [Port work in #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [AI contributor guide](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/main/AGENTS.md)

**Offline checkpoint, 2026-12-18.** The host and AoC build. The AI module
still fails the strict check before linking. [Classic 1.0.7](BUILD_107.md)
runs separately and keeps its original AI.

| Repository | Responsibility | Starting point |
|---|---|---|
| [OpenEE64](https://github.com/taylorjdawson/OpenEE64) | Engine, native AoC, extension points, diagnostics, packaging, LAN validation and the tested pair | `develop` for coordination, [engine source](https://github.com/taylorjdawson/OpenEE64/tree/a15081308a142f1abcd308e1e9b656cc068763d8) for this test |
| [Empire Earth: Age of AI](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI) | Computer strategies, unit behavior, settings, native adapters, generator and AI fixtures | `main` for orientation, [Mac source](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/tree/8b9f2ddfc7c91838667f65b62b6bdc2fdb490402) for this test |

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
git clone --branch codex/a2-ai-hooks https://github.com/taylorjdawson/OpenEE64.git OpenEE64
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

Follow [the paired build commands](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/8b9f2ddfc7c91838667f65b62b6bdc2fdb490402/docs/handoffs/a2-treaty-income.md#reproduce-in-isolated-checkouts)
with the selected OPENEE64 and AI sources. Build the engine and run the
generator before the treaty fixture. A fresh AI checkout lacks the
generated headers that fixture includes. A2_READER points to the
separate inventory checkout at `70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9`.
A2_CONTROL points to the comparison clone's `build/chains-inventory.json`.
Keep generated output private. Once the engine and control are prepared,
run the [integrated checks](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/8b9f2ddfc7c91838667f65b62b6bdc2fdb490402/docs/handoffs/a2-integration.md#reproduce)
from the AI root. Confirm all ten binding tests ran without skips.

## Results and next work

The rebuilt reference at `7ee247d5` matched the previous interface.
The paired host preserves all 517 previous entries and 410 native AoC
overrides. Five new entries raise the totals to 522 marks and 39,041
host exports. The engine tests checked the actual dispatch paths and
callers. The exit test initially looked for the wrong object filename.
After correcting it, the host tests and AoC paratrooper and terrain
regressions passed. No retail data was included.

All 55 AI translation units compiled to intermediate code. All 127
override references matched with zero ABI conflicts. Ten binding tests,
nineteen offline fixtures and four repository checks passed. The large
escape sort initially added two allocation dependencies. Using input
position to break ties removed those dependencies. The control checks
that the resulting LLVM intrinsic lowers away on arm64.

A fresh clone of the AI branch reproduced the passing checks against
the same host and the identical strict report. The strict arm64
`--check` exited 1 before linking. The unbound adapter
`ui_control_vtable_copy` needs native pane clipping. Calls remain to 544
placeholder functions and 170 unavailable installers, down from 547
and 174. The historical reader identifies two manual paths by name and
groups both ResearchNode overloads together. The current control checks
the actual attack and formation calls and requires the exact classic
research overload. Keep the strict check enabled.

The [caller report and next tasks](https://github.com/taylorjdawson/Empire-Earth-Age-of-AI/blob/8b9f2ddfc7c91838667f65b62b6bdc2fdb490402/docs/handoffs/a2-integration.md#next-split)
show zero direct targets in either category under `dll/ai`, down from
three and four. The observer filter excludes unseen, unremembered enemies
from counts and bounds. Remembered units still contribute current positions
and stats. Check the first AI scan and reload timing in live trials.
The other checks cover confirmed exit, kill credit in both editions,
escape ordering through 4,097 units and typed damage tag lookup.

Start with native pane clipping, then audit engine and test callers by
feature. Keep optional paths in the inventory. Direct call counts overlap
across directories and cannot prove gameplay coverage.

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
