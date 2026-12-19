"""Verify the camera and UI presentation entries against the unmodified host."""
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
entries = {
    'UIManager': {'4PushE': 'i64 (ptr, ptr)', '8SwapFormE': 'i64 (ptr, ptr)', '5PopToE': 'i64 (ptr, ptr)', '3PopE': 'i64 (ptr)'},
    'UIEditBox': {'14UpdateKeyboardE': 'i64 (ptr)'},
    'EEUserInterface': {'ResizeGameScreen': 'void (ptr, i64, i64, i1, i1)'},
    'EECameraControl': {'EECameraGroundZ': 'double (ptr, float, float)'},
    'EEWonNetAvailableGameFormManager': {'EECursorGroundZ': 'double (ptr, float, float)'},
    'EECCEarthquake': {'EEApplyQuakeCamera': 'void (ptr, ptr, ptr)'},
    'RTSGraphics': {'RTSFrameIdleDelay': 'i64 (double)'},
}


def check_source(unit, src):
    stock = subprocess.check_output(['git', 'show', '31e2e5335192d37a7c8eb4b7253018d4d0cf4d8f:' +
                                     src.relative_to(root).as_posix()], cwd=root, text=True)
    s = src.read_text()
    if unit == 'EEUserInterface':
        # Verify the entire test callback and its insertion point. Still compare
        # every other line, including the camera path, with the original source.
        before = '        EEModUIRunCommandHandlers();\n'
        after = '    if (!gFreeCamera) {\n'
        assert stock.count(before + after) == 1
        callback = """    // TEST ONLY: a direct multiplayer fixture owns its lobby controls here (EETestFixture.cpp).
    if (this->mIsUpdating && !this->mIsQuitting) {
        extern void EETestFixtureMultiplayerPass();
        EETestFixtureMultiplayerPass();
    }
"""
        stock = stock.replace(before + after, before + callback + after)
    if unit in ('UIManager', 'UIEditBox', 'EEUserInterface'):
        assert s.replace('EE_OVERRIDABLE(presentation)\n', '').replace('#include "ee/EEModOverride.h"\n', '') == \
            stock.replace('EE_OVERRIDABLE(presentation)\n', '').replace('#include "ee/EEModOverride.h"\n', '')
    elif unit == 'EECCEarthquake':
        def shake(text):
            return re.search(r'void EECCEarthquake::ShakeCamera\(.*?\n}', text, re.S).group()
        assert 'inCamera->SetLocation(inTarget, true, true);' in s
        assert shake(s).replace('                const GE3DPoint theOrigin = theLocation;\n', '').replace(
            'EEApplyQuakeCamera(&::gWorld.mCameraControl, theOrigin, theLocation);',
            '::gWorld.mCameraControl.SetLocation(theLocation, true, true);') == shake(stock)
    elif unit == 'RTSGraphics':
        assert 'return 1;' in re.search(r'unsigned long RTSFrameIdleDelay\(.*?\n}', s, re.S).group()
        assert 'theLastDraw < 0.0 ? -1.0 : theFrameStart - theLastDraw' in s
        begin = 'if (theGraphics->mIsPausePending || theGraphics->mIsResumePending)'
        assert s[s.index(begin):s.index('        } else {', s.index(begin))] in stock
    else:
        assert 'return inMesh->GetMeshZ(inX, inY);' in s
        if unit == 'EECameraControl':
            assert s.count('EECameraGroundZ(&theMesh, ') == 2
            assert 'kCameraNearDistance * kCameraNearDistance)' in s
        else:
            assert 'outPoint.SetZ(::gWorld.mMap->GetHeight(outPoint));' in stock
            assert 'return this->mTerrainMesh.GetMeshZ(inPoint.GetX(), inPoint.GetY());' in (
                root / 'include/ee/EEMap.h').read_text()


with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for unit, names in entries.items():
        job, = [j for j in units.jobs_for('lle' if unit.startswith('UI') else 'exe') if Path(j[1]).stem == unit]
        check_source(unit, Path(job[1]).resolve())
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        for name, signature in names.items():
            entry, = [e for e in json.loads(side.read_text()) if name in e['name']]
            print(entry['name'], entry['kind'], entry['signature'])
            assert (entry['kind'], entry['signature']) == ('presentation', signature)
            if unit not in ('UIManager', 'UIEditBox'):
                ir = obj.with_suffix('.entry.ll').read_text()
                calls = re.findall(r'\b(?:invoke|call) .*?@' + entry['name'] + r'\(', ir)
                assert len(calls) >= (2 if name == 'EECameraGroundZ' else 1)
print('PASS camera, quake, idle delay and UI host entries')
