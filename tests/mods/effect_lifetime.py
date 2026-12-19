"""Prove the two effect entries leave both editions' stock work and tick ownership intact."""
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'tools'))
import ee
import units
import xbuild

base = '57d8967fef4beaa6eda3d2cd6f734d85df90902e'
ee.set_game('ee')
target = xbuild.Target('macos-arm64')
inc = [xbuild.COMPAT, root / 'include', *[root / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
       *[root / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]


def stock(path):
    return subprocess.check_output(['git', 'show', base + ':' + path.relative_to(root).as_posix()], cwd=root, text=True)


def ordered(text, *steps):
    positions = [text.index(s) for s in steps]
    assert positions == sorted(positions)


shared = root / 'src/Empire Earth'
manager = shared / 'Graphics Thread/EEEffectManager.cpp'
unit = shared / 'Units/EEUnit.cpp'
helper = """// DEVIATION: isolate the death effect of a simple unit. Kill still owns sound and all removal work.
EE_OVERRIDABLE(simulation)
void EECreateUnitDeathEffect(EEEffectManager* inManager, EEUnit* inUnit, EEGraphicEffect* inEffect)
{
    inManager->CreateUnitEffect(inUnit, inEffect, NULL, 0, 0, 0);
}

"""
call = 'EECreateUnitDeathEffect(gEffectManager, this, this->mUnitClass->mDeathEffect);'
assert unit.read_text().replace(helper, '').replace(call,
    'gEffectManager->CreateUnitEffect(this, this->mUnitClass->mDeathEffect, NULL, 0, 0, 0);') == stock(unit)
update = 'void EEEffectManager::Update()'
assert manager.read_text().replace('EE_OVERRIDABLE(simulation)\n' + update, update) == stock(manager)
ordered(manager.read_text().split(update)[1], 'mGoals.Update()', 'DestroyQueued()', 'theEffect->Step() == 7',
        'mEffectsByHandle.erase', 'RemoveEffect(theEffect)', 'theEffect->Release()')
for edition in (shared, root / 'src/Art of Conquest/Empire Earth'):
    physics = edition / 'Physics Thread/EEPhysics.cpp'
    assert physics.read_text() == stock(physics)
    tick = physics.read_text().split('void EEPhysics::Tick()')[1].split('\n}')[0]
    assert tick.count('gEffectManager->Update();') == 1
    ordered(tick, 'UpdateUnits()', 'gEffectManager->Update()', 'EECalamityManager::', 'FlushWorld()')
    if edition == shared:
        ordered(tick, 'EEModAnnouncePlayerTick()', 'UpdateUnits()', 'FlushWorld()', 'EEModAnnounceTickEnd()')
    else:
        ordered(tick, 'mResourceTimerPending', 'UpdateUnits()')
        assert update not in (edition / 'Graphics Thread/EEEffectManager.cpp').read_text()
        assert 'void EEUnit::Kill(' not in (edition / 'Units/EEUnit.cpp').read_text()
    assert 'EEUnit::Kill(inKilled, inKeepResearch, inOther);' in (edition / 'Units/EEComplexUnit.cpp').read_text()

with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    names = {}
    for src in (manager, unit, shared / 'Physics Thread/EEPhysics.cpp'):
        job, = [j for j in units.jobs_for('exe') if Path(j[1]).resolve() == src]
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        names.update({m['name']: m for m in json.loads(side.read_text())})
        ir = obj.with_suffix('.entry.ll').read_text()
        if src == manager:
            continue
        symbol, = [n for n in names if ('EECreateUnitDeathEffect' if src == unit else 'EEEffectManager6Update') in n]
        mark = names[symbol]
        print(symbol, mark['kind'], mark['signature'])
        assert mark['kind'] == 'simulation'
        assert mark['signature'] == ('void (ptr, ptr, ptr)' if src == unit else 'void (ptr)')
        assert len(re.findall(r'\b(?:invoke|call) .*?@' + symbol + r'\(', ir)) == 1
print('PASS both editions, stock effect update and death, arm64 signatures and single callers')
