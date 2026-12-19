"""Compile only the sound and capture entries and compare their fallback bodies with stock."""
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
    'EEGraphics': {'RenderTo': 'void (ptr, ptr)'},
    'SEConductor': {'SetMusicFolder': 'i64 (ptr, ptr)'},
    'SESoundManager': {'Play': 'i64 (ptr, i64, float, float, float, i1, ptr)',
                       'PlayAndReturnReferencedNode': 'ptr (ptr, i64, float, float, float, i1, ptr)',
                       'SetMaxChannels': 'i64 (ptr, i64)'},
    'SEMixer': {'PlayChannel': 'i64 (ptr, i64)', 'SetChannelSample': 'i64 (ptr, i64, ptr)',
                'SetSampleVolume': 'i64 (ptr, ptr, float)'},
}


def stock(path):
    return subprocess.check_output(['git', 'show', '7ee717cf400790379cf1dce95612cdbe3c537742:' +
                                    path.relative_to(root).as_posix()], cwd=root, text=True)


with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for cls, names in entries.items():
        job, = [j for j in units.jobs_for('exe' if cls == 'EEGraphics' else 'lle') if Path(j[1]).stem == cls]
        src = Path(job[1]).resolve()
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        for name, signature in names.items():
            symbol = f'{len(cls)}{cls}{len(name)}{name}E'
            entry, = [e for e in json.loads(side.read_text()) if symbol in e['name']]
            print(entry['name'], entry['kind'], entry['signature'])
            assert (entry['kind'], entry['signature']) == ('presentation', signature)
            if cls == 'SEMixer':
                line, = [s.strip() for s in stock(root / 'include/lle/SEMixer.h').splitlines()
                         if s.startswith('    long ' + name + '(')]
                assert line.replace('long ', 'long SEMixer::', 1) in ' '.join(src.read_text().split())
            else:
                body = re.search(r'^.*?' + cls + '::' + name + r'\([^\n]*\n(?:.*?\n)*?}', stock(src), re.M).group()
                assert body in src.read_text()
            if name == 'RenderTo':
                assert 'this->RenderTo(inCapture);' in src.read_text()
                ir = obj.with_suffix('.entry.ll').read_text()
                assert re.search(r'^@_ZTV10EEGraphics .*@' + entry['name'], ir, re.M)
            if name == 'PlayAndReturnReferencedNode':
                ir = obj.with_suffix('.entry.ll').read_text()
                assert re.search(r'\b(?:invoke|call) .*?@' + entry['name'] + r'\(', ir)
print('PASS eight presentation entries and stock bodies')
