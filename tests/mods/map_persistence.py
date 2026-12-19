"""Compare game save and selection entry paths with the unmodified host, optionally check the arm64 binary."""
import argparse
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
BASE = '7ee717cf400790379cf1dce95612cdbe3c537742'
SAVE = 'Persistent/EESaveLoad.cpp'
LOAD = 'Persistent/EEGameStateLoader.cpp'
MSG = 'Communications/EEMessage.cpp'
PLAYER = 'Player/EEPlayer.cpp'
ENTRIES = [
    (SAVE, '_Z13WriteSaveGameRK7UStringmR6FSFileS3_', 'i64 (ptr, i64, ptr, ptr)'),
    (LOAD, '_ZN17EEGameStateLoader4LoadER6FSFile', 'i1 (ptr, ptr)'),
    (LOAD, '_Z21EELoadGameStateMemoryR12FSMemoryFileR6FSFile', 'i64 (ptr, ptr)'),
    (MSG, '_ZN14EEMSelectUnits9PackUnitsERNSt3__16vectorImNS0_9allocatorImEEEEm', 'void (ptr, ptr, i64)'),
    (PLAYER, '_ZN8EEPlayer21ExecuteLocalSelectionEP9NEMessageb', 'void (ptr, ptr, i1)'),
]


def body(unit, head, stock=False):
    path = 'src/Empire Earth/' + unit
    text = (subprocess.check_output(['git', 'show', BASE + ':' + path], cwd=ROOT, text=True)
            if stock else (ROOT / path).read_text())
    start = text.index('\n{', text.index('\n' + head)) + 2
    return text[start:text.index('\n}', start)].strip()


def parity():
    for unit, head in [(SAVE, 'long WriteSaveGame('), (SAVE, 'long SaveGameToFile(FSFileSpec& inFile, unsigned long inTime)\n{'),
                       (LOAD, 'bool EEGameStateLoader::LoadGame('), (MSG, 'static unsigned char CompressUnits('
                        'std::vector<unsigned long>& inUnits, unsigned long inOwner, unsigned char* outBuffer,\n'
                        '                                   std::vector<unsigned long>& outLeftOver)\n{'),
                       ('Actions/EEALasso.cpp', 'void EEALasso::Virtual4('),
                       ('Actions/EEALasso.cpp', 'void EEALasso::SelectUnits(')]:
        assert body(unit, head) == body(unit, head, True), head
    head = 'bool EEGameStateLoader::Load('
    read = body(LOAD, 'long EELoadGameStateMemory(')
    assert read == 'return ioMemory.Load(inFile);'
    assert body(LOAD, head).replace('EELoadGameStateMemory(theMemory, inFile)', 'theMemory.Load(inFile)') == body(LOAD, head, True)
    pack = body(MSG, 'void EEMSelectUnits::PackUnits(')
    for kind, owner in [('GERectangle', 'thePlayerID'), ('EEMSelectUnits', 'inPrevious.mBuffer[0]')]:
        head = 'EEMSelectUnits::EEMSelectUnits(const ' + kind
        original = pack.replace('inUnits', 'theUnits').replace('inOwner', owner)
        assert body(MSG, head).replace('this->PackUnits(theUnits, ' + owner + ');', original) == body(MSG, head, True)
    local = body(PLAYER, 'void EEPlayer::ExecuteLocalSelection(').replace('inAudible', 'true')
    for unit, call, arg in [(PLAYER, 'this', 'inMessage'), (MSG, 'thePlayer', 'this')]:
        head = 'void ' + ('EEPlayer' if unit == PLAYER else 'EEMessage') + '::ExecuteSelectionMessage('
        expanded = body(unit, head).replace(f'{call}->ExecuteLocalSelection({arg}, true);', local.replace('inMessage', arg))
        assert expanded.split() == body(unit, head, True).split()
    print('PASS stock save, load, pack, local execution and continuation ordering')


def target():
    game = ROOT / 'build/xbuild/macos-arm64/game'
    entries = json.loads((game / 'overridable.json').read_text())
    exports = set(subprocess.check_output(['nm', '-gUj', game / 'empire-earth'], text=True).splitlines())
    for unit, name, signature in ENTRIES:
        assert [e for e in entries if e['name'] == name] == [
            dict(name=name, kind='simulation', signature=signature, unit='Empire Earth/' + unit)], name
        for suffix in ('', '$base', '$slot'):
            assert '_' + name + suffix in exports, name
    print('PASS five arm64 simulation entries, signatures and exports')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check-target', action='store_true')
    parity()
    if parser.parse_args().check_target:
        target()
