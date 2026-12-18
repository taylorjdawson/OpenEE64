"""Re-measure real generated AI IR against a freshly linked A1 or #6 tree. See CHAINS.md."""
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path.cwd()
AI = ROOT / 'build/AgeOfAI'
CONTROL = ROOT / 'build/Inventory'
TARGET = 'macos-arm64'
A1 = 'afaf119c61cb0b240e967b2974bc5606ae05e15e'
CANDIDATE = '5af95cbf2ecabd0f8b1e27129fe2ebed452f0347'
GENERATOR = 'ca262ebb8298e121622ead26906a79ef2c777b84'
READER = '70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9'


def revision(repo, expected=None):
    head = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=repo, text=True).strip()
    if expected and head != expected:
        sys.exit(f'expected {expected}, got {head}')
    subprocess.run(['git', 'diff', '--exit-code', '--quiet', 'HEAD'], cwd=repo, check=True)
    return head


def compare(result):
    """Require exactly the two additions relative to A1, including the full AoC and AI tables."""
    before = json.loads((ROOT / 'build/a1-inventory.json').read_text())
    if before['engine'] != A1 or before['ai'] != GENERATOR:
        sys.exit('wrong control')
    upgrades = {'EECivilizationManager::ApplyUpgrade', 'EEGameOptions::GetMapDimensions'}
    marks = {e['name']: e for e in result['marks']}
    extra = {next(iter(before['targets'][k]['definitions'])) for k in upgrades}
    if len(marks) != len(result['marks']) or [m for m in result['marks'] if m['name'] not in extra] != before['marks']:
        sys.exit('unrelated host mark change')
    expected = set(before['exports']) | {name + suffix for name in extra for suffix in ('$slot', '$base')}
    if set(result['exports']) != expected or extra.intersection(result['aoc']):
        sys.exit('unexpected exports or AoC ownership')
    for name in extra:
        if name not in marks or marks[name]['kind'] != 'simulation':
            sys.exit('wrong override kind')
    for key in upgrades:
        name, = before['targets'][key]['definitions']
        before['targets'][key]['marks'] = [marks[name]]
    for key in ('ai', 'aoc', 'targets', 'direct_calls', 'stubs', 'not_emitted', 'host_functions', 'other_externals'):
        if before[key] != result[key]:
            sys.exit('unexpected change in ' + key)
    resolved = {'bad_next': extra, 'no_override': upgrades, 'unmarked': upgrades}
    for key, old in before['problems'].items():
        expected = sorted(set(old) - resolved[key]) if key in resolved else old
        if expected != result['problems'][key]:
            sys.exit('unexpected change in ' + key)
    print('PASS A1 comparison. Two simulation marks added, AoC order and AI fallback calls unchanged.')


def measure():
    head = revision(ROOT)
    revision(AI, GENERATOR)
    revision(CONTROL, READER)
    subprocess.run(['git', 'merge-base', '--is-ancestor', A1, head], cwd=ROOT, check=True)
    if head != A1:
        subprocess.run(['git', 'diff', '--exit-code', '--quiet', CANDIDATE, '--', 'src', 'include', 'tools'], check=True)
    os.environ.update(OPENEE64=str(ROOT), OPENEE64_TARGET=TARGET)
    sys.path[:0] = [str(ROOT / 'tools'), str(AI / 'scripts/build'), str(CONTROL / 'docs/age-of-ai')]
    import ee
    import xbuild
    import native_mod
    import override_entry
    import override_texts
    import gen_openee64 as gen
    import openee64_check
    # Import the reader after the candidate's engine tools. Never invoke the diagnostic generator.
    import inventory
    sys.path.remove(str(CONTROL / 'tools'))
    if inventory.ROOT != CONTROL or any(Path(m.__file__).parent != ROOT / 'tools'
                                        for m in (ee, xbuild, native_mod, override_entry, override_texts)):
        sys.exit('unexpected engine or inventory reader')
    ee.set_game('ee')
    override_texts.use_itanium()
    t = xbuild.Target(TARGET)
    out = t.out / 'game'
    if out.resolve() != ROOT / 'build/xbuild' / TARGET / 'game':
        sys.exit('use the default isolated build output')
    native = out / 'native/Mod'
    aoc = native / 'aoc.dylib'
    symbols = re.findall(r'^    \{"([^"]+)", \(void\*\)&EEModOverride', (native / 'EEModOverrides.cpp').read_text(), re.M)
    if subprocess.check_output(['lipo', '-archs', aoc], text=True).strip() != 'arm64':
        sys.exit('expected arm64 AoC')
    imports = subprocess.check_output(['nm', '-uj', aoc], text=True).splitlines()
    if len(set(symbols)) != 410 or len(symbols) != 410:
        sys.exit('unexpected A1 AoC table')
    print('engine', head, 'AI', GENERATOR)
    print('host, marks SHA-256', inventory.probe_hash(out).splitlines())
    print('AoC SHA-256', sha256(aoc.read_bytes()).hexdigest(), 'overrides', len(symbols))
    subprocess.run([sys.executable, '-IB', gen.__file__], cwd=AI, check=True, stdout=subprocess.DEVNULL)
    third = ROOT / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ROOT / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ROOT / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    plat = xbuild.posix_module(t, out, gen.MOD, inc, ['-O1'])
    if len(plat.marked) != (514 if head == A1 else 516):
        sys.exit('unexpected mark count, rebuild this revision first')
    texts = openee64_check.compile_ir(plat, gen.MOD, 4)
    if len(texts) != 55:
        sys.exit('unexpected AI unit count')
    result = inventory.inventory(plat, gen, texts, {}, [])
    result.update(engine=head, ai=GENERATOR, aoc=symbols, exports=sorted(plat.exported), marks=plat.marked)
    pending = {n for n, reason, *_ in gen.tsv('dropped.tsv') if reason.startswith('unbound:')}
    result['problems']['unbound'] = sorted(pending)
    if not pending.issubset(result['other_externals']):
        sys.exit('recheck the unbound adapter list')
    for key in ('EECivilizationManager::ApplyUpgrade', 'EEGameOptions::GetMapDimensions', 'EEGameState::Create'):
        target = result['targets'][key]
        name, = target['definitions']
        print(key, target['definitions'][name], 'AoC override', name in symbols, 'AoC import', '_' + name in imports)
    label = 'a1' if head == A1 else 'chains'
    report = ROOT / f'build/{label}-inventory.json'
    report.write_text(json.dumps(result, sort_keys=True, indent=2) + '\n')
    passed = openee64_check.check(texts, plat, gen.MOD)
    if head != A1:
        compare(json.loads(report.read_text()))
    if not passed or any(result['problems'].values()):
        sys.exit('Unresolved A2 bindings. No AI module built.')


if __name__ == '__main__':
    measure()
