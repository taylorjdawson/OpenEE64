"""Check scenario test entries and compare stock callers and fallbacks."""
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

base = '976a9e1846b19c93db379f65322ae08efc646930'
ee.set_game('ee')
target = xbuild.Target('macos-arm64')
inc = [xbuild.COMPAT, root / 'include', *[root / 'src/ThirdParty' / p for p in ('dmusic/include', 'lua/src', 'stb')],
       *[root / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]

expected = {
    'EEPhysics17RunSimulationTick': ('simulation', 'void (ptr)'),
    'EEMStartLoading7Execute': ('simulation', 'void (ptr)'),
    'EECPUnitManager17BalanceProduction': ('ai', 'void (ptr, ptr)'),
    'EESaveDonePop': ('presentation', 'void (ptr)'),
    'EESeedGameRandom': ('simulation', 'void (i32)'),
}
seen = set()
with tempfile.TemporaryDirectory() as tmp:
    out = Path(tmp)
    (out / 'obj').mkdir()
    for file in ['RTSPhysics', 'EEASaveGame', 'EEPhysics', 'EECPUnitManager', 'EEMessage', 'EEUIEGameSettingsEvents',
                 'EEUIELobbyEvents', 'EEUIESinglePlayerLoadEvents']:
        job, = [j for j in units.jobs_for('exe') if Path(j[1]).stem == file]
        source = Path(job[1])
        obj, cmd = xbuild.game_job_command(target, job, out, inc, ['-O1'])
        side = out / 'marks.json'
        ok, log = xbuild.compile_marked(job, obj, cmd, side)
        if not ok:
            sys.exit(log)
        for entry in json.loads(side.read_text()):
            assert 'EEPhysics4Tick' not in entry['name'], entry
            for token, signature in expected.items():
                if token in entry['name']:
                    assert token not in seen and (entry['kind'], entry['signature']) == signature, entry
                    seen.add(token)
        path = source.resolve().relative_to(root)
        original = subprocess.check_output(['git', 'show', base + ':' + str(path)], cwd=root).decode('latin1')
        text = source.read_text(encoding='latin1')
        if file == 'EEUIELobbyEvents':
            assert text.count('EEFindDisplayedGameOptionChoice(') == 1
            text = text.replace('EEFindDisplayedGameOptionChoice(', 'EEFindGameOptionChoice(')
            button = 'inForm->GetControl(kLobbyStartGameButton)->SetDisplayMode(kDisplayModeHidden);'
            guard = ('// The native random-map test invokes Start without a visible form.\n'
                     '        if (inForm != NULL)\n            ' + button)
            assert text.count(guard) == 1
            text = text.replace(guard, button)
        if file == 'RTSPhysics':
            text, n = re.subn(r'if \(theEEPhysics != NULL\)\s+theEEPhysics->RunSimulationTick\(\);\s+else\s+thePhysics->Tick\(\);',
                              'thePhysics->Tick();', text)
            assert n == 2
            wait = 'RTSWaitForTimerTick(thePhysics->mTimerTick, 3000)'
            assert text.count(wait) == 1
            text = text.replace(wait, 'thePhysics->mTimerTick->Wait(3000)')
        if file == 'EEASaveGame':
            assert text.count('EESaveDonePop(gUserInterface);') == 1
            assert 'void EESaveDonePop(EEUserInterface* inUI)\n{\n    inUI->CloseForm(NULL);\n}' in text
            text = text.replace('EESaveDonePop(gUserInterface);', 'gUserInterface->CloseForm(NULL);')
        if file == 'EEPhysics':
            assert 'void EEPhysics::RunSimulationTick()\n{\n    this->Tick();\n}' in text
            assert text.count('this->RunSimulationTick();') == 1
            assert 'EEModAnnounceTickEnd(' in text and 'EEModAnnouncePlayerTick(' in text
            text = text.replace('this->RunSimulationTick();', 'this->Tick();')
            assert 'void EESeedGameRandom(unsigned int inSeed)\n{\n    srand(inSeed);\n}' in text
        if file.startswith('EEUIE') or file == 'EEPhysics':
            assert text.count('EESeedGameRandom(TMGetTime());') == 1
            text = text.replace('EESeedGameRandom(TMGetTime());', 'srand(TMGetTime());')
        for decl, body in re.findall(r'^(\w+ [\w:]+\([^)]*\))\n\{(.*?)^}', original, re.M | re.S):
            assert decl + '\n{' + body + '}' in text, decl
assert seen == set(expected), set(expected) - seen
print('PASS five scenario harness entries, stock bodies and scoped seed and save calls')
