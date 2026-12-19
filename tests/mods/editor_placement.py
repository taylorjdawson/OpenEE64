"""Compare the editor action bodies with the paired base and check emitted entry signatures."""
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

base = '7ee717cf400790379cf1dce95612cdbe3c537742'
ee.set_game('ee')
target = xbuild.Target('macos-arm64')
inc = [xbuild.COMPAT, root / 'include', *[root / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
       *[root / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
actions = ['EESEA' + n for n in ('CreateBlankMap', 'CreateRandomMap', 'MoveUnit', 'PaintArea', 'PaintElevation',
           'PaintMoutains', 'PaintTerrain', 'PlaceGate', 'PlaceWall', 'RotateUnits', 'DeleteUnit', 'PlaceUnit')]
jobs = {name: [(name + '8Virtual4', 'void (ptr)')] for name in actions}
for name in ('Undo', 'Redo'):
    jobs['EEUIFSE' + name] = [('EEA' + name + '8Virtual4', 'void (ptr)')]
jobs['EESEAPaintTerrain'].append(('EEEditorCanPlant', 'i1 (ptr, i64, i64, i64, i1, i64)'))
jobs['EEMap'] = [('PaintTerrainRect', 'void (ptr, i64, i64, i64, i64, i64, i64)'),
                 ('PaintEditorColors', 'void (ptr, i64, i64, i64, i64, i64)'), ('EEInstallTerrainPalette', 'void (ptr, ptr)')]
jobs['EESEUnit'] = [('EEPreviewEditorPlacement', 'void (ptr)')]
jobs['EESaveLoad'] = [('LoadSavedGameFile', 'i64 (ptr, i1, i1, i1)')]


def body(text, name):
    i = text.index(name)
    return text[i:text.index('\n}', i) + 2]


with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for file, checks in jobs.items():
        job, = [j for j in units.jobs_for('exe') if Path(j[1]).stem == file]
        source = Path(job[1])
        text = source.read_text(encoding='latin1')
        original = subprocess.check_output(['git', 'show', base + ':' + str(source.resolve().relative_to(root))],
                                           cwd=root).decode('latin1')
        if file.startswith(('EESEA', 'EEUIFSE')):
            name = 'void ' + checks[0][0][:-9] + '::Virtual4()'
            assert body(text, name) == body(original, name)
        if file == 'EEMap':
            for fn, change, stock in [('PaintTerrainRect', 'this->PaintEditorColors', 'this->SetCliffColorSets'),
                                      ('RegisterTerrainSets', 'EEInstallTerrainPalette(&theMesh, ', 'theMesh.SetColorTable(')]:
                name = 'void EEMap::' + fn + '('
                assert change in body(text, name) and body(text, name).replace(change, stock) == body(original, name)
            assert 'inMesh->SetColorTable(inColors);' in body(text, 'void EEInstallTerrainPalette(')
            assert 'this->SetCliffColorSets(inLeft, inRight, inTop, inBottom, inCliff);' in body(text, 'void EEMap::PaintEditorColors(')
        if file == 'EESEAPaintTerrain':
            name = 'void EESEAPaintTerrain::PlantTerrainUnits('
            assert body(text, name).replace('EEEditorCanPlant', 'EECanPlaceOnTile') == body(original, name)
        if file == 'EESaveLoad':
            assert body(text, 'long LoadSavedGameFile(') == body(original, 'long LoadSavedGameFile(')
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        for name, signature in checks:
            entry, = [e for e in json.loads(side.read_text()) if name in e['name']]
            assert (entry['kind'], entry['signature']) == ('simulation', signature), entry
            if name in ('EEEditorCanPlant', 'EEInstallTerrainPalette', 'PaintEditorColors', 'EEPreviewEditorPlacement'):
                assert re.search(r'\b(?:invoke|call) .*?@' + entry['name'] + r'\(', obj.with_suffix('.entry.ll').read_text())
for edition in ('src', 'src/Art of Conquest'):
    editor = root / edition / 'Empire Earth/Scenario Editor/EEUIFScenarioEditor.cpp'
    assert editor.read_text(encoding='latin1').count('EEPreviewEditorPlacement(gMouse->mPosition);') == 1
    quick = root / edition / 'Empire Earth/Scenario Editor Actions/EEAQuickSaveLoad.cpp'
    assert 'LoadSavedGameFile(theFile, true, true, true)' in quick.read_text(encoding='latin1')
print('PASS 14 editor actions, six simulation entries, stock bodies and both editions')
