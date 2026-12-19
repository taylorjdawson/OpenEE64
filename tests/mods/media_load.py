"""Compile the real media owners and exercise manager publication against stock."""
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
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for unit, module in [('EEGraphicObject', 'exe'), ('GEModelManager', 'lle')]:
        job, = [j for j in units.jobs_for(module) if Path(j[1]).stem == unit]
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        if module == 'lle':
            subprocess.run(cmd, check=True)
            manager = Path(job[1]).resolve()
            continue
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        entry, = [e for e in json.loads(side.read_text()) if 'AcquireMediaModel' in e['name']]
        assert (entry['kind'], entry['signature']) == ('presentation', 'ptr (ptr, ptr)')
        ir = obj.with_suffix('.entry.ll').read_text()
        callers = []
        for line in ir.splitlines():
            if line.startswith('define '):
                caller = line.split('@', 1)[1].split('(', 1)[0]
            elif re.search(r'\b(?:invoke|call) .*?@' + entry['name'] + r'\(', line):
                callers.append(caller)
        print(entry['name'], entry['signature'], callers)
        assert len(callers) == 4 and all('LoadMedia' in c for c in callers)

    def body(source, name):
        return source[source.index(name):].split('\n}', 1)[0] + '\n}\n'

    source = manager.read_text()
    current = ''.join(body(source, n) for n in ('GEModel* GEModelManager::LoadModel(', 'GEModel* GEModelManager::AcquireModel(',
                                                 'GEModel* GEModelManager::LoadModelInternal(', 'long GEModelManager::RemoveModel('))
    if base:
        original = subprocess.check_output(['git', 'show', base + ':' + str(manager.relative_to(root))], cwd=root, text=True)
        current += body(original, 'GEModel* GEModelManager::LoadModel(').replace('::LoadModel(', '::Stock(')
    else:
        current += body(source, 'GEModel* GEModelManager::LoadModel(').replace('::LoadModel(', '::Stock(')
    current += body((manager.parent / 'GEModel.cpp').read_text(), 'void GEModel::Dereference(')
    (out / 'manager.inc').write_text(current)
    subprocess.run(['clang++', '-std=c++17', '-ffp-contract=off', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', out, Path(__file__).with_suffix('.cpp'), '-o', out / 'check'], check=True)
    subprocess.run([out / 'check'], check=True)
print('PASS fresh publication, shared stock reuse, failed prepare, retry, unload and count balance')
