"""Compare the actual load and mining bodies to the classic control, with no game process."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
CONTROL = 'f2d4f692618623cd7fe6969ea10104463d30d8cb'
CREDITS = {
    'User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp': 'void EEDepositLoad(',
    'Units/EEUCMiningBuilding.cpp': 'void EEUCMiningBuilding::Update(',
}


def body(unit, start, classic=False):
    path = 'src/Empire Earth/' + unit
    source = (subprocess.check_output(['git', 'show', CONTROL + ':' + path], text=True, cwd=ROOT)
              if classic else (ROOT / path).read_text())
    i = source.index('\n' + start) + 1
    return source[i:source.index('\n}', i) + 2]


def run(work, classic):
    parts = []
    if not classic:
        parts.append(body('Player/EEPlayer.cpp', 'void EEPlayer::AddGatheredResource('))
    for unit, name in CREDITS.items():
        original = body(unit, name, True)
        candidate = body(unit, name)
        if original.count('->AddResource(') != 1 or original.replace('->AddResource(', '->AddGatheredResource(') != candidate:
            raise SystemExit('review changes at ' + name)
        parts.append(original if classic else candidate)
    parts.append(body('AI Thread/EEComputerPlayer.cpp', 'void EEComputerPlayer::AddResource(', classic))
    (work / 'gather_bodies.inc').write_text('\n'.join(parts))
    binary = work / 'credit'
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-I', ROOT / 'include', '-I', work, Path(__file__).with_suffix('.cpp'), '-o', binary], check=True)
    subprocess.run([binary], check=True)
    print('PASS deposit, mining, human and computer accounting', CONTROL if classic else 'candidate')


def audit_target():
    """Verify the linked program and references before stamping the pair for the AI control."""
    out = ROOT / 'build/xbuild/macos-arm64/game'
    host = out / 'empire-earth'
    aoc = out / 'native/Mod/aoc.dylib'
    metadata = out / 'overridable.json'
    name = '_ZN8EEPlayer19AddGatheredResourceEll'
    marks = [e for e in json.loads(metadata.read_text()) if e['name'] == name]
    if marks != [dict(name=name, kind='simulation', signature='void (ptr, i64, i64)', unit='Empire Earth/Player/EEPlayer.cpp')]:
        raise SystemExit('wrong gathered credit mark')
    for artifact in (host, aoc):
        if subprocess.check_output(['lipo', '-archs', artifact], text=True).strip() != 'arm64':
            raise SystemExit('expected thin arm64 builds')
    exports = subprocess.check_output(['nm', '-gUj', host], text=True).splitlines()
    if not all('_' + name + suffix in exports for suffix in ('', '$base', '$slot')):
        raise SystemExit('missing gathered credit exports')
    if name in subprocess.check_output(['nm', aoc], text=True):
        raise SystemExit('review changed AoC gather ownership')
    objects = sorted(p.name for p in (out / 'obj').glob('*.o'))
    callers = []
    for i in range(0, len(objects), 100):
        refs = subprocess.check_output(['nm', '-o', '-u', *objects[i:i+100]], cwd=out / 'obj', text=True)
        callers.extend(line.split(':', 1)[0] for line in refs.splitlines() if line.endswith(' _' + name))
    expected = sorted('Empire_Earth__' + path.replace(' ', '_').replace('/', '__') + '.o' for path in CREDITS)
    if callers != expected:
        raise SystemExit(f'unexpected gather callers: {callers}')
    stamp = ''.join(sha256(path.read_bytes()).hexdigest() + '\n' for path in (host, metadata))
    (out / 'gather-credit.sha256').write_text(stamp)
    print('PASS arm64 mark, host exports, AoC and both gather callers')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    args = parser.parse_args()
    calls = subprocess.check_output(['git', 'grep', '-n', 'AddGatheredResource(', '--', 'src', 'include'],
                                    cwd=ROOT, text=True).splitlines()
    if len(calls) != 4 or sum('->AddGatheredResource(' in line for line in calls) != 2:
        raise SystemExit('review all gathered credit sources')
    with tempfile.TemporaryDirectory() as directory:
        run(Path(directory), True)
        run(Path(directory), False)
    if args.check_target:
        audit_target()
