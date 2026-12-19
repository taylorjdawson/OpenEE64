"""Compare each marked game body with the paired base, expanding only the new forwarding calls."""
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
BASE = '976a9e1846b19c93db379f65322ae08efc646930'
EE = 'src/Empire Earth/'
AOC = 'src/Art of Conquest/Empire Earth/'


def body(source, heading):
    match = re.search(r'^' + re.escape(heading) + r'\([^;{}]*\)\n\{', source, re.M)
    assert match, heading
    pos = match.start()
    return source[source.index('\n{', pos) + 2:source.index('\n}', pos)].strip()


def check(path, heading, replace=None):
    old = subprocess.check_output(['git', 'show', BASE + ':' + path], cwd=ROOT, text=True)
    new = (ROOT / path).read_text()
    current = body(new, heading)
    if replace:
        original, helper = replace
        assert current.count(helper) == 1, path
        current = current.replace(helper, original)
    assert current == body(old, heading), (path, heading)
    return new


for file, method in [
    ('Empire Earth/EEWorld.cpp', 'void EEWorld::SetDiplomaticStance'),
    ('Empire Earth/EEWorld.cpp', 'void EEWorld::RebuildTeams'),
    ('Empire Earth/EEWorld.cpp', 'void EEWorld::AddTeam'),
    ('Map/EEMap.cpp', 'bool EEPlayer::IsAlliedWith'),
    ('Units/EEComplexUnit.cpp', 'bool EEComplexUnit::IsPassableBy'),
    ('Units/EEUCGate.cpp', 'bool EEUCGate::AreEnemiesNear'),
    ('Units/EEUCGate.cpp', 'bool EEUCGate::IsPasserNear'),
    ('Units/EEUGHealUnit.cpp', 'void EEUGHealUnit::Work'),
    ('User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp', 'bool EECanHeal'),
    ('Mods/EEModStrings.cpp', 'bool EEModGetText'),
]:
    source = check(EE + file, method)
    kind = 'presentation' if file.startswith('Mods/') else 'simulation'
    assert 'EE_OVERRIDABLE(' + kind + ')\n' + method + '(' in source, method

sectors = check(EE + 'AI Thread/EEAIContinentManager.cpp', 'void EEAIContinentManager::CreatePathSectors',
                ('theSize <= 0xdc', 'EEUseGiganticPathSectors(theSize)'))
assert body(sectors, 'bool EEUseGiganticPathSectors') == 'return inSide <= 0xdc;'

forward = 'EEFindDropLocation(inUnit, outTarget, outPoint, inTarget);'
for root in (EE, AOC):
    shot = check(root + 'Units/EEUnitClass.cpp', 'void EEUnitClass::FireShot', ('EEFindDropLocation', 'EEFindShotLocation'))
    if root == EE:
        assert body(shot, 'void EEFindShotLocation') == forward
    assert body(shot, 'void EEUnitClass::FireShot').count('->StartReloadTimer(') == 2
    for goal in ('EEUGAttackUnit', 'EEUGAttackGround'):
        assert (ROOT / (root + 'Units/' + goal + '.cpp')).read_text().count('->StartReloadTimer(') == 1
    check(root + 'Units/EEComplexUnit.cpp', 'void EEComplexUnit::StartReloadTimer')
missile = check(EE + 'Physics Thread/EEPMMissile.cpp', 'void EEPMMissile::Home',
                ('EEFindDropLocation', 'EEFindMissileLocation'))
assert body(missile, 'void EEFindMissileLocation') == forward
markers = check(EE + 'Communications/EEClient.cpp', 'void EESendGroupCommand',
                ('theMarkers == 10', 'EEGroupMarkerLimitReached(theMarkers)'))
assert 'EE_OVERRIDABLE(simulation)\nbool EEGroupMarkerLimitReached(' in markers
assert body(markers, 'bool EEGroupMarkerLimitReached') == 'return inCount == 10;'
print('PASS stock diplomacy, healing, gates, text, command markers, missile and both editions of fire and reload')

