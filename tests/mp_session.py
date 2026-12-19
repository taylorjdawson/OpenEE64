"""Offline tests. Two tiny scripted children stand in for the game's file protocol."""
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/harness'))
import mac_mp as mp


# Run in a different working directory and home per child. The only shared
# test files represent the join, ready and start messages over the transport.
FIXTURE = r'''#!/usr/bin/env python3
import os
from pathlib import Path
import time
import sys

env = os.environ
role = env['EE_TEST_MP_ROLE']
host = role == 'host'
root = Path.cwd().parent
run = root.parent
ui = Path(env['EE_TEST_UI'])
mode = (run / 'case').read_text()
assert root.name == role and env['HOME'] == env['CFFIXED_USER_HOME'] == str(root / 'home')
assert env['TMPDIR'] == str(root / 'tmp') and env['EE_CONFIG'] == str(root / 'config.ini')
assert env['EE_TEST_MOD_JOIN_DIRECT'] == '1' and 'EE_TEST_SYNC_DUMP' not in env
assert 'EE_TEST_MOD_SYNC_LOOPBACK' not in env and env['EE_TEST_LOCKSTEP'] == '1'
(root / 'pid').write_text(str(os.getpid()))
if not host and mode == 'exit':
    sys.exit(9)
if mode != 'no-transport':
    print('EE_MP_LOOPBACK_V1', role, env['EE_TEST_MP_PORT'], flush=True)
mods = Path(env['EE_DATA_ROOT']) / 'Mods'
mods.mkdir()
ai = mode != 'classic'
text = ''
for name, module, count in [('Art of Conquest', 'aoc', 410), ('Age of AI', 'ageofai', 286)][:1 + ai]:
    text += f'  on   {name} (id 0, simulation)\n'
    text += ''.join(f'{name}: its native module overrides fn{i} (simulation)\n' for i in range(count))
    text += f'{name}: its native module {module}.dylib started\n'
if ai:
    text += 'synced files: grille.ageofai plays 11 files, 4096 bytes'
    text += '\n' if host or mode == 'fallback' else " (the host's)\n"
    folder = mods / 'Age of AI/ageofai'
    folder.mkdir(parents=True)
    log = '# session 2026-01-01 00:00:00\ntime_ms,player,phase,other\n'
    log += '# eeaimod loaded: hook targets=ok assign=ok update=ok\n'
    log += '# game start: mode=1\n'
    for slot in (3, 4):
        log += f"# game ai: P{slot} at 0.0 min: the game's computer player is off for it (aoai_enabled=1) - only the mod's own code plays it\n"
        if mode != 'silent' or slot == 3:
            log += f'10000,{slot},tick,' + '0,' * 36 + '0x0,' + '0,' * 6 + '00' * 9 + ',' + '00' * 18 + ',0\n'
    if mode == 'truncated':
        log += '10200,3,tick,\n'
    (folder / 'ageofai_log.csv').write_text(log)
(mods / 'mods.log').write_text(text)
phase = 'idle'
seq = tick = 0
limit = int(env['EE_TEST_MP_TICKS'])
while True:
    if (ui / 'test.command').exists():
        n, action, a, b = (ui / 'test.command').read_text().split()
        if int(n) > seq:
            seq = int(n)
            if action == 'mp_host':
                assert host
                (run / 'hosted').touch()
                phase = 'lobby'
            elif action == 'mp_join':
                assert not host and (run / 'hosted').exists()
                if mode == 'timeout':
                    continue
                (run / 'joined').touch()
                phase = 'lobby'
            elif action == 'mp_ready':
                assert (run / 'joined').exists()
                (root / 'ready').touch()
            elif action == 'mp_start':
                assert host and ready == 2
                (run / 'start').touch()
            else:
                raise AssertionError(action)
    ready = sum((run / r / 'ready').exists() for r in ('host', 'client'))
    humans = 1 + int((run / 'joined').exists())
    if (run / 'start').exists():
        phase = 'game'
    checksum = 23 if mode == 'mods' and not host else 12
    form = 12 if phase == 'idle' else 11 if phase == 'game' else 26
    text = f'form {form} controls 0\ncommand {seq}\npid {os.getpid()}\n'
    text += f'mp role {role} phase {phase} humans {humans} ai 2 ready {ready} error none mods {checksum}\n'
    if phase == 'game':
        stop = min(tick + 10, limit)
        if tick < stop:
            with open(env['EE_TEST_SYNC'], 'a') as stream:
                for i in range(tick, stop):
                    mismatch = int(not host and mode == 'drift' and i == 47)
                    stream.write(f'{i} {i} 00000001 110 {mismatch:08x} 00000000 0 {int(host)}\n')
        tick += 10
        local = 1 if host or mode == 'local' else 2
        text += f'game ms {tick * 100} ticks {tick} over 0 players 5 map 1 local {local}\n'
        text += ''.join(f'player {i} observer 0 result 0 population 5 victory 5\n' for i in range(5))
    (ui / 'temporary').write_text(text)
    (ui / 'temporary').replace(ui / 'ui-state.txt')
    time.sleep(0.022)
'''


