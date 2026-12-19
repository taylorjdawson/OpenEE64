"""Run both real subgroup consumers against the previous valid cases and new last-owner cases."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
AI = Path('src/Empire Earth/AI Thread')
BASE = '06aca7e7cab8dc91f6a7d1a2a1034fd5c398dbef'


def method(unit, name, old=False):
    path = AI / (unit + '.cpp')
    text = (subprocess.check_output(['git', 'show', BASE + ':' + str(path)], cwd=ROOT, text=True)
            if old else (ROOT / path).read_text())
    start = text.index('\n' + name + '()\n{') + 1
    return text[start:text.index('\n}', start) + 2] + '\n'


def run(folder, old):
    bodies = method('EECPPersonnel', 'void EECPPersonnelRequest::PopSlot', old)
    if not old:
        bodies += method('EECPPersonnel', 'EEComplexUnit* EECPPersonnelRequest::PopSurvivingUnit')
    for unit in ('EECPAttackSubGroup', 'EECPASGAir'):
        name = 'bool ' + unit + '::TakeRequestedUnits'
        body = method(unit, name, old)
        if not old:
            before = 'this->mRequest->mUnits.back().mUnit;\n        this->mRequest->PopSlot();'
            assert method(unit, name, True).replace(before, 'this->mRequest->PopSurvivingUnit();') == body
        bodies += body
    (folder / 'methods.inc').write_text(bodies)
    exe = folder / 'test'
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', folder, Path(__file__).with_suffix('.cpp'), '-o', exe], check=True)
    return subprocess.check_output([exe] if old else [exe, 'last-owner'], text=True)


with tempfile.TemporaryDirectory() as tmp:
    before = run(Path(tmp), True)
    after = run(Path(tmp), False)
    assert before == after and before
print('PASS both subgroup loops, stock survivors, empty slots, transport owners and final releases')
