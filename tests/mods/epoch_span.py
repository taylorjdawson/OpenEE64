"""Compare the native epoch interval with the original valid layout and exercise invalid ranges."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
path = 'src/Empire Earth/UI Events/EEUIEPostGameSummaryEvents.cpp'
base = '36a08d9356874b41229991b3c5505897cd3238fb'
old = subprocess.check_output(['git', 'show', base + ':' + path], cwd=root, text=True)
text = (root / path).read_text()
start = text.index('static unsigned long PGSEpochSpan(')
span = text[start:text.index('\n}', start) + 2]
first = '    unsigned long theFirst = theManager->mFirstTime;'
original = old[old.index('    unsigned long theCount = theManager->mLastTime'):old.index(first) + len(first)]
current = """    unsigned long theFirst = theManager->mFirstTime;
    unsigned long theCount = PGSEpochSpan(theFirst, theManager->mLastTime, gEpochCount);
    if (theCount == 0)
        return;
    float theStep = (theRight - theLeft) / theCount;"""
assert current in text
layout = '// Lays out the epoch tab'
assert text[text.index(layout):].replace(current, original) == old[old.index(layout):]
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'interval.inc').write_text(span + """
static unsigned long original(unsigned long lo, unsigned long hi) {
    struct Range { unsigned long mFirstTime, mLastTime; } range = {lo, hi};
    auto* theManager = &range;
    float theLeft = 0, theRight = 695;
""" + original + """
    return theCount;
}
""")
    subprocess.run(['clang++', '-std=c++17', '-O1', '-fsanitize=address,undefined,unsigned-integer-overflow',
                    '-fno-sanitize-recover=all', '-I', tmp, Path(__file__).with_suffix('.cpp'), '-o', out / 'check'], check=True)
    subprocess.run([out / 'check'], check=True)
print('PASS summary range, classic, expansion, custom epochs, empty, reversed and oversized intervals')
