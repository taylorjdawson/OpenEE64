"""Offline execution observer. Stub state, actual C++ observer, test writer and shift handlers."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
GAME = ROOT / 'src/Empire Earth'
sys.path.insert(0, str(HERE))
from test_sync_capture import command, invoke, sha, sidecar
import sync_observer as observer


OVERRIDES = b'override 0 _synthetic\n'
SETTINGS = (b'map 7 106 1\nworld 106 2 Continental\n'
            b'rules 128 1 2 14 3 1065353216 0 0 50 3 0 1 0 0 0 0 0 1 1 1 1\n'
            b'slot 0 1 0 1 5\nslot 1 0 0 1 5\nslot 2 0 0 1 5\n' + OVERRIDES)
BUILD = dict(schema='classic-build-v1', engine_revision='1' * 40, aoc_revision='2' * 40,
             host_sha256=sha(b'host'), module_sha256=sha(b'module'), data_sha256=sha(b'data'),
             overrides_sha256=sha(OVERRIDES))
SHIFTS = b''.join(f'0 drain 0 {n} {sha(line)}\n'.encode() for n, line in enumerate((b'shift 1\n', b'shift 0\n')))


class ObserverTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        out = Path(tmp.name)
        cls.binary = out / 'fixture'
        source = (GAME / 'Empire Earth/EETestFixture.cpp').read_text()
        start = source.index('// TEST ONLY: EE_TEST_SYNC_INTERVAL=')
        functions = source[start:source.index('// One line of the replay', start)]
        source = (GAME / 'Communications/EEMessage.cpp').read_text()
        for op in ('Enter', 'Exit'):
            start = source.index(f'void EEM{op}ShiftMode::Execute()')
            functions += source[start:source.index('\n}', start) + 2] + '\n'
        (out / 'handlers.inc').write_text(functions)
        flags = []
        if os.environ.get('SYNC_TEST_SANITIZE') == '1':
            flags = ['-fsanitize=address,undefined', '-fno-sanitize-recover=all']
        subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-pthread', *flags,
                        '-I', ROOT / 'include', '-I', GAME / 'Empire Earth', '-I', out,
                        HERE / 'sync_observer_fixture.cpp', '-o', cls.binary], check=True, timeout=60)

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        (self.root / 'build.json').write_text(json.dumps(BUILD))
        (self.root / 'settings').write_bytes(SETTINGS)
        for name in ('host', 'module', 'data'):
            (self.root / name).write_bytes(name.encode())
        self.expected = sha(observer.effective(BUILD, SETTINGS, 20))

    def record(self, name, mode='idle', side='A', inputs=b'', **changes):
        out = self.root / name
        out.mkdir()
        log = out / 'sync.log'
        plan = dict(schema='classic-sync-v1', pair='fixture', side=side, mode='classic',
                    engine_revision=BUILD['engine_revision'], aoc_revision=BUILD['aoc_revision'],
                    checksum_flags='0x7f', map='Continental', seed=106, ai_players=2, pt_rate=20, start='fresh',
                    first_pt=0, last_pt=3, manifest_sha256=self.expected, inputs_sha256=sha(inputs),
                    input_kind='commands' if inputs else 'verified-empty')
        plan.update(changes)
        (out / 'plan').write_text(json.dumps(plan))
        (out / 'schedule').write_bytes(inputs)
        result = command('prepare', log, '--fixed', '--observe', '--plan', out / 'plan')
        self.assertEqual(result.returncode, 0, result.stderr)
        env = {k: v for k, v in os.environ.items() if not k.startswith('EE_')}
        env.update(EE_TEST_SYNC=str(log), EE_TEST_SYNC_INTERVAL=result.stdout.strip())
        if mode != 'disabled':
            env['EE_TEST_SYNC_OBSERVE'] = '1'
        if mode == 'replay':
            env['EE_TEST_REPLAY'] = 'synthetic'
        run = subprocess.run([self.binary, mode], env=env, capture_output=True, check=True, timeout=10)
        (out / 'game.log').write_bytes(b'TEST lockstep on\nTEST seed pin: 0 -> 106\n' + run.stderr)
        (out / 'summary.json').write_text(json.dumps(dict(exercise='ai-game', result='PASS',
                                                         exe=str(self.root / 'host'), final=dict(ticks=18 if mode == 'opening' else 5))))
        return out

    def close(self, out, expected=2, observe=True):
        log = out / 'sync.log'
        result = command('close', log, '--fixed', '--plan', out / 'plan', '--inputs', out / 'schedule',
                         '--host', self.root / 'host', '--module', self.root / 'module',
                         '--data-record', self.root / 'data',
                         '--manifest', self.root / 'build.json', '--verified-closed', *(['--observe'] if observe else []))
        self.assertEqual(result.returncode, expected, result.stderr)
        self.assertNotIn(str(out), result.stderr)
        self.assertNotIn('Traceback', result.stderr)
        self.assertEqual(sidecar(log).exists(), expected == 0)
        return log

    def test_designed_empty_pair_and_enabled_disabled_rows(self):
        result = subprocess.run([sys.executable, '-IB', observer.__file__, '--build', self.root / 'build.json',
                                 '--settings', self.root / 'settings', '--rate', '20'], check=True,
                                capture_output=True, text=True, timeout=10)
        self.assertEqual(result.stdout.strip(), self.expected)
        left = self.close(self.record('left'), 0)
        right = self.close(self.record('right', side='B'), 0)
        self.assertEqual(invoke(left, right, '--expected', '0', '3').returncode, 0)
        self.assertEqual(sha((left.parent / 'effective.json').read_bytes()), self.expected)
        self.assertTrue((left.parent / 'sync.log.observed').read_bytes().endswith(b'0 0\n1 0\n2 0\n3 0\n'))
        disabled = self.close(self.record('disabled', 'disabled'))
        self.assertEqual(disabled.read_bytes(), left.read_bytes())

    def test_proposed_trial_bounds(self):
        left = self.close(self.record('left', 'opening', last_pt=15), 0)
        right = self.close(self.record('right', 'opening', side='B', last_pt=15), 0)
        self.assertEqual(len(left.read_bytes().splitlines()), 16)
        self.assertEqual(invoke(left, right, '--expected', '0', '15').returncode, 0)
        self.assertEqual(invoke(left, right, '--expected', '0', '16').returncode, 2)

    def test_ordered_commits_and_mismatches(self):
        self.close(self.record('shift', 'shift', inputs=SHIFTS), 0)
        self.close(self.record('extra', 'shift'))
        self.close(self.record('missing', inputs=SHIFTS))
        self.close(self.record('different', 'shift', inputs=SHIFTS.replace(b'drain', b'between')))

    def test_native_rejections(self):
        for mode in ('seed', 'disconnected', 'load', 'override', 'slot', 'mod', 'missing', 'skipped', 'twice',
                     'immediate', 'replay', 'rate', 'speed'):
            with self.subTest(mode=mode):
                out = self.record(mode, mode)
                self.assertFalse((out / 'sync.log.execution').exists())
                self.assertIn(b'observer rejected', (out / 'game.log').read_bytes())
                self.close(out)

    def test_changed_evidence_and_no_downgrade(self):
        self.close(self.record('rules', 'rules'))
        self.close(self.record('map', map='Planets Small'))
        self.close(self.record('downgrade'), observe=False)
        self.close(self.record('pin', engine_revision='3' * 40))
        for i, update in enumerate([dict(data_sha256=sha(b'other')), dict(module_sha256=sha(b'')),
                                    dict(overrides_sha256=sha(b'else')), dict(engine_revision=None)]):
            (self.root / 'build.json').write_text(json.dumps(dict(BUILD, **update)))
            self.close(self.record(str(i)))

    def test_corrupt_raw_observations(self):
        out = self.record('corrupt')
        raw = (out / 'sync.log.execution').read_bytes()
        binding = (out / 'sync.log.prepared').read_bytes()
        for bad in (raw[:-1], raw + b'pt 4\n', raw.replace(b'pt 2', b'pt 3'), raw.replace(binding, b'stale'),
                    raw.replace(b'pt 2\n', b''), raw.replace(b'turn 20 3', b'turn 21 3'),
                    raw.replace(b'20 2 0', b'20 2 1'), raw.replace(b'20 2 0', b'20 1 0'),
                    raw.replace(b'map 7 106 1', b'map 7 106 0'), raw.replace(b'pt 1', b'shift 0\npt 1'),
                    raw.replace(b'slot 1', b'slot 2'), raw.replace(OVERRIDES, OVERRIDES * 2)):
            with self.assertRaises(ValueError):
                observer.decode(bad, binding, BUILD, 0, 3)
        (out / 'sync.log.execution').write_bytes(raw[:-1])
        self.close(out)

    def test_independent_artifacts_and_host_identity(self):
        for name in ('host', 'module', 'data'):
            path = self.root / name
            out = self.record('bad-' + name)
            path.write_bytes(b'changed')
            self.close(out)
            path.write_bytes(name.encode())
        out = self.record('wrong-host')
        summary = out / 'summary.json'
        info = json.loads(summary.read_bytes())
        info['exe'] = str(self.root / 'module')
        summary.write_text(json.dumps(info))
        self.close(out)

    def test_no_overwrite(self):
        for name in ('effective.json', 'sync.log.observed'):
            out = self.record(name)
            (out / name).write_bytes(b'preserve')
            self.close(out)
            self.assertEqual((out / name).read_bytes(), b'preserve')


if __name__ == '__main__':
    unittest.main()
