"""Run the actual AddUnit, index and reset functions with synthetic owners."""
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
path = root / 'src/Empire Earth/Graphics Thread/EEUnitPicker.cpp'
source = path.read_text()


def method(name):
    begin = source.index('EEUnitPicker::' + name + '(')
    start = source.rindex('\n', 0, begin) + 1
    return source[start:].split('\n}', 1)[0] + '\n}\n'


add = method('AddUnit')
slot = '    EEUnitPickerEntry& theEntry = this->mEntries[this->mCount];\n'
assert add.index('return;') < add.index(slot) < add.index('inUnit->Reference();')
if len(sys.argv) > 1:
    stock = subprocess.check_output(['git', 'show', sys.argv[1] + ':' + str(path.relative_to(root))], cwd=root, text=True)
    restored = source.replace(add, add.replace(slot, '').replace('    if (!(this->mCount', slot + '    if (!(this->mCount'))
    assert restored == stock

with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'picker.inc').write_text(''.join(method(n) for n in ('AddUnit', 'ReferenceCarriers', 'Contains', 'Clear', 'Reset')))
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', out, Path(__file__).with_suffix('.cpp'), '-o', out / 'check'], check=True)
    subprocess.run([out / 'check'], check=True)
print('PASS picker capacity guard, index, carrier references and reset')
