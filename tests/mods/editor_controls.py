"""Check native editor control entries and compare stock callers and fallbacks."""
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

base = '31e2e5335192d37a7c8eb4b7253018d4d0cf4d8f'
ee.set_game('ee')
target = xbuild.Target('macos-arm64')
inc = [xbuild.COMPAT, root / 'include', *[root / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
       *[root / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]

expected = {
    '16EEUICUnitIconBar6Update': ('presentation', 'void (ptr)'),
    '16EEUICUnitIconBar9DrawTextA': ('presentation', 'i64 (ptr)'),
    '16EEUICUnitIconBar14MouseLButtonUp': ('simulation', 'i64 (ptr)'),
    '16EEUICUnitIconBar14MouseRButtonUp': ('simulation', 'i64 (ptr)'),
    '19EEUIFMGStatusButton9DrawTextA': ('presentation', 'i64 (ptr)'),
    '19EESEUICCommandUnits14MouseRButtonUp': ('simulation', 'i64 (ptr)'),
    '19EESEUICCommandUnits9MouseMove': ('simulation', 'i64 (ptr, ptr)'),
    '25EEUIEReturnToHomeRotation12ProcessEvent': ('presentation', 'i64 (ptr, ptr, ptr)'),
    '19EEUIFScenarioEditor4Open': ('simulation', 'void (ptr)'),
    '19EEEditorOpeningMode': ('presentation', 'i64 ()'),
    '21EEUIEDisableMouseMove12ProcessEvent': ('presentation', 'i64 (ptr, ptr, ptr)'),
    '17EEUIERotateCamera12ProcessEvent': ('presentation', 'i64 (ptr, ptr, ptr)'),
    '21EEAllowCameraRotation': ('presentation', 'i1 ()'),
    '16EEFreeCameraTurn': ('presentation', 'void (ptr, ptr)'),
    '20EEUseFreeCameraRange': ('presentation', 'i1 ()'),
    '20EEUseFreeCameraFloor': ('presentation', 'i1 ()'),
    '17EECameraEyeHeight': ('presentation', 'float (ptr, float, float)'),
    '6RTSMap5Raise': ('simulation', 'void (ptr, ptr, ptr, ptr, ptr, float, float, float, float, i1)'),
    '5EEMap12UpdateCliffs': ('simulation', 'void (ptr, i64, i64, i64, i64)'),
    '16EEEditorColorSet': ('simulation', 'void (ptr, i64, i64, i64)'),
    '21EEEditorWaterColorSet': ('simulation', 'void (ptr, i64, i64)'),
    '17EELoadTileTexture': ('simulation', 'void (ptr, i64, i64, i64, i1)'),
    '18EECliffTileTexture': ('simulation', 'void (ptr, i64, i64, i64, i1)'),
    '17EERemoveCliffTile': ('simulation', 'void (ptr, i64, i64, i64)'),
    '12EELoadCliffs': ('simulation', 'void (ptr, i64, i64, i64, i64)'),
}

# Reverse just the call-site substitutions before comparing the original method bodies.
stock = {
    'EEEditorOpeningMode()': '2',
    'EEAllowCameraRotation()': 'gFreeCamera',
    'EEUseFreeCameraRange()': 'gFreeCamera',
    'EEUseFreeCameraFloor()': 'gFreeCamera',
    'EEFreeCameraTurn(&gWorld.mCameraControl, ': 'gWorld.mCameraControl.Rotate(',
    'EECameraEyeHeight(&theMesh, ': 'theMesh.GetMeshZ(',
    'EECameraGroundZ(&theMesh, ': 'theMesh.GetMeshZ(',
    'EEEditorWaterColorSet(&theMesh, ': 'theMesh.SetWaterColorSet(',
    'EEEditorColorSet(&theMesh, ': 'theMesh.SetColorSet(',
    'EEEditorColorSet(&this->mTerrainMesh, ': 'this->mTerrainMesh.SetColorSet(',
    'EELoadTileTexture(this, ': 'this->SetTileTerrain(',
    'EECliffTileTexture(this, ': 'this->SetTileTerrain(',
    'EERemoveCliffTile(this, ': 'this->PaintTerrain(',
    'EELoadCliffs(this, ': 'this->UpdateCliffs(',
}
fallbacks = {
    'EEEditorOpeningMode': 'return 2;',
    'EEFreeCameraTurn': 'inCamera->Rotate(inAngles);',
    'EECameraEyeHeight': 'return inMesh->GetMeshZ(inX, inY);',
    'EECameraGroundZ': 'return inMesh->GetMeshZ(inX, inY);',
    'EEEditorWaterColorSet': 'inMesh->SetWaterColorSet(inX, inY);',
    'EEEditorColorSet': 'inMesh->SetColorSet(inX, inY, inSet);',
    'EELoadTileTexture': 'inMap->SetTileTerrain(inX, inY, inTexture, inUnload);',
    'EECliffTileTexture': 'inMap->SetTileTerrain(inX, inY, inTexture, inUnload);',
    'EERemoveCliffTile': 'inMap->PaintTerrain(inX, inY, inTerrain);',
    'EELoadCliffs': 'inMap->UpdateCliffs(inLeft, inRight, inBottom, inTop);',
    **{name: 'return gFreeCamera;' for name in ('EEAllowCameraRotation', 'EEUseFreeCameraRange', 'EEUseFreeCameraFloor')},
}
seen = set()
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for file in ['EEUICUnitIconBar', 'EEUIFMGStatusButton', 'EESEUICCommandUnits', 'EEUIFScenarioEditor',
                 'EEUIECameraEvents', 'EECameraControl', 'RTSMap', 'EEMap']:
        job, = [j for j in units.jobs_for('exe') if Path(j[1]).stem == file]
        source = Path(job[1])
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        ir = obj.with_suffix('.entry.ll').read_text()
        for entry in json.loads(side.read_text()):
            for token, signature in expected.items():
                if token in entry['name']:
                    assert token not in seen and (entry['kind'], entry['signature']) == signature, entry
                    seen.add(token)
                    if token.lstrip("0123456789") in fallbacks:
                        assert re.search(r'\b(?:invoke|call) .*?@' + entry['name'] + r'\(', ir), token
        path = source.resolve().relative_to(root)
        original = subprocess.check_output(['git', 'show', base + ':' + str(path)], cwd=root).decode('latin1')
        text = source.read_text(encoding='latin1')
        for decl, body in re.findall(r'^(\w+ [\w:]+\([^)]*\))\n\{(.*?)^}', text, re.M | re.S):
            name = decl.split('(')[0].split()[1]
            if name in fallbacks:
                assert body.strip() == fallbacks[name], decl
            elif '::' in name and decl in original:
                for new, old in stock.items():
                    body = body.replace(new, old)
                assert decl + '\n{' + body + '}' in original, decl
assert seen == set(expected)
print(f'PASS {len(seen)} native editor entries, callers, stock method bodies and fallbacks')
