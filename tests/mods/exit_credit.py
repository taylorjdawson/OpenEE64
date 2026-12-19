"""Verify the two simulation entry points against the pinned engine without starting it."""
import argparse
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
BASE = '7ee247d53f4ea62ec5ba29399f912d00447056f4'
MENU = 'src/Empire Earth/UI Events/EEUIEMainGameOptionsEvents.cpp'
PLAYER = 'src/Empire Earth/Player/EEPlayer.cpp'


def body(path, start, original=False):
    text = (subprocess.check_output(['git', 'show', BASE + ':' + path], cwd=ROOT, text=True)
            if original else (ROOT / path).read_text())
    pos = text.index('\n' + start) + 1
    return text[pos:text.index('\n}', pos) + 2]


def parity():
    for prefix in ('src/', 'src/Art of Conquest/'):
        path = prefix + 'Empire Earth/Units/EEUnit.cpp'
        original = body(path, 'void EEUnit::TakeHit(', True)
        old = '::gWorld.mPlayers[inPlayerNumber]->mSavedGroups.Reset(theSeries, 1);'
        new = '::gWorld.mPlayers[inPlayerNumber]->CreditKill(this, theSeries);'
        assert original.count(old) == 1
        assert original.replace(old, new) == body(path, 'void EEUnit::TakeHit(')
    credit = body(PLAYER, 'void EEPlayer::CreditKill(')
    assert credit.split('{', 1)[1].strip(' \n}') == 'this->mSavedGroups.Reset(inSeries, 1);'
    question = 'long EEUIEMGOEExitGame::ProcessEvent('
    assert body(MENU, question, True) == body(MENU, question)
    callback = 'static void OnExitGame(UIForm* inForm)\n{'
    original = body(MENU, callback, True)
    assert original.count('EEExitGame();') == 1
    assert original.replace('EEExitGame();', 'EEExitAfterConfirmation();') == body(MENU, callback)
    assert body(MENU, 'void EEExitAfterConfirmation()').split('{', 1)[1].strip(' \n}') == 'EEExitGame();'
    print('PASS unchanged exit question, session guards, base and AoC credit conditions and default effects')


def target():
    out = ROOT / 'build/xbuild/macos-arm64/game'
    table = json.loads((out / 'overridable.json').read_text())
    exports = subprocess.check_output(['nm', '-gUj', out / 'empire-earth'], text=True).splitlines()
    credit = '_ZN8EEPlayer10CreditKillEP6EEUnitl'
    for name, signature, unit in [(credit, 'void (ptr, ptr, i64)', PLAYER),
                                  ('_Z23EEExitAfterConfirmationv', 'void ()', MENU)]:
        assert [m for m in table if m['name'] == name] == [
            dict(name=name, kind='simulation', signature=signature, unit=unit[4:])], name
        for suffix in ('', '$base', '$slot'):
            assert '_' + name + suffix in exports, name
    for obj in [out / 'obj/Empire_Earth__Units__EEUnit.cpp.o', out / 'native/Mod/aoc.dylib']:
        imports = subprocess.check_output(['nm', '-uj', obj], text=True).splitlines()
        assert '_' + credit in imports, obj.name
    print('PASS arm64 simulation marks, exports and base/AoC credit imports')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    args = parser.parse_args()
    parity()
    if args.check_target:
        target()
