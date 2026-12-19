"""Verify both Step2 bodies and the expansion override against the pre-hook revision."""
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

base = sys.argv[1] if len(sys.argv) > 1 else '57d8967fef4beaa6eda3d2cd6f734d85df90902e'
target = xbuild.Target('macos-arm64')


def compare(path, model):
    src = path.read_text()
    stock = subprocess.check_output(['git', 'show', base + ':' + path.relative_to(root).as_posix()],
                                    cwd=root, text=True)

    def step(text):
        return text.split('void EEPM' + model + '::Step2(', 1)[1].split('\n}', 1)[0]

    # Expand the actual forwarding bodies in place. Include every condition and every
    # subsequent operation (in particular the expansion's impact decal) in the diff.
    body = step(src)
    common = (root / 'src/Empire Earth/Physics Thread' / path.name).read_text()
    for kind in ['Splash', 'Effect']:
        name = 'EE' + model + 'Crash' + kind
        definition = common.split('EE_OVERRIDABLE(simulation)\nlong ' + name + '(', 1)[1]
        params, operation = definition.split('\n}', 1)[0].split(')\n{\n    return ')
        call, = re.findall(name + r'\(([^)]+)\);', body)
        for param, arg in zip(params.split(', '), call.split(', '), strict=True):
            operation = operation.replace(param.split()[-1], arg)
        body = body.replace(name + '(' + call + ');', operation)
    assert body == step(stock), path


with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for game in ['ee', 'aoc']:
        ee.set_game(game)
        inc = [xbuild.COMPAT, *([ee.AOC_SRC / 'include', ee.AOC_MOD_SRC] if game == 'aoc' else []),
               root / 'include', *[root / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
               *[root / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
        symbols = {}
        callers = {}
        for job in units.jobs_for('exe'):
            path = Path(job[1]).resolve()
            if path.stem not in ('EEPMAirplane', 'EEPMHelicopter'):
                continue
            expansion = path.is_relative_to(ee.AOC_SRC)
            model = path.stem[4:]
            if expansion and model == 'Helicopter':
                assert 'EEPMHelicopter::Step2(' not in path.read_text()
                continue
            obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
            if expansion:
                ir = subprocess.check_output([*[c for c in cmd[:cmd.index('-o')] if c != '-c'],
                                              '-S', '-emit-llvm', '-o', '-', cmd[-1]], text=True)
            else:
                ok, kept = xbuild.marks_kept(job, cmd)
                assert ok, kept
                side = out / 'marks.json'
                ok, log = xbuild.compile_marked(job, obj, cmd, side, kept)
                assert ok, log
                ir = obj.with_suffix('.entry.ll').read_text()
                for kind in ['Splash', 'Effect']:
                    name = 'EE' + model + 'Crash' + kind
                    entry, = [e for e in json.loads(side.read_text()) if name in e['name']]
                    assert (entry['kind'], entry['signature']) == ('simulation', 'i64 (ptr, ptr, ptr)')
                    symbols[name] = entry['name']
            if game == 'aoc' and model == 'Airplane' and not expansion:
                assert not re.search(r'^define .*EEPMAirplane5Step2', ir, re.M)
                continue
            compare(path, model)
            assert model not in callers
            callers[model] = ir
        assert len(symbols) == 4 and len(callers) == 2
        for name, sym in symbols.items():
            ir = callers['Airplane' if 'Airplane' in name else 'Helicopter']
            assert len(re.findall(r'\b(?:invoke|call) .*?@' + sym + r'\(', ir)) == 1, sym
            print(game, sym)
