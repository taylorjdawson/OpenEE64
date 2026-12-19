"""Compile the presentation slots and reconstruct the unmodified frame calls."""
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

ee.set_game('ee')
target = xbuild.Target('macos-arm64')
inc = [xbuild.COMPAT, root / 'include', *[root / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
       *[root / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
base = sys.argv[1] if len(sys.argv) > 1 else None
effects = ['EEE3DRain', 'EEE3DSnow', 'EEE3DHurricane', 'EEE3DDisease', 'EEE3DVirus',
           'EEE3DParticle', 'EEE2DParticle', 'EEE3DWaterSplash']
marks = {c: {'DrawPass5' if c in ('EEE3DDisease', 'EEE3DVirus') else 'DrawPass6': 'i64 (ptr)'} for c in effects}
marks['GEModel'] = {'PrepareTransforms': 'void (ptr)'}
marks['EERenderObject'] = {'PrepareFrameTerrain': 'void (ptr)', 'PickFrameUnits': 'void (ptr, ptr, ptr)',
                           'PickFrameUnit': 'ptr (ptr)'}


def compare(unit, path):
    s = path.read_text()
    if unit == 'EERenderObject':
        def body(name):
            return s.split('EERenderObject::' + name + '(', 1)[1].split('\n{\n', 1)[1].split('\n}', 1)[0].strip()
        frame = body('FillRenderLists')
        frame = frame.replace('this->PrepareFrameTerrain();', body('PrepareFrameTerrain'))
        rect = body('PickFrameUnits').replace('inRectangle', 'theSelection->GetSelectionRectangle()')
        frame = frame.replace('this->PickFrameUnits(theSelection->GetSelectionRectangle(), thePlayer);',
                              rect.replace('inPlayer', 'thePlayer'))
        mouse = body('PickFrameUnit')
        assert mouse.startswith('return ') and mouse.endswith(';')
        frame = frame.replace('this->PickFrameUnit()', mouse[7:-1])
        assert frame.index('gUnitPicker.PickUnit(') < frame.index('theInfo.mPickedUnit->Dereference()')
        assert frame.index('gUnitPicker.GetLock()->Enter()') < frame.index('WalkVisibleTiles(') < frame.index('gUnitPicker.GetLock()->Leave()')
        if base:
            s = subprocess.check_output(['git', 'show', base + ':' + str(path.relative_to(root))], cwd=root, text=True)
            assert frame == body('FillRenderLists')
    elif base:
        stock = subprocess.check_output(['git', 'show', base + ':' + str(path.relative_to(root))], cwd=root, text=True)
        assert s.replace('#include "ee/EEModOverride.h"\n', '').replace('EE_OVERRIDABLE(presentation)\n', '') == stock


with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for unit, methods in marks.items():
        job, = [j for j in units.jobs_for('lle' if unit == 'GEModel' else 'exe') if Path(j[1]).stem == unit]
        compare(unit, Path(job[1]).resolve())
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        ir = obj.with_suffix('.entry.ll').read_text()
        for name, signature in methods.items():
            entry, = [e for e in json.loads(side.read_text()) if name + 'E' in e['name']]
            assert (entry['kind'], entry['signature']) == ('presentation', signature)
            sym = entry['name']
            if unit in effects:
                table = next(line for line in ir.splitlines() if line.startswith('@_ZTV' + str(len(unit)) + unit + ' ='))
                assert '@' + sym in table and '@' + sym + '$base' not in table
            else:
                callers = re.findall(r'\b(?:invoke|call) .*?@' + sym + r'\(', ir)
                assert len(callers) == 1, callers
            print(sym, signature)
