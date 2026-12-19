"""Check the stock map list and, with --check-target, its arm64 simulation entry."""
import argparse
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
BASE = 'e8ed25ed311cd0720500e5a4fe81b6bafb102d8b'
UNIT = 'Empire Earth/Random Map/EERandomMap.cpp'
STARTUP = 'Empire Earth/Empire Earth/Empire Earth.cpp'
NAME = '_ZN11EERandomMap10InitializeERK10FSFileSpec'


def body(text, head):
    start = text.index('\n' + head) + 1
    return text[start:text.index('\n}', start) + 2]


def parity():
    for unit, head in [(UNIT, 'long EERandomMap::Initialize(const FSFileSpec& inDirectory)'),
                       (STARTUP, 'void EEInitializeGameObjects()\n{')]:
        source = (ROOT / 'src' / unit).read_text()
        previous = subprocess.check_output(['git', 'show', BASE + ':src/' + unit], cwd=ROOT, text=True)
        current = body(source, head)
        assert current == body(previous, head), unit
        if unit == UNIT:
            assert 'EE_OVERRIDABLE(simulation)\n' + head in source
            assert (current.index('sRandomMapGenerators.clear()') < current.index('sRandomMapGenerators.push_back(')
                    < current.index('USort(') < current.index('return 0;'))
        else:
            assert current.count('EERandomMap::Initialize(theDirectory);') == 1
            assert current.index('EERandomMap::Initialize(') < current.index('gGameOptions.SetDefaults()')
    print('PASS unchanged random map initialization, sorting and startup call order')


def target():
    game = ROOT / 'build/xbuild/macos-arm64/game'
    entries = json.loads((game / 'overridable.json').read_text())
    assert [e for e in entries if e['name'] == NAME] == [
        dict(name=NAME, kind='simulation', signature='i64 (ptr)', unit=UNIT)]
    exports = subprocess.check_output(['nm', '-gUj', game / 'empire-earth'], text=True).splitlines()
    for suffix in ('', '$base', '$slot'):
        assert '_' + NAME + suffix in exports
    startup = game / 'obj/Empire_Earth__Empire_Earth__Empire_Earth.cpp.o'
    imports = subprocess.check_output(['nm', '-uj', startup], text=True).splitlines()
    assert '_' + NAME in imports and '_' + NAME + '$base' not in imports
    print('PASS arm64 map list mark, host exports and startup call through the entry')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    parity()
    if parser.parse_args().check_target:
        target()
