"""Check the two presentation entries and their stock lifetime boundaries."""
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import textwrap

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'tools'))
import ee
import units
import xbuild

ee.set_game('ee')
target = xbuild.Target('macos-arm64')
inc = [xbuild.COMPAT, root / 'include', *[root / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
       *[root / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
job, = [j for j in units.jobs_for('exe') if Path(j[1]).name == 'EERenderObject.cpp']
owner = Path(job[1])
source = owner.read_text()

def method(name):
    return source.split('void EERenderObject::' + name + '(', 1)[1].split('\n}', 1)[0]


def in_order(body, *tokens):
    indices = [body.index(t) for t in tokens]
    assert indices == sorted(indices)


in_order(method('FillRenderLists'), 'UnloadRenderShadows(', 'UnloadRenderUnits(', 'mSelectedUnits.clear()',
         'mMirrorObjects.clear()', 'this->PrepareRecordPools(', 'gUnitPicker.GetLock()->Enter()',
         'this->WalkVisibleTiles(', 'gUnitPicker.GetLock()->Leave()', 'this->FillGhostRecords()')
in_order(method('FillGhostRecords'), 'mGhostUnitsLock->Enter()', 'if (gGhostUnitsChanged)', 'GetNumGhostUnits()',
         'GetModel()', 'LoadMedia()', 'this->FillGhostRecord(', 'mGhostRecords.push_back(', 'mGhostUnitsLock->Leave()')
assert 'GrowFullPools(inUnitsFull, inShadowsFull)' in method('PrepareRecordPools')
release = source.split('void EEReleaseScene()', 1)[1].split('\n}', 1)[0]
in_order(release, 'if (!sSceneInitialised)', 'ReadLock()', 'EEReleaseSceneEffects()', 'ReadUnlock()',
         'UnloadRenderShadows(', 'UnloadRenderUnits(', 'UnloadGhostRecords()', 'gUnitPicker.Reset()')
if len(sys.argv) == 2:
    old = subprocess.check_output(['git', 'show', sys.argv[1] + ':' + owner.resolve().relative_to(root).as_posix()],
                                  cwd=root, text=True)
    before = old.split('void EERenderObject::FillGhostRecords()', 1)[1].split('\n}', 1)[0]
    fields = method('FillGhostRecord').split('{\n', 1)[1].replace('inGhost', 'theGhost').replace('outRecord', 'theRecord')
    actual = method('FillGhostRecords')[1:].replace('            this->FillGhostRecord(theGhost, theRecord);',
                                                                textwrap.indent(fields, '        '))
    assert before == actual
    effects = source.split('void EEReleaseSceneEffects()\n{\n', 1)[1].split('\n}', 1)[0]
    decl, loop = effects.split('    for (unsigned long i = 0;', 1)
    assembled = release.replace('    EEReleaseSceneEffects();', '    for (unsigned long i = 0;' + loop)
    assembled = assembled.replace('    if (!sSceneInitialised)', decl + '    if (!sSceneInitialised)')
    assert old.split('void EEReleaseScene()', 1)[1].split('\n}', 1)[0] == assembled
    print('Ghost placement and locked effect release match stock')
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
    side = out / 'marks.json'
    ok, log = xbuild.compile_marked(job, obj, cmd, side)
    if not ok:
        sys.exit(log)
    entries = json.loads(side.read_text())
    ir = obj.with_suffix('.entry.ll').read_text()
    for entry, caller in [('FillGhostRecord', 'FillGhostRecords'), ('PrepareRecordPools', 'FillRenderLists'),
                          ('EEReleaseSceneEffects', 'EEReleaseScene')]:
        marked, = [e for e in entries if entry in e['name']]
        assert marked['kind'] == 'presentation'
        expected = {'FillGhostRecord': 'void (ptr, ptr, ptr)', 'PrepareRecordPools': 'void (ptr, i1, i1)',
                    'EEReleaseSceneEffects': 'void ()'}
        assert marked['signature'] == expected[entry], marked
        callers = []
        for line in ir.splitlines():
            if line.startswith('define '):
                name = line.split('@', 1)[1].split('(', 1)[0]
            elif re.search(r'\b(?:invoke|call) .*?@' + marked['name'] + r'\(', line):
                callers.append(name)
        assert len(callers) == 1 and caller in callers[0], callers
        print(marked['name'], marked['signature'], callers[0])