class Pair(unittest.TestCase):
    def exercise(self, mode, reason=None):
        with tempfile.TemporaryDirectory() as directory:
            run = Path(directory).resolve()
            (run / 'case').write_text(mode)
            args = mp.parser().parse_args(['--app', directory, '--out', directory, '--ticks', '200',
                                           '--timeout', '5', '--duration', '5'])
            args.ai = mode != 'classic'
            if mode == 'timeout':
                args.timeout = 2
            paths = {}
            for role in mp.ROLES:
                root = run / role
                for folder in ['home', 'tmp', 'out', 'data']:
                    (root / folder).mkdir(parents=True)
                (root / 'config.ini').touch()
                exe = root / 'fixture'
                exe.write_text(FIXTURE)
                exe.chmod(0o700)
                paths[role] = {name: str(root / name) for name in ['home', 'tmp', 'out', 'data']}
                paths[role].update(config=str(root / 'config.ini'), exe=str(exe))
            report = {}
            with patch.dict(os.environ, EE_TEST_SYNC_DUMP='3', EE_TEST_MOD_SYNC_LOOPBACK='1'):
                if reason:
                    with self.assertRaisesRegex(mp.Failure, reason):
                        mp.run_pair(args, paths, report)
                else:
                    mp.run_pair(args, paths, report)
                    self.assertEqual(report['sync']['matched_ticks'], 200)
                    self.assertEqual(len(report['activation']), 2)
                    self.assertTrue((run / 'samples.jsonl').is_file())
            if mode == 'drift':
                self.assertEqual(report['sync']['first_divergence']['tick'], 47)
            if mode == 'mods':
                self.assertFalse((run / 'hosted').exists())
            for role in mp.ROLES:
                pid = run / role / 'pid'
                if pid.exists():
                    with self.assertRaises(ProcessLookupError):
                        os.kill(int(pid.read_text()), 0)

    def test_success(self):
        for mode in ('classic', 'ai'):
            with self.subTest(mode=mode):
                self.exercise(mode)

    def test_refusals(self):
        for mode, reason in [('drift', 'sync-divergence'), ('local', 'wrong-players'),
                             ('mods', 'mod-checksum'), ('exit', 'client-exit-9'),
                             ('truncated', 'invalid-economy'), ('silent', 'missing-economy'), ('fallback', 'ai-files-origin'),
                             ('no-transport', 'no-transport-proof')]:
            with self.subTest(mode=mode):
                self.exercise(mode, reason)

    def test_join_timeout(self):
        self.exercise('timeout', 'timeout-joined')

    def test_reserved_and_occupied_ports(self):
        with tempfile.TemporaryDirectory() as root, patch.object(mp, 'check_idle'), \
                patch.object(mp, 'Path', return_value=Path(root)), patch.object(mp.socket, 'socket') as factory:
            bind = factory.return_value.__enter__.return_value.bind
            bind.side_effect = OSError()
            with self.assertRaisesRegex(mp.Failure, 'loopback-port-unavailable-43000'):
                with mp.reservation(43000):
                    self.fail('occupied port accepted')
            bind.reset_mock(side_effect=True)
            with mp.reservation(43000):
                self.assertEqual(bind.call_count, 64)
                with self.assertRaisesRegex(mp.Failure, 'pair-already-running'):
                    with mp.reservation(44000):
                        self.fail('second reservation accepted')

    def test_existing_game(self):
        with patch.object(mp.subprocess, 'run') as call:
            for code in (0, 2):
                call.return_value.returncode = code
                with self.assertRaises(mp.Failure):
                    mp.check_idle()
            call.return_value.returncode = 1
            mp.check_idle()

    def test_snapshot_identity(self):
        with self.assertRaisesRegex(mp.Failure, 'wrong-process'):
            mp.state('pid 246\n', 'client', 247)
        with self.assertRaisesRegex(mp.Failure, 'bridge'):
            mp.state('pid 246\nmp role host phase error humans 1 ai 0 ready 0 error invalid mods 2\n', 'host', 246)


if __name__ == '__main__':
    unittest.main()
