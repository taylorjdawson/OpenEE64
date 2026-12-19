"""Mechanically expand the mod boundaries and compare the actual stock paths in both editions."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
BASE = '31e2e5335192d37a7c8eb4b7253018d4d0cf4d8f'
EE = 'src/Empire Earth/'
AOC = 'src/Art of Conquest/Empire Earth/'
MSG = EE + 'Communications/EEMessage.cpp'
PANEL = 'User Interface Thread/EEUIFMGMainGroup.cpp'
WALL = EE + 'User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'


def body(path, name, stock=False):
    text = (subprocess.check_output(['git', 'show', BASE + ':' + path], cwd=ROOT, text=True)
            if stock else (ROOT / path).read_text())
    pos = text.index('\n' + name + '(')
    return text[text.index('\n{', pos) + 2:text.index('\n}', pos)].strip()


def check(path, name, count=0, old='', new=''):
    current = body(path, name)
    if count:
        assert current.count(new) == count, name
        current = current.replace(new, old)
    assert current == body(path, name, True), name


for cls in ('EEMSelectUnits', 'EEMUnselectAllUnits', 'EEMAddUnitsToSelectedGroup', 'EEMAddAndRemoveUnitsFromSelectedGroup'):
    check(MSG, 'void ' + cls + '::Execute')
check(MSG, 'void EEMessage::ExecuteMessage', 2, 'thePlayer->UnselectAllUnits()', 'EEDiscardOrderSelection(thePlayer)')
assert body(MSG, 'void EEDiscardOrderSelection') == 'inPlayer->UnselectAllUnits();'
check(MSG, 'void EEMSelectUnit::Execute', 1, 'thePlayer->SelectUnit(', 'EESelectClickedUnit(thePlayer, ')
assert body(MSG, 'void EESelectClickedUnit') == 'inPlayer->SelectUnit(inID, inCheckFog, inClear);'
for side in ['Server', 'Client']:
    path = EE + f'Communications/EE{side}.cpp'
    assert body(path, f'long EE{side}::ProcessLocalUserInput') == (
        f'return NESynchronous{side}::ProcessLocalUserInput(inMessage, inPlayer);')
check(EE + 'AI Thread/EEHerd.cpp', 'void EEHerd::Update')
check(EE + 'Scenario Editor/EEUIFScenarioEditor.cpp', 'long EEUIFScenarioEditor::DrawBackground')
check(EE + 'UI Events/EEUIEMainScreenEvents.cpp', 'long EEUIEMSEMultiPlayer::ProcessEvent')
check(EE + 'User Interface Thread/EEUIManager.cpp', 'long EEUIESPELearningScenarios::ProcessEvent')
for event in ('LoadGame', 'RandomMap'):
    check(EE + 'UI Events/EEUIESinglePlayerEvents.cpp', f'long EEUIESPE{event}::ProcessEvent')
assert body(EE + PANEL, 'bool EECanShowCommands') == 'return inPlayer->IsHuman();'
for root in [EE, AOC]:
    check(root + PANEL, 'void EEUIFMGMainGroup::ShowCommands', 1, 'thePlayer->IsHuman()', 'EECanShowCommands(thePlayer)')
assert body(WALL, 'void EEPlaceWallLink') == 'ioPoint.SetZ(inHeight + inPosition.GetZ());'
effect = AOC + 'Graphics Thread/EEE3DEnergyWall.cpp'
for stock in [False, True]:
    source = (subprocess.check_output(['git', 'show', BASE + ':' + effect], cwd=ROOT, text=True)
              if stock else (ROOT / effect).read_text())
    if not stock:
        link = ('EEPlaceWallLink(this->mPoints[i], thePosition, this->mGraphicEffect->GetParam6(), '
                'this->mSegments, i, inX, inY, theOwner);')
        assert source.count(link) == 2
        expanded = source.replace(link, 'this->mPoints[i].SetZ(this->mGraphicEffect->GetParam6() + thePosition.GetZ());')
    else:
        assert expanded == source
print('PASS stock herd, input dispatch, click, stale orders, selection, both command panels, menu, editor and wall links')
