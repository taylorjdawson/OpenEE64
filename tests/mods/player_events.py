"""Compare both slot assignment loops and teardown against the last host."""
import argparse
import json
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parents[2]
base = '31e2e5335192d37a7c8eb4b7253018d4d0cf4d8f'


def section(path, begin, stop, prior=False):
    text = subprocess.check_output(['git', 'show', base + ':' + path], cwd=root, text=True) if prior else (root / path).read_text()
    start = text.index(begin)
    return text[start:text.index(stop, start)]


cp = 'src/Empire Earth/AI Thread/EEComputerPlayer.cpp'
bounds = ('EEComputerPlayer::~EEComputerPlayer()', '\n}')
body = section(cp, *bounds)
assert body.splitlines()[2].strip() == 'EEComputerPlayerLeaving(this);'
assert body.replace('    EEComputerPlayerLeaving(this);\n', '', 1) == section(cp, *bounds, True)
assert 'EE_OVERRIDABLE(simulation)\nvoid EEComputerPlayerLeaving(EEPlayer*)\n{\n}' in (root / cp).read_text()

stock = '            thePlayer->SetColor(EEGetPlayerColor(theSlot.mColor));'
guard = """            if (theSlot.mType == 0) {
                GEColor theComputerColor;
                EEComputerSlotColor(theSlot.mColor, theComputerColor);
                thePlayer->SetColor(theComputerColor);
            } else {
""" + '    ' + stock + """
            }"""
state = 'Empire Earth/Empire Earth/EEGameState.cpp'
for prefix in ('src/', 'src/Art of Conquest/'):
    path = prefix + state
    bounds = ('bool theUsedColors[16]', 'thePlayer->SetCivilizationPoints')
    body = section(path, *bounds)
    assert body.count(guard) == 1
    assert body.replace(guard, stock) == section(path, *bounds, True)
assert section('src/' + state, 'void EEComputerSlotColor(', '\n}') == (
    'void EEComputerSlotColor(unsigned long inIndex, GEColor& outColor)\n{\n    outColor = EEGetPlayerColor(inIndex);')
print('PASS default slot colours in both editions and original destruction order')

parser = argparse.ArgumentParser()
parser.add_argument('--check-target', action='store_true')
if parser.parse_args().check_target:
    game = root / 'build/xbuild/macos-arm64/game'
    marks = json.loads((game / 'overridable.json').read_text())
    for name, sig, unit in [('_Z23EEComputerPlayerLeavingP8EEPlayer', 'void (ptr)', cp[4:]),
                            ('_Z19EEComputerSlotColormR7GEColor', 'void (i64, ptr)', state)]:
        assert marks.count(dict(name=name, kind='simulation', signature=sig, unit=unit)) == 1
        ir = (game / 'obj' / (unit.replace(' ', '_').replace('/', '__') + '.entry.ll')).read_text()
        assert re.search(r'\b(?:call|invoke) .*?@' + name + r'\(', ir), name
    imports = subprocess.check_output(['nm', '-uj', game / 'native/Mod/aoc.dylib'], text=True).splitlines()
    assert '__Z19EEComputerSlotColormR7GEColor' in imports
    print('PASS arm64 player notifications and expansion slot import')
