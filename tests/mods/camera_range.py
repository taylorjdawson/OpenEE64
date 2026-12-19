"""Compile only the seven arm64 presentation units and check their live calls and fallback policy."""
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
units_to_check = {
    'EECameraControl.cpp': ('EEGetCameraRange', 'float (i64)', 5),
    'EEUIManager.cpp': ('EECreateEditorForm', 'ptr (ptr)', 1),
    'EEUserInterface.cpp': ('EEResizeEditor', 'void (ptr, i64, i64)', 1),
}
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for file, names in [('EEUIEScrollZoomEvents.cpp', ('KeyboardScroll', 'HotKeyZoom', 'GrabScroll')),
                        ('EEUIEWheelZoom.cpp', ('WheelZoom',))]:
        job, = [j for j in units.jobs_for('exe') if Path(j[1]).name == file]
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'events.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        for event in names:
            entry, = [e for e in json.loads(side.read_text()) if 'EEUIE' + event + '12ProcessEvent' in e['name']]
            assert (entry['kind'], entry['signature']) == ('presentation', 'i64 (ptr, ptr, ptr)')
            print(entry['name'])
    for file, (name, signature, count) in units_to_check.items():
        job, = [j for j in units.jobs_for('exe') if Path(j[1]).name == file]
        source = Path(job[1]).read_text()
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        entry, = [e for e in json.loads(side.read_text()) if name in e['name']]
        print(entry['name'], entry['kind'], entry['signature'])
        assert (entry['kind'], entry['signature']) == ('presentation', signature)
        ir = obj.with_suffix('.entry.ll').read_text()
        assert len(re.findall(r'\b(?:invoke|call) .*?@' + entry['name'] + r'\(', ir)) == count
        if name == 'EEGetCameraRange':
            constants = re.findall(r'^static (?:const )?float (?:kCamera(?:ZoomDistance|RearNormal|NearDistance|'
                                   r'DegreesToRadians)|sCameraFieldOfView) = .*?;', source, re.M)
            body = re.search(r'float EEGetCameraRange\(long inKind\).*?\n}', source, re.S).group()
            (out / 'range.inc').write_text('\n'.join(constants) + '\n' + body)
            assert 'kCameraNearDistance * kCameraNearDistance)' in source
            assert 'theRear = EEGetCameraRange(kCameraRangeRear) * EECameraZoomOutScale' in source
            assert 'theFar = EEGetCameraRange(kCameraRangeEye) * EECameraZoomOutScale' in source
        elif name == 'EEResizeEditor':
            start = source.index('void EEUserInterface::EnterScenarioEditor(')
            enter = source[start:source.index('\n}', start)]
            assert enter.index('PauseGraphics()') < enter.index('CreateScenarioEditor()') < enter.index(
                'EEResizeEditor(this, gGameWindowWidth, gGameWindowHeight)') < enter.index('gWorld.mLock->WriteLock()')
            assert 'inUI->ResizeGameScreen(inWidth, inHeight, false, true);' in source
        else:
            assert 'if (this->mScenarioEditorForm == NULL)\n        this->mScenarioEditorForm = EECreateEditorForm(this);' in source
            assert 'return new EEUIFScenarioEditor(inManager);' in source
    (out / 'test.cpp').write_text("""
#include <cassert>
#include "ee/EEModCamera.h"
static EEModCameraShape shape;
const EEModCameraShape& EEModGetCameraShape() { return shape; }
#include "range.inc"
int main() {
    assert(EEGetCameraRange(kCameraRangeEye) == -20.5f && EEGetCameraRange(kCameraRangeLift) == 10);
    assert(EEGetCameraRange(kCameraRangeRear) == 35 && EEGetCameraRange(kCameraRangeFov) == sCameraFieldOfView);
    shape = {48, 73, 0};
    assert(EEGetCameraRange(kCameraRangeRear) == 73 && EEGetCameraRange(kCameraRangeFov) == 48 * kCameraDegreesToRadians);
}
""")
    subprocess.run(['clang++', '-std=c++17', '-I', root / 'include', out / 'test.cpp', '-o', out / 'test'], check=True)
    subprocess.run([out / 'test'], check=True)
print('PASS camera defaults, declared shape and seven arm64 presentation entries')
