"""Exercise the test writer against stub physics and close synthetic POSIX captures offline."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from test_sync_capture import BOUNDS, command, invoke, sha, sidecar


# Compile the actual writer in isolation. No game binary, game objects or data are linked.
FIXTURE = HERE.parents[2] / 'src/Empire Earth/Empire Earth/EETestFixture.cpp'
STUB = r'''
#include <stdint.h>
#define EE_SYNC_TEST(...) ((void)0)
#include <stdio.h>
#include <stdlib.h>
static int saves, checks;
void EETestFixturePinnedSave() { ++saves; }
struct RTSUnit;
struct Node { RTSUnit* mNext; };
struct RTSUnit { Node* mTileNode; };
struct Map { unsigned long mChecksumCursor; unsigned long ComputeChecksum() { return 1; } };
struct { struct { RTSUnit* mFirst; } mUnits; Map* mMap; } gWorld = {};
struct EEPhysics {
    unsigned long mNumTicksDone, mCurrentTick;
    struct { unsigned long GetSeed() { return 1; } } mRandom;
    unsigned long GetOutOfSynchChecksum(bool, unsigned long) { ++checks; return 3; }
} phys = {}, *gPhysics = &phys;
struct NESynchronousServer {
    bool IsServer() { return false; }
    unsigned long GetCurrentPhysicsTick() { return 0; }
};
NESynchronousServer* gCommunications = nullptr;
long gU531CF0 = 0;
unsigned long gContinentManagerChecksum = 4;
int stubFlush(FILE* file) {
    if (file != stderr && getenv("EE_FAIL_FLUSH")) return EOF;
    return fflush(file);
}
int stubClose(FILE* file) {
    int result = fclose(file);
    return getenv("EE_FAIL_CLOSE") ? EOF : result;
}
#define fflush stubFlush
#define fclose stubClose
'''
DRIVER = r'''
int main(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        phys.mNumTicksDone = strtoul(argv[i], nullptr, 10);
        phys.mCurrentTick = phys.mNumTicksDone + 1;
        if (phys.mNumTicksDone == 11 && getenv("EE_DIFFER")) ++gContinentManagerChecksum;
        EETestFixtureTick();
    }
    printf("%d %d\n", saves, checks);
}
'''
PINS = b'TEST lockstep on\nTEST seed pin: -1 -> 106\n'
MOVE = f'11 drain 1 0 {sha(b"move 4 8")}\n'.encode()
FRAMES = b'10 0\n11 1\n' + MOVE + b'12 0\n'


class IntervalTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tmp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        cls.writer = Path(tmp.name) / 'writer'
        source = FIXTURE.read_text()
        begin = source.index('// TEST ONLY: EE_TEST_SYNC_INTERVAL=')
        end = source.index('// One line of the replay', begin)
        subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-x', 'c++', '-', '-o', cls.writer],
                       input=STUB + source[begin:end] + DRIVER, text=True, check=True, timeout=60)

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def emit(self, log, interval='10:12', ticks=range(10, 15), **options):
        env = {k: v for k, v in os.environ.items() if not k.startswith('EE_')}
        if interval is not None:
            env['EE_TEST_SYNC_INTERVAL'] = interval
        env.update(EE_TEST_SYNC=str(log), **options)
        return subprocess.run([self.writer, *map(str, ticks)], env=env, check=True,
                              capture_output=True, timeout=10)

    def test_exact_bytes_stop_at_last_but_keep_pinned_save(self):
        legacy = self.root / 'legacy'
        self.assertEqual(self.emit(legacy, None).stdout, b'5 5\n')
        bounded = self.root / 'bounded'
        bounded.touch()
        result = self.emit(bounded)
        self.assertEqual(result.stdout, b'5 3\n')
        self.assertEqual(bounded.read_bytes(), b''.join(legacy.read_bytes().splitlines(True)[:3]))
        self.assertTrue(result.stderr.endswith(b'TEST sync interval complete 10:12\n'))
        zero = self.root / 'zero'
        zero.touch()
        self.assertEqual(self.emit(zero, '0:0', [0, 1]).stdout, b'2 1\n')
        self.assertEqual(len(zero.read_bytes().splitlines()), 1)

    def test_invalid_range_or_output_never_truncates(self):
        log = self.root / 'sync.log'
        self.assertIn(b'failed', self.emit(log).stderr)
        self.assertFalse(log.exists())
        log.write_bytes(b'keep')
        self.assertIn(b'failed', self.emit(log).stderr)
        self.assertEqual(log.read_bytes(), b'keep')
        log.write_bytes(b'')
        for interval in ('', ':12', '10:', '10:9', '+10:12', '10:12x', f'10:{2**64 + 12}'):
            self.assertIn(b'failed', self.emit(log, interval).stderr)
        for option in ('EE_TEST_SYNC_FLAGS', 'EE_TEST_SYNC_DUMP'):
            self.assertIn(b'failed', self.emit(log, **{option: '10'}).stderr)
        self.assertEqual(log.read_bytes(), b'')

    def test_failed_flush_or_close_never_issues_completion(self):
        for option in ('EE_FAIL_FLUSH', 'EE_FAIL_CLOSE'):
            log = self.root / option
            log.touch()
            result = self.emit(log, **{option: '1'})
            self.assertIn(b'failed', result.stderr)
            self.assertNotIn(b'complete', result.stderr)

    def test_bad_start_or_gap_is_terminal(self):
        for i, (ticks, rows) in enumerate([([9, 10, 11, 12], 0), ([11, 12], 0), ([10, 12, 11, 12], 1),
                                           ([10, 10, 11, 12], 1), ([10, 11, 9, 12], 2), ([10, 11], 2)]):
            log = self.root / str(i)
            log.touch()
            result = self.emit(log, ticks=ticks)
            self.assertNotIn(b'complete', result.stderr)
            self.assertEqual(len(log.read_bytes().splitlines()), rows)
            self.assertEqual(result.stdout, f'{len(ticks)} {rows}\n'.encode())

    def run_fixture(self, name, *, side='A', empty=False, settings=None, **options):
        out = self.root / name
        out.mkdir()
        log = out / 'sync.log'
        facts = dict(mode='classic', engine_revision='1' * 40, aoc_revision='2' * 40, map='Continental',
                     pt_rate=20, seed=106, ai_players=2, checksum_flags='0x7f', start='fresh')
        actual = dict(facts, schema='classic-effective-v1', build_sha256=sha(b'build'),
                      data_sha256=sha(b'data'), settings_sha256=sha(b'settings'))
        actual.update(settings or {})
        manifest = json.dumps(actual, sort_keys=True).encode()
        inputs = b'' if empty else MOVE
        (out / 'inputs').write_bytes(inputs)
        plan = dict(facts, schema='classic-sync-v1', pair='fixture', side=side, first_pt=10, last_pt=12,
                    input_kind='verified-empty' if empty else 'commands',
                    inputs_sha256=sha(inputs), manifest_sha256=sha(manifest))
        (out / 'plan').write_text(json.dumps(plan))
        prepared = command('prepare', log, '--plan', out / 'plan', '--fixed')
        self.assertEqual(prepared.returncode, 0, prepared.stderr)
        self.assertEqual(prepared.stdout, '10:12\n')
        receipt = self.emit(log, prepared.stdout.strip(), **options).stderr
        (out / 'game.log').write_bytes(PINS + receipt)
        (out / 'summary.json').write_text(json.dumps(dict(result='PASS', exercise='ai-game', final=dict(ticks=14))))
        (out / 'effective.json').write_bytes(manifest)
        binding = (out / 'sync.log.prepared').read_bytes()
        header = b'classic-applied-v1 ' + binding + b' ' + sha(manifest).encode() + b'\n'
        (out / 'sync.log.observed').write_bytes(header + (b'10 0\n11 0\n12 0\n' if empty else FRAMES))
        return out

    def close(self, out, expected=2, fixed=True):
        log = out / 'sync.log'
        result = command('close', log, '--plan', out / 'plan', '--manifest', out / 'effective.json',
                         '--inputs', out / 'inputs', '--verified-closed', *(['--fixed'] if fixed else []))
        self.assertEqual(result.returncode, expected, result.stderr)
        self.assertEqual(sidecar(log).exists(), expected == 0)
        self.assertNotIn(str(out), result.stderr)
        self.assertNotIn('Traceback', result.stderr)
        return log

    def test_paired_and_explicit_empty(self):
        left = self.close(self.run_fixture('a'), 0)
        right = self.close(self.run_fixture('b', side='B'), 0)
        result = invoke(left, right, *BOUNDS)
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertEqual(invoke(left, right).returncode, 2)
        changed = self.close(self.run_fixture('other', side='B', EE_DIFFER='1'), 0)
        result = invoke(left, changed, *BOUNDS)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn('PT 11', result.stdout)
        self.close(self.run_fixture('idle', empty=True), 0)

    def test_fixed_plan_requires_predeclared_bounds_and_fresh_start(self):
        base = self.run_fixture('base')
        plan = json.loads((base / 'plan').read_bytes())
        for key in ('first_pt', 'last_pt', 'start', 'ai_players'):
            changed = dict(plan)
            if key == 'start':
                changed[key] = sha(b'save')
            elif key == 'ai_players':
                changed[key] = 8
            else:
                del changed[key]
            path = self.root / 'plan'
            path.write_text(json.dumps(changed))
            log = self.root / 'sync.log'
            self.assertEqual(command('prepare', log, '--plan', path, '--fixed').returncode, 2)
            self.assertFalse(log.exists())

    def test_no_downgrade_or_retrofit(self):
        out = self.run_fixture('mode')
        self.close(out, fixed=False)
        self.close(out)
        for name in ('game.log', 'summary.json', 'effective.json', 'sync.log.observed'):
            fresh = self.root / name
            fresh.mkdir()
            (fresh / name).touch()
            self.assertEqual(command('prepare', fresh / 'sync.log', '--plan', out / 'plan', '--fixed').returncode, 2)
            self.assertFalse((fresh / 'sync.log').exists())
            run = self.run_fixture('missing-' + name, empty=True)
            (run / name).unlink()
            self.close(run)

    def test_each_pt_requires_independent_evidence(self):
        for i, bad in enumerate((FRAMES[:-1], FRAMES[5:], FRAMES + b'13 0\n', FRAMES.replace(b'11 1', b'11 0'),
                                 FRAMES.replace(b'1 0 ', b'1 1 '), FRAMES.replace(b'drain', b'between'),
                                 FRAMES.replace(MOVE, b''), FRAMES.replace(b'11 drain', b'12 drain'))):
            out = self.run_fixture(str(i))
            obs = out / 'sync.log.observed'
            obs.write_bytes(obs.read_bytes().replace(FRAMES, bad))
            self.close(out)
        idle = self.run_fixture('idle', empty=True)
        obs = idle / 'sync.log.observed'
        obs.write_bytes(obs.read_bytes().replace(b'11 0\n', b''))
        self.close(idle)
        stale = self.run_fixture('stale')
        (stale / 'sync.log.observed').write_bytes((out / 'sync.log.observed').read_bytes().split(b'\n')[0]
                                                  + b'\n' + FRAMES)
        self.close(stale)

    def test_effective_facts_required_even_if_digest_matches(self):
        for i, overrides in enumerate((dict(seed=107), dict(pt_rate=True), dict(map='Other'),
                                       dict(schema='classic-sync-v1'), dict(data_sha256=None), dict(extra=1),
                                       dict(settings_sha256=sha(b'')), dict(build_sha256='unknown'))):
            self.close(self.run_fixture(str(i), settings=overrides))

    def test_bad_receipts_or_extra_rows(self):
        for i, (name, replace) in enumerate([
            ('game.log', lambda data: PINS),
            ('game.log', lambda data: data + b'TEST replay late: synthetic\n'),
            ('game.log', lambda data: data + b'TEST sync interval complete 10:12\n'),
            ('game.log', lambda data: data.replace(b'complete', b'failed')),
            ('game.log', lambda data: data.replace(b'10:12', b'10:13')),
            ('game.log', lambda data: data.replace(b'106', b'107')),
            ('game.log', lambda data: data.replace(b'lockstep on', b'lockstep off')),
            ('summary.json', lambda data: data.replace(b'PASS', b'FAIL')),
            ('summary.json', lambda data: data.replace(b'14', b'11')),
            ('sync.log', lambda data: data + b'13 14 00000001 0 00000003 00000004 0 0\n'),
        ]):
            out = self.run_fixture(str(i))
            path = out / name
            bad = replace(path.read_bytes())
            path.write_bytes(bad)
            self.close(out)
            self.assertEqual(path.read_bytes(), bad)


if __name__ == '__main__':
    unittest.main()
