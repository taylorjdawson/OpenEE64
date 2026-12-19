"""Check the player-file guard against the stock loop and compile just its marked unit."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import ee
import units
import xbuild

ee.set_game('ee')
source = ROOT / 'src/Empire Earth/AI Thread/EECPIntelligence.cpp'
stock = '7ee247d53f4ea62ec5ba29399f912d00447056f4'
control = subprocess.check_output(['git', 'show', stock + ':' + source.relative_to(ROOT).as_posix()],
                                  cwd=ROOT, text=True)


def update(text):
    start = text.index('void EECPIntelligencePlayerFile::Update(')
    return text[start:text.index('\n}', start) + 2]


expected = update(control).replace('    while (theUnit != NULL)', '    bool theFirst = true;\n    while (theUnit != NULL)')
expected = expected.replace('if (theUnit->mHitPoints > 0) {',
                            'if (this->CountUnit(inPlayer, theUnit, theFirst)) {\n            theFirst = false;')
assert update(source.read_text()) == expected
target = xbuild.Target('macos-arm64')
job = next(j for j in units.jobs_for('exe') if Path(j[1]).resolve() == source)
inc = [xbuild.COMPAT, ROOT / 'include', *[ROOT / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
       *[ROOT / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
name = '_ZN26EECPIntelligencePlayerFile9CountUnitEP16EEComputerPlayerP6EEUnitb'
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
    side = out / 'marks.json'
    ok, log = xbuild.compile_marked(job, obj, cmd, side)
    if not ok:
        sys.exit(log)
    entries = [e for e in json.loads(side.read_text()) if e['name'] == name]
    assert [(e['kind'], e['signature']) for e in entries] == [('ai', 'i1 (ptr, ptr, ptr, i1)')]
    ir = obj.with_suffix('.entry.ll').read_text()
    assert sum('@' + name + '(' in line and 'call ' in line for line in ir.splitlines()) == 1
print('PASS stock update comparison and macOS arm64 CountUnit entry')
