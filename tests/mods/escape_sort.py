"""Check the shared escape-point caller and original sort. No game data or launch."""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import override_entry

BASE = '7ee247d53f4ea62ec5ba29399f912d00447056f4'
UNIT = 'Empire Earth/User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'
TRACE = 'EESortEscapeAttackers(inUnit, theAttackers);'
ORIGINAL = 'USort(theAttackers.begin(), theAttackers.end(), EEUUAngleLess(inUnit));'


def function(source, name):
    start = source.index(name)
    return source[start:source.index('\n}', start) + 2]


def callers():
    src = ROOT / 'src'
    escape = (src / UNIT).read_text(encoding='latin-1')
    control = subprocess.check_output(['git', 'show', BASE + ':src/' + UNIT], cwd=ROOT).decode('latin-1')
    body = function(escape, 'bool EEGetEscapePoint(')
    assert body.count(TRACE) == 1 and body.replace(TRACE, ORIGINAL) == function(control, 'bool EEGetEscapePoint(')
    assert 'if (theAttackers.size() > 1) {\n            ' + TRACE in body
    helper = function(escape, 'EE_OVERRIDABLE(ai)\nvoid EESortEscapeAttackers(')
    assert helper.split('{', 1)[1].strip() == ORIGINAL.replace('theAttackers', 'ioAttackers') + '\n}'
    assert helper.splitlines()[1] + ';' in (ROOT / 'include/ee/EEUnitUtilities.h').read_text()
    for edition in (src, src / 'Art of Conquest'):
        actions = (edition / 'Empire Earth/Units/EEUnitAI.cpp').read_text(encoding='latin-1')
        assert 'case kActionFindSafeLocation:\n        this->FindSafeLocation(inUnit);' in actions
    unit = (src / 'Empire Earth/Units/EEUnitClass.cpp').read_text(encoding='latin-1')
    assert 'mComputerPlayer == NULL || !EEGetEscapePoint(inUnit, theLocation)' in function(unit, 'void EEUnitClass::FindSafeLocation(')
    hits = subprocess.check_output(['git', 'grep', '-E', '(EESortEscapeAttackers|EEGetEscapePoint)\\(', '--', 'src'],
                                   text=True, cwd=ROOT).splitlines()
    assert len(hits) == 4 and all(line.startswith(('src/' + UNIT + ':', 'src/Empire Earth/Units/EEUnitClass.cpp:')) for line in hits)
    return helper, function(escape, 'inline bool EEUUAngleLess::operator()')


def check(work):
    helper, comparator = callers()
    # Exactly representable test keys keep the stock comparison well-defined even for ties.
    source = work / 'sort.cpp'
    source.write_text('''#include <cassert>
#include <vector>
#include "ee/EEModOverride.h"
#include "lle/USort.h"
struct EEUnit { int angle; };
struct EEComplexUnit : EEUnit {};
struct EEUUAngleLess {
    EEComplexUnit* mUnit;
    EEUUAngleLess(EEComplexUnit* u) : mUnit(u) {}
    bool operator()(EEUnit*, EEUnit*) const;
};
double EEGetUnitAngle(EEUnit* u, EEUnit* v) { return v->angle - u->angle; }
''' + comparator + '\n' + helper + '''
int main() {
    EEComplexUnit u{};
    EEUnit units[65];
    std::vector<EEUnit*> attackers;
    for (int i = 0; i < 65; ++i) {
        units[i].angle = i % 5;
        attackers.push_back(&units[i]);
    }
    auto expected = attackers;
    USort(expected.begin(), expected.end(), EEUUAngleLess(&u));
    EESortEscapeAttackers(&u, attackers);
    assert(attackers == expected);
}
''')
    flags = ['clang++', '-std=c++17', '-I', ROOT / 'include']
    ir = subprocess.check_output([*flags, '-S', '-emit-llvm', source, '-o', '-'], text=True)
    rewritten, entries = override_entry.rewrite(ir, source.read_text(), source.name)
    assert len(entries) == 1 and entries[0]['kind'] == 'ai' and entries[0]['signature'] == 'void (ptr, ptr)'
    assert entries[0]['name'] + '$base' in rewritten and entries[0]['name'] + '$slot' in rewritten
    unit = work / 'sort.ll'
    unit.write_text(rewritten)
    subprocess.run(['clang++', unit, '-o', work / 'test'], check=True)
    subprocess.run([work / 'test'], check=True)
    print('PASS shared base and AoC caller, unchanged escape calculation, AI mark and original order', entries[0])
    return entries[0]


def target(entry):
    game = ROOT / 'build/xbuild/macos-arm64/game'
    entries = json.loads((game / 'overridable.json').read_text())
    assert [e for e in entries if e['name'] == entry['name']] == [dict(entry, unit=UNIT)]
    exports = subprocess.check_output(['nm', '-gUj', game / 'empire-earth'], text=True).splitlines()
    assert all('_' + entry['name'] + suffix in exports for suffix in ('', '$slot', '$base'))
    aoc = subprocess.check_output(['nm', game / 'native/Mod/aoc.dylib'], text=True)
    assert entry['name'] not in aoc and 'EEGetEscapePoint' not in aoc
    print('PASS target metadata, exports and AoC ownership')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        mark = check(Path(folder))
    if args.check_target:
        target(mark)
