"""Compare each marked game body with the paired base, expanding only the new forwarding calls."""
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
BASE = '976a9e1846b19c93db379f65322ae08efc646930'
EE = 'src/Empire Earth/'
AOC = 'src/Art of Conquest/Empire Earth/'


def body(source, heading):
    pos = source.index('\n' + heading + '(')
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
