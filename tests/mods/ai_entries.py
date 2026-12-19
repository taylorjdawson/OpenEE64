"""Check the arm64 host and AoC against the unmodified 7ee247d5 interface."""
from hashlib import sha256
import json
from pathlib import Path
import re
import subprocess

GAME = Path(__file__).resolve().parents[2] / 'build/xbuild/macos-arm64/game'
HOST = GAME / 'empire-earth'
AOC = GAME / 'native/Mod/aoc.dylib'
# Each added definition must be reachable from a real caller in the linked build.
VISIBILITY = '_ZN26EECPIntelligencePlayerFile9CountUnitEP16EEComputerPlayerP6EEUnitb'
EXIT = '_Z23EEExitAfterConfirmationv'
CREDIT = '_ZN8EEPlayer10CreditKillEP6EEUnitl'
SORT = '_Z21EESortEscapeAttackersP13EEComplexUnitRNSt3__16vectorIP6EEUnitNS1_9allocatorIS4_EEEE'
TAGS = '_Z20EEGetDamageTagPointsP15EEGraphicObjectml'
ADDED = {
    VISIBILITY: ('ai', 'i1 (ptr, ptr, ptr, i1)', 'AI Thread/EECPIntelligence.cpp'),
    EXIT: ('simulation', 'void ()', 'UI Events/EEUIEMainGameOptionsEvents.cpp'),
    CREDIT: ('simulation', 'void (ptr, ptr, i64)', 'Player/EEPlayer.cpp'),
    SORT: ('ai', 'void (ptr, ptr)', 'User Interface Thread/EEFOFindNewTargetNearOldTarget.cpp'),
    TAGS: ('presentation', 'ptr (ptr, i64, i64)', 'Data Pre-Loading Thread/EEGraphicObject.cpp'),
}


def digest(names):
    return sha256(''.join(name + '\n' for name in sorted(names)).encode()).hexdigest()


def symbols(binary, flags):
    return set(subprocess.check_output(['nm', flags, binary], text=True).splitlines())


def check():
    for binary in HOST, AOC:
        assert subprocess.check_output(['lipo', '-archs', binary], text=True).strip() == 'arm64'
    marks = json.loads((GAME / 'overridable.json').read_text())
    baseline = [m for m in marks if m['name'] not in ADDED]
    assert len(baseline) == 517 and len(marks) == 517 + len(ADDED)
    assert sha256((json.dumps(baseline, indent=1) + '\n').encode()).hexdigest() == (
        'b83ae01c45b67e4cd1994e67cf86f6db2e1637680eafe6336ab657c813e749b8')
    exports = symbols(HOST, '-gUj')
    added = {'_' + n + suffix for n in ADDED for suffix in ('', '$base', '$slot')}
    assert added <= exports, added - exports
    pane = {'__Z13UIGetPaneClipv', '__ZN9UIControl11SetPaneClipERK10UIPaneClip'}
    assert pane <= exports, pane - exports
    obj = GAME / 'obj'
    draw, = obj.glob('*__DX7Rasterizer_Draw2D.cpp.o')
    assert '__Z13UIGetPaneClipv' in symbols(draw, '-uj')
    assert '__Z13UIGetPaneClipv' in symbols(obj / 'Low-Level_Engine__User_Interface__UIForm.cpp.o', '-gUj')
    setter = '__ZN9UIControl11SetPaneClipERK10UIPaneClip'
    assert setter in symbols(obj / 'Low-Level_Engine__User_Interface__UIControl.cpp.o', '-gUj')
    survivor = '__ZN20EECPPersonnelRequest16PopSurvivingUnitEv'
    assert survivor in exports
    for consumer in ('EECPASGAir', 'EECPAttackSubGroup'):
        calls = symbols(obj / ('Empire_Earth__AI_Thread__' + consumer + '.cpp.o'), '-uj')
        assert survivor in calls, consumer
    assert digest(exports - {survivor}) == '2313ca2c7f1a798121aa312cd0d3fa832384eda191d873d80b8779f01c5f144f'
    assert digest(exports - pane - {survivor}) == '60ac85da1a5c593132da20300fe58a25b2312c7287be14fb7e78cf222ad228d4'
    assert digest(exports - added - pane - {survivor}) == '6fc96d5f8a611301bfa0499c7efaaf67a968ee3b4dc8ade2b5d119bc0610b1ed'
    aoc = symbols(AOC, '-gUj')
    chains = {n for n in aoc if n.endswith('$next')}
    assert len(chains) == 410
    assert digest(chains) == '19a0495a9982f9fd6c1bece8d71a3bc3ff636b520ef5cfc15813bdb92b70fba0'
    assert not aoc & (added | pane | {survivor})
    imports = symbols(AOC, '-uj')
    assert imports & added == {'_' + CREDIT, '_' + TAGS}, imports & added

    table = (GAME / 'EEModOverridables.c').read_text()
    for name, (kind, signature, source) in ADDED.items():
        unit = 'Empire Earth/' + source
        mark = dict(name=name, kind=kind, signature=signature, unit=unit)
        assert marks.count(mark) == 1, name
        slot = marks.index(mark)
        code = {'simulation': 0, 'ai': 1, 'presentation': 2}[kind]
        assert f'{{"{name}", {code}, &kSlot{slot}, (void*)&kBase{slot}}}' in table, name
        path = GAME / 'obj' / (unit.replace(' ', '_').replace('/', '__') + '.entry.ll')
        ir = path.read_text()
        assert f'@"{name}$slot" = dso_local global ptr @"{name}$base"' in ir, name
        entry = ir.split('; the marked function ' + name + ':', 1)[1].split('\n}', 1)[0]
        assert f'load ptr, ptr @"{name}$slot"' in entry and 'musttail call' in entry, name
        if name in (VISIBILITY, EXIT, SORT):
            assert len(re.findall(r'\b(?:call|invoke) .*?@' + name + r'\(', ir)) == 1, name
    for source, name in [('Units/EEUnit', CREDIT), ('Graphics Thread/EEEDamagedEffect', TAGS)]:
        stem = source.replace(' ', '_').replace('/', '__')
        obj = GAME / 'obj' / ('Empire_Earth__' + stem + '.cpp.o')
        assert '_' + name in symbols(obj, '-uj'), obj.name
        ir = (AOC.parent / 'texts/Empire Earth' / (source + '.ll')).read_text()
        count = len(re.findall(r'\b(?:call|invoke) .*?@' + name + r'\(', ir))
        assert count == (2 if name == TAGS else 1), (source, count)
    print('PASS five arm64 entries and callers, original host interface and 410 AoC chains')


if __name__ == '__main__':
    check()