# Both display sites retain their original fallback when no event handler serves the list.
for path in ('UI Events/EEUIELobbyEvents.cpp', 'WONAPI/WONLobby/GameCode/EmpireEarth/EELobbyMisc.cpp'):
    current = (ROOT / (EE + path)).read_text()
    old = subprocess.check_output(['git', 'show', BASE + ':' + EE + path], cwd=ROOT, text=True)
    if path.endswith('EEUIELobbyEvents.cpp'):
        # The separate scenario fixture covers these two changes to Start.
        button = 'inForm->GetControl(kLobbyStartGameButton)->SetDisplayMode(kDisplayModeHidden);'
        guard = ('// The native random-map test invokes Start without a visible form.\n'
                 '        if (inForm != NULL)\n            ' + button)
        assert current.count(guard) == current.count('EESeedGameRandom(TMGetTime());') == 1
        current = current.replace(guard, button).replace('EESeedGameRandom(TMGetTime());', 'srand(TMGetTime());')
    else:
        # Pin the direct-IP fixture branch and retain a whole-file comparison.
        original = """bool EEIsMultiplayerGame(bool inFlag)
{
    return inFlag ? gGameOptions.mIsMultiplayer : true;
}"""
        direct = """bool EEIsMultiplayerGame(bool inFlag)
{
    // TEST ONLY: direct IP uses the in-game lobby. The server assigns open slots and the client opens the
    // lobby on acceptance, instead of expecting WON to have done both. Keep the multiplayer game options intact.
    extern bool EETestFixtureDirectLobby();
    return inFlag ? gGameOptions.mIsMultiplayer && !EETestFixtureDirectLobby() : true;
}"""
        assert old.count(original) == 1
        old = old.replace(original, direct)
    assert current.count('EEFindDisplayedGameOptionChoice(') == 1
    assert current.replace('EEFindDisplayedGameOptionChoice(', 'EEFindGameOptionChoice(') == old
for path, name in [('UI Events/EEUIELobbyEvents.cpp', 'void LobbyShowGameOptions'),
                   ('WONAPI/WONLobby/GameCode/EmpireEarth/EELobbyMisc.cpp', 'bool EELobbyFindOptionEntry')]:
    check(EE + path, name, ('EEFindGameOptionChoice(', 'EEFindDisplayedGameOptionChoice('))

choices = check(EE + 'Empire Earth/EEGameOptionChoices.cpp', 'bool EEFindGameOptionChoice')
with tempfile.TemporaryDirectory() as folder:
    test = Path(folder) / 'choices.cpp'
    test.write_text('''
#include <cassert>
#include <cstddef>
enum EEGameOptionChoice { kEEChoiceUnitLimit, kEEChoiceMapSize };
constexpr int kModEventUnitLimitStep = 0, kWorldUnitLimit = 26, kUnitLimitStep = 50;
int* gModHandlers[1];
struct { long low = 50, high = 275; long GetLongValue(long) { return low; }
         long GetLongValue2(long) { return high; } } gWorldTable;
long EEModAskUnitLimitStep(long n, long) { return n < 200 ? 50 : 75; }
bool EEFindGameOptionChoice(EEGameOptionChoice, long n, unsigned long& out) {
    if (n != 50) return false;
    out = 0;
    return true;
}
''' + choices[choices.index('static long EENextUnitLimit('):choices.index('\n}', choices.index('static long EENextUnitLimit('))+2]
        + '\n' + choices[choices.index('bool EEFindDisplayedGameOptionChoice('):choices.index('void EEGetGameOptionChoiceText(')]
        + '''
int main() {
    unsigned long out = 91;
    assert(!EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, 240, out) && out == 91);
    assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, 50, out) && out == 0);
    int handler = 1;
    gModHandlers[0] = &handler;
    assert(!EEFindDisplayedGameOptionChoice(kEEChoiceMapSize, 240, out));
    assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, 240, out) && out == 3);
    assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, 275, out) && out == 4);
    assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, 999, out) && out == 4);
    assert(EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, -1, out) && out == 0);
    gWorldTable.high = 25;
    assert(!EEFindDisplayedGameOptionChoice(kEEChoiceUnitLimit, 50, out));
}
''')
    subprocess.run(['clang++', '-std=c++17', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    test, '-o', test.with_suffix('')], check=True)
    subprocess.run([test.with_suffix('')], check=True)
print('PASS stock lobby fallback and modded saved limits between steps, at endpoints and outside the list')
