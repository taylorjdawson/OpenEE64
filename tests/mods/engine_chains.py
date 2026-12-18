"""Offline arm64 engine-chain test. Run from the engine root with python -IB tests/mods/engine_chains.py."""
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import override_entry

UNITS = {
    'Civilization Builder/EECivilizationManager.cpp': (
        'bool EECivilizationManager::ApplyUpgrade(', '_ZN21EECivilizationManager12ApplyUpgradeEtl', 'i1 (ptr, i16, i64)'),
    'Empire Earth/EEGameOptions.cpp': (
        'void EEGameOptions::GetMapDimensions(', '_ZN13EEGameOptions16GetMapDimensionsERlS0_', 'void (ptr, ptr, ptr)'),
}


def test(work, revision=None):
    bodies = []
    for unit, (prefix, name, _) in UNITS.items():
        path = 'src/Empire Earth/' + unit
        source = (subprocess.check_output(['git', 'show', revision + ':' + path], cwd=ROOT, text=True)
                  if revision else (ROOT / path).read_text())
        start = source.index('\n' + prefix) + 1
        previous = source.rindex('\n', 0, start - 1) + 1
        if source[previous:start].startswith('EE_OVERRIDABLE('):
            start = previous
        bodies.append(source[start:source.index('\n}', start) + 2])
    upgrade, dimensions = (row[1] for row in UNITS.values())
    bodies += [f'const char* upgradeName = "{upgrade}";', f'const char* dimensionsName = "{dimensions}";']
    (work / 'chain_bodies.inc').write_text('\n'.join(bodies))
    compiler = ['clang++', '-arch', 'arm64', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all']
    cmd = [*compiler, '-std=c++17', '-I', ROOT / 'include',
           '-I', ROOT / 'src/Empire Earth/Mods', '-I', work]
    text = subprocess.check_output([*cmd, '-Xclang', '-disable-llvm-passes', '-S', '-emit-llvm',
                                    Path(__file__).with_suffix('.cpp'), '-o', '-'], text=True)
    ir, entries = override_entry.rewrite(text)
    wanted = {} if revision else {n: ('simulation', s) for _, n, s in UNITS.values()}
    actual = {e['name']: (e['kind'], e['signature']) for e in entries}
    if actual != wanted:
        raise SystemExit(f'expected {wanted}, found {actual}')
    (work / 'host.ll').write_text(ir)
    (work / 'table.c').write_text(override_entry.table_source(entries, darwin=True))
    subprocess.run(['clang', '-arch', 'arm64', '-c', 'table.c', '-o', 'table.o'], cwd=work, check=True)
    subprocess.run([*compiler, '-Wl,-dead_strip', 'host.ll', 'table.o',
                    '-o', 'fixture'], cwd=work, check=True)
    subprocess.run([work / 'fixture'], cwd=work, check=True)
    print('PASS', revision or 'marked chains, refusal and removal')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as folder:
        test(Path(folder), 'afaf119c61cb0b240e967b2974bc5606ae05e15e')
        test(Path(folder))
