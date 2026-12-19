"""Run the damage effect steps and the marked presentation lookup on synthetic media."""
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import override_entry

NAME = '_Z20EEGetDamageTagPointsP15EEGraphicObjectml'
FLAGS = ['clang++', '-arch', 'arm64', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all']


def body(source, key):
    start = source.index(key)
    return source[start:source.index('\n}', start) + 2] + '\n'


def prepare(work):
    src = ROOT / 'src/Empire Earth'
    graphic = (src / 'Data Pre-Loading Thread/EEGraphicObject.cpp').read_text()
    lookup = body(graphic, 'EETagPointList* EEGraphicObject::GetTagPoints(')
    marked = body(graphic, 'EE_OVERRIDABLE(presentation)\nEETagPointList* EEGetDamageTagPoints(')
    unload = body(graphic, 'long EEGraphicObject::UnloadMedia()')
    first = unload.index('        for (theKind = this->mTagPointMaps.begin()')
    last = unload.index('        this->mTagPointMaps.clear();', first)
    (work / 'graphic.inc').write_text(lookup + marked)
    (work / 'cleanup.inc').write_text(unload[first:last] + '        this->mTagPointMaps.clear();\n')
    steps = []
    for edition, method in [(src, 'Step'), (ROOT / 'src/Art of Conquest/Empire Earth', 'StepAoC')]:
        effect = (edition / 'Graphics Thread/EEEDamagedEffect.cpp').read_text()
        step = body(effect, 'long EEEDamagedEffect::Step()')
        assert step.count('EEGetDamageTagPoints(') == 2
        steps.append(step.replace('::Step()', '::' + method + '()'))
    (work / 'steps.inc').write_text(''.join(steps))


def compile_host(work, fixture):
    cmd = [*FLAGS, '-std=c++17', '-I', ROOT / 'include', '-I', work, '-Xclang', '-disable-llvm-passes',
           '-S', '-emit-llvm', fixture, '-o', '-']
    raw = subprocess.check_output(cmd, text=True)
    ir, entries = override_entry.rewrite(raw)
    assert [(e['name'], e['kind'], e['signature']) for e in entries] == [
        (NAME, 'presentation', 'ptr (ptr, i64, i64)')], entries
    (work / 'host.ll').write_text(ir)


def check_callers():
    # Also compile the unabridged units in memory. Each Step must call the
    # marked entry on both the on-map and the part-zero path.
    import ee
    import xbuild
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    third = ROOT / 'src/ThirdParty'
    inc = [xbuild.COMPAT, ROOT / 'include', third / 'dmusic/include', third / 'lua/src', third / 'stb',
           *[ROOT / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    flags = [target.clang(), *target.base_flags(), '-std=c++17', '-w', '-DNDEBUG',
             *xbuild.game_dialect_flags(target, True), *[d for d in ee.MODULE_FLAGS['exe'].split() if d.startswith('-D')],
             *[f'-I{i}' for i in inc], '-Xclang', '-disable-llvm-passes', '-S', '-emit-llvm', '-o', '-']
    src = ROOT / 'src/Empire Earth'
    ir = subprocess.check_output([*flags, src / 'Data Pre-Loading Thread/EEGraphicObject.cpp'], text=True)
    assert [entry for entry in override_entry.rewrite(ir)[1] if entry['name'] == NAME] == [
        {'name': NAME, 'kind': 'presentation', 'signature': 'ptr (ptr, i64, i64)'}]
    for folder in (src, ROOT / 'src/Art of Conquest/Empire Earth'):
        ir = subprocess.check_output([*flags, folder / 'Graphics Thread/EEEDamagedEffect.cpp'], text=True)
        step = next(
            f.split('\n}', 1)[0] for f in ir.split('\ndefine ') if '@_ZN16EEEDamagedEffect4StepEv(' in f.split('\n', 1)[0])
        assert step.count('@' + NAME + '(') == 2


if __name__ == '__main__':
    check_callers()
    with tempfile.TemporaryDirectory() as folder:
        work = Path(folder)
        prepare(work)
        compile_host(work, Path(__file__).with_suffix('.cpp'))
        subprocess.run([*FLAGS, 'host.ll', '-o', 'test'], cwd=work, check=True)
        subprocess.run([work / 'test'], check=True)
    print('PASS damage presentation entry, EE and AoC effects, lookup and release')
