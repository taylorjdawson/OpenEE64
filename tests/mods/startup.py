"""Check the two post-startup calls against the pinned source and optional arm64 build."""
import argparse
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
UNIT = 'Empire Earth/Empire Earth/EECommandLine.cpp'
BASE = '7ee717cf400790379cf1dce95612cdbe3c537742'
PARSE = '_Z18EEParseCommandLinePKc'
LOAD = '_Z25EELoadGameFromCommandLineRK7UString'


def check_source():
    path = 'src/' + UNIT
    previous = subprocess.check_output(['git', 'show', BASE + ':' + path], cwd=ROOT)
    current = (ROOT / path).read_bytes()
    assert current.count(b'EE_OVERRIDABLE(simulation)\n') == 2
    assert current.replace(b'#include "ee/EEModOverride.h"\n', b'').replace(
        b'EE_OVERRIDABLE(simulation)\n', b'') == previous
    for name in (b'bool EEParseCommandLine(', b'long EELoadGameFromCommandLine('):
        assert b'EE_OVERRIDABLE(simulation)\n' + name in current
    startup = (ROOT / 'src/Empire Earth/Empire Earth/Empire Earth.cpp').read_text()
    assert startup.index('if (EEParseCommandLineFirstPass(') < startup.index('theInitialized = EEInitializePart1();')
    assert startup.index('theInitialized = EEInitializePart1();') < startup.index('if (EEParseCommandLine(')
    print('PASS original command-line and save load code, first pass unchanged')


def check_target():
    game = ROOT / 'build/xbuild/macos-arm64/game'
    entries = json.loads((game / 'overridable.json').read_text())
    exports = set(subprocess.check_output(['nm', '-gUj', game / 'empire-earth'], text=True).splitlines())
    for name, signature in ((PARSE, 'i1 (ptr)'), (LOAD, 'i64 (ptr)')):
        assert entries.count(dict(name=name, kind='simulation', signature=signature, unit=UNIT)) == 1
        assert all('_' + name + suffix in exports for suffix in ('', '$slot', '$base'))
    assert not any('EEParseCommandLineFirstPass' in e['name'] for e in entries)
    caller = game / 'obj/Empire_Earth__Empire_Earth__Empire_Earth.cpp.o'
    calls = subprocess.check_output(['nm', '-uj', caller], text=True).splitlines()
    assert '_' + PARSE in calls and '_' + PARSE + '$base' not in calls
    code = (game / 'obj/Empire_Earth__Empire_Earth__EECommandLine.cpp.entry.ll').read_text()
    assert len(re.findall(r'\b(?:call|invoke) .*?@' + LOAD + r'\(', code)) == 1
    print('PASS arm64 startup, parser and queued save dispatch')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    check_source()
    if parser.parse_args().check_target:
        check_target()
