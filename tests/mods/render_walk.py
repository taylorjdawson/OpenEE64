"""Compile only the marked render owner. Verify the call under the picker lock."""
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from textwrap import dedent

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
walk = source.split('void EERenderObject::WalkVisibleTiles(', 1)[1].split('\n}', 1)[0]
fill = source.split('void EERenderObject::FillRenderLists()', 1)[1].split('\n}', 1)[0]
order = [fill.index(call) for call in ('gUnitPicker.GetLock()->Enter()', 'gUnitPicker.Reset()',
                                      'this->WalkVisibleTiles(theWalk)', 'this->FillShadowCasters(theInfo)',
                                      'gUnitPicker.GetLock()->Leave()', 'this->FillGhostRecords()')]
assert order == sorted(order) and 'GetLock()' not in walk
assert 'theInfo.mNumFightingUnits / theCount' in fill
if len(sys.argv) == 2:
    # Optional independent control, e.g. the engine revision before extraction.
    old = subprocess.check_output(['git', 'show', sys.argv[1] + ':' + owner.resolve().relative_to(root).as_posix()],
                                  cwd=root, text=True).split('void EERenderObject::FillRenderLists()', 1)[1]
    before = old[old.index('        unsigned long theRows ='):old.index('        // DEVIATION: what is out of the view')]
    after = walk[walk.index('    unsigned long theRows ='):]
    assert dedent(before).strip() == dedent(after).strip()
    print('Stock visible traversal identical after dedenting')
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
    side = out / 'marks.json'
    ok, log = xbuild.compile_marked(job, obj, cmd, side)
    if not ok:
        sys.exit(log)
    entry, = [e for e in json.loads(side.read_text()) if 'WalkVisibleTiles' in e['name']]
    assert (entry['kind'], entry['signature']) == ('presentation', 'void (ptr, ptr)')
    ir = obj.with_suffix('.entry.ll').read_text()
    callers = []
    for line in ir.splitlines():
        if line.startswith('define '):
            caller = line.split('@', 1)[1].split('(', 1)[0]
        elif re.search(r'\b(?:invoke|call) .*?@' + entry['name'] + r'\(', line):
            callers.append(caller)
    assert len(callers) == 1 and 'FillRenderLists' in callers[0], callers
    print(entry['name'], entry['kind'], entry['signature'], callers[0])
