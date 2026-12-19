"""Exercise the position writes of the remembered-object fill at the pool boundary."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
UNIT = 'src/Empire Earth/Graphics Thread/EERenderObject.cpp'
BASE = '9f2700f0a8ebaf94dffdf58528d541f67974be7a'


def body(source):
    i = source.index('void EERenderObject::FillDoppelgangerObject(')
    return source[source.index('{', i) + 2:source.index('\n}', i)]


before = body(subprocess.check_output(['git', 'show', BASE + ':' + UNIT], cwd=ROOT, text=True))
after = body((ROOT / UNIT).read_text())
guard = '    if (ioCount >= inMaximum)\n        return;\n'
assert after.splitlines()[0].strip().startswith('//')
assert after.split('\n', 1)[1] == guard + before.replace('!(ioCount < inMaximum) || ', '', 1)
assert after.index(guard) < after.index('outObject->')
with tempfile.TemporaryDirectory() as folder:
    work = Path(folder)
    for name, code in [('stock', before), ('current', after)]:
        # Use a synthetic mesh. Stop at the end of the production position writes.
        prefix = code[:code.index('    theTransformation.SetOrientationYPR')]
        assert 'outObject->mLocation.mZ =' in prefix
        (work / (name + '.inc')).write_text(prefix)
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                    '-fno-sanitize-recover=all', '-I', work, Path(__file__).with_suffix('.cpp'),
                    '-o', work / 'capacity'], check=True)
    subprocess.run([work / 'capacity'], check=True)
print('PASS remembered shadows, original in-range positions, full and empty pools unchanged')
