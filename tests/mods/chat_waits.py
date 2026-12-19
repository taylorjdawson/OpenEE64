"""Compile only the three chat and timing units. Inline each fallback and compare to stock."""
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
entries = [
    ('exe', 'EEUICChatLine', 'EEDrawChatName', 'presentation', 'void (ptr, ptr, ptr, ptr)'),
    ('exe', 'RTSPhysics', 'RTSWaitForTimerTick', 'simulation', 'i64 (ptr, i64)'),
    ('lle', 'NESynchronousServer', 'NEWaitForSendTick', 'simulation', 'i64 (ptr, i64, i64)'),
]


def compare(src, name):
    stock = subprocess.check_output(['git', 'show', '976a9e1846b19c93db379f65322ae08efc646930:' +
                                     src.relative_to(root).as_posix()], cwd=root, text=True)
    text = src.read_text().replace('#include "ee/EEModOverride.h"\n', '')
    if name == 'RTSWaitForTimerTick':
        # Expand the optional scenario wrapper before comparing all of Main.
        text, count = re.subn(r'if \(theEEPhysics != NULL\)\s+theEEPhysics->RunSimulationTick\(\);\s+'
                              r'else\s+thePhysics->Tick\(\);', 'thePhysics->Tick();', text)
        assert count == 2
    helper = re.search(r'// DEVIATION: [^\n]+\nEE_OVERRIDABLE\(\w+\)\n\w+ ' + name +
                       r'\((.*)\)\n{\n    (?:return )?(.*);\n}\n\n', text)
    text = text.replace(helper[0], '')
    call, = re.finditer(name + r'\((.*)\);', text)
    args = call[1].split(', ')
    params = helper[1].split(', ')
    assert len(args) == len(params)
    inline = helper[2]
    for param, value in zip(params, args):
        inline = inline.replace(param.split()[-1], value)
    assert text.replace(call[0], inline + ';') == stock


with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for module, unit, name, kind, signature in entries:
        job, = [j for j in units.jobs_for(module) if Path(j[1]).stem == unit]
        compare(Path(job[1]).resolve(), name)
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        entry, = [e for e in json.loads(side.read_text()) if name in e['name']]
        print(entry['name'], entry['kind'], entry['signature'])
        assert (entry['kind'], entry['signature']) == (kind, signature)
        ir = obj.with_suffix('.entry.ll').read_text()
        assert len(re.findall(r'\b(?:invoke|call) .*?@' + entry['name'] + r'\(', ir)) == 1
print('PASS chat name and waits, stock fallback and arm64 entry calls')
