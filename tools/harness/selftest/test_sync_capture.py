"""Synthetic capture-close tests, including integration with the unmodified preflight CLI."""
from concurrent.futures import ThreadPoolExecutor
import gzip
import hashlib
import json
from pathlib import Path
import stat
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / 'differential')]
import sync_capture as capture
from test_sync_preflight import BOUNDS, CLEAN, DIFFERENT, GAPPED, TIMING, invoke, row, sidecar


HELPER = Path(capture.__file__)
MANIFEST = b'{"mode":"classic","map":"Continental","seed":106,"test":"synthetic"}\n'
INPUTS = b'10 before 1 0 move 4 8\n'


def sha(data):
    return hashlib.sha256(data).hexdigest()


def command(*args):
    return subprocess.run([sys.executable, '-IB', HELPER, *args], capture_output=True, text=True, timeout=10)


class CaptureTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.plan = self.root / 'plan.json'
        self.manifest = self.root / 'manifest'
        self.inputs = self.root / 'inputs'
        self.manifest.write_bytes(MANIFEST)
        self.inputs.write_bytes(INPUTS)
        self.facts = dict(schema='classic-sync-v1', pair='fixture', side='A', mode='classic',
                          engine_revision='1' * 40, aoc_revision='2' * 40, map='Continental',
                          pt_rate=20, seed=106, ai_players=2, checksum_flags='0x7f', start='fresh',
                          manifest_sha256=sha(MANIFEST), inputs_sha256=sha(INPUTS),
                          first_pt=10, last_pt=12, input_kind='commands')
        self.write_plan()
        self.log = self.root / 'sync.log'

    def write_plan(self, **updates):
        self.plan.write_text(json.dumps(dict(self.facts, **updates)), encoding='utf-8')

    def prepare(self, log, code=0):
        result = command('prepare', log, '--plan', self.plan)
        self.assertEqual(result.returncode, code, result.stderr)
        if code == 0:
            self.assertEqual(log.read_bytes(), b'')
            self.assertEqual(stat.S_IMODE(log.stat().st_mode), 0o600)
            self.assertFalse(sidecar(log).exists())

    def write_log(self, log, data=CLEAN):
        self.prepare(log)
        log.write_bytes(data)

    def close_args(self, log):
        return ('close', log, '--plan', self.plan, '--manifest', self.manifest, '--inputs', self.inputs,
                '--verified-closed')

    def close(self, log, code=0):
        result = command(*self.close_args(log))
        self.assertEqual(result.returncode, code, result.stderr)
        for private in (str(self.root), sha(INPUTS), sha(MANIFEST), 'Traceback'):
            self.assertNotIn(private, result.stdout + result.stderr)
        if code == 0:
            self.assertEqual(stat.S_IMODE(sidecar(log).stat().st_mode), 0o600)
            return json.loads(sidecar(log).read_text())
        self.assertFalse(sidecar(log).exists())
        return result.stderr

    def test_exact_bytes_and_preflight(self):
        self.write_log(self.log)
        data = self.close(self.log)
        expected = {k: v for k, v in self.facts.items() if k not in ('input_kind', 'first_pt', 'last_pt')}
        self.assertEqual(data, dict(expected, log_sha256=sha(CLEAN)))
        for name, rows, code in [('timing', TIMING, 0), ('changed', DIFFERENT, 1)]:
            with self.subTest(name=name):
                other = self.root / (name + '.log.gz')
                self.write_plan(side='B')
                raw = rows.replace(b'\n', b'\r\n')
                self.write_log(other, gzip.compress(raw))
                self.assertEqual(self.close(other)['log_sha256'], sha(raw))
                result = invoke(self.log, other, *BOUNDS)
                self.assertEqual(result.returncode, code, result.stdout)
                self.assertEqual(invoke(self.log, other).returncode, 2)
        self.log.write_bytes(DIFFERENT)
        result = invoke(self.log, other, *BOUNDS)
        self.assertEqual(result.returncode, 2)
        self.assertIn('log_sha256 mismatch', result.stdout)

    def test_no_input_requires_positive_provenance(self):
        self.write_plan(inputs_sha256=sha(b''))
        self.prepare(self.log, 2)
        self.write_plan(input_kind='verified-empty')
        self.prepare(self.log, 2)
        self.write_plan(input_kind='verified-empty', inputs_sha256=sha(b''))
        self.inputs.write_bytes(b'')
        self.write_log(self.log)
        self.assertEqual(self.close(self.log)['inputs_sha256'], sha(b''))

    def test_malformed_or_incomplete_plan(self):
        for raw in (b'[]', b'{', b'\xff', b' ' * 17000, self.plan.read_bytes()[:-1] + b',"seed":106}'):
            self.plan.write_bytes(raw)
            self.prepare(self.log, 2)
        for updates in [dict(log_sha256=sha(CLEAN)), dict(unknown='x'), dict(mode='modded'),
                        dict(first_pt=True), dict(last_pt=9), dict(pt_rate=0), dict(ai_players=False),
                        dict(engine_revision='unknown'), dict(checksum_flags='0xffff'), dict(input_kind='unknown'),
                        dict(manifest_sha256=sha(b'')), dict(manifest_sha256=sha(INPUTS))]:
            with self.subTest(field=next(iter(updates))):
                self.write_plan(**updates)
                self.prepare(self.log, 2)
        for missing in self.facts:
            with self.subTest(missing=missing):
                self.plan.write_text(json.dumps({k: v for k, v in self.facts.items() if k != missing}))
                self.prepare(self.log, 2)
        self.assertFalse(self.log.exists())

    def test_cannot_enroll_existing_or_unreserved_log(self):
        self.log.write_bytes(CLEAN)
        self.prepare(self.log, 2)
        self.close(self.log, 2)
        self.assertEqual(self.log.read_bytes(), CLEAN)

    def test_plan_change_consumes_attempt(self):
        self.write_log(self.log)
        self.write_plan(last_pt=11)
        self.assertIn('reservation', self.close(self.log, 2))
        self.write_plan()
        self.assertIn('already attempted', self.close(self.log, 2))

    def test_requires_closed_confirmation(self):
        self.write_log(self.log)
        result = command(*self.close_args(self.log)[:-1])
        self.assertEqual(result.returncode, 2)
        self.assertIn('--verified-closed', result.stderr)
        self.assertFalse(sidecar(self.log).exists())

    def test_missing_changed_or_blank_evidence(self):
        for source in (self.manifest, self.inputs):
            original = source.read_bytes()
            for n, data in enumerate((None, b'changed', b'   \n')):
                with self.subTest(source=source.name, n=n):
                    log = self.root / f'{source.name}-{n}.log'
                    self.write_log(log)
                    if data is None:
                        source.unlink()
                    else:
                        source.write_bytes(data)
                    self.close(log, 2)
                    source.write_bytes(original)

    def test_replacement_links_and_aliases(self):
        for name in ('replaced', 'symlink', 'hardlink', 'alias'):
            with self.subTest(case=name):
                log = self.root / name
                self.write_log(log)
                if name == 'replaced':
                    log.rename(self.root / 'old')
                    log.write_bytes(CLEAN)
                elif name == 'symlink':
                    log.unlink()
                    log.symlink_to(self.root / 'old')
                elif name == 'hardlink':
                    (self.root / 'second').hardlink_to(log)
                else:
                    self.inputs = self.manifest
                self.close(log, 2)

    def test_rejects_broken_coverage(self):
        for i, data in enumerate((b'', CLEAN[:-1], GAPPED, CLEAN + row(13), row(10) + row(11),
                                  row(11) + row(12), row(10) + CLEAN, CLEAN + row(9), b'bad\n' + CLEAN)):
            with self.subTest(i=i):
                log = self.root / str(i)
                self.write_log(log, data)
                self.close(log, 2)
                self.assertEqual(log.read_bytes(), data)

    def test_gzip_failure_paths(self):
        encoded = gzip.compress(CLEAN)
        corrupt = bytearray(encoded)
        corrupt[-8] ^= 1
        for i, data in enumerate((encoded[:-4], corrupt, CLEAN)):
            log = self.root / f'{i}.gz'
            self.write_log(log, data)
            self.close(log, 2)

    def test_no_overwrite_even_after_removal(self):
        self.write_log(self.log)
        target = sidecar(self.log)
        target.write_bytes(b'keep')
        self.assertEqual(command(*self.close_args(self.log)).returncode, 2)
        self.assertEqual(target.read_bytes(), b'keep')
        target.unlink()
        self.close(self.log, 2)
        fresh = self.root / 'fresh.log'
        self.write_log(fresh)
        self.close(fresh)
        sidecar(fresh).unlink()
        self.close(fresh, 2)

    def test_missing_log_and_changed_reservation(self):
        self.prepare(self.log)
        self.log.unlink()
        self.close(self.log, 2)
        fresh = self.root / 'fresh.log'
        self.write_log(fresh)
        Path(str(fresh) + '.prepared').write_bytes(b'changed')
        self.close(fresh, 2)

    def test_changes_during_read(self):
        self.write_log(self.log)
        with self.assertRaises(capture.Refused):
            with capture.stable_file(self.log, 'log') as file:
                file.read(1)
                self.log.write_bytes(CLEAN + row(13))

    def test_racing_closes(self):
        self.write_log(self.log)
        with ThreadPoolExecutor(max_workers=2) as pool:
            results = list(pool.map(lambda _: command(*self.close_args(self.log)), range(2)))
        self.assertEqual(sorted(r.returncode for r in results), [0, 2])
        self.assertEqual(json.loads(sidecar(self.log).read_text())['log_sha256'], sha(CLEAN))

    def test_publish_failure_and_late_changes(self):
        self.write_log(self.log)
        meta = dict(self.facts, log_sha256=sha(CLEAN))
        for key in ('first_pt', 'last_pt', 'input_kind'):
            del meta[key]
        snapshots = {p: capture.version(p.stat()) for p in [self.log, self.inputs]}
        target = sidecar(self.log)
        before = set(self.root.iterdir())
        with patch.object(capture.os, 'fsync', side_effect=OSError):
            with self.assertRaises(OSError):
                capture.publish(target, meta, snapshots)
        self.assertEqual(set(self.root.iterdir()), before)
        target.write_bytes(b'keep')
        with self.assertRaises(FileExistsError):
            capture.publish(target, meta, snapshots)
        self.assertEqual(target.read_bytes(), b'keep')
        target.unlink()
        self.inputs.write_bytes(b'late change')
        with self.assertRaises(capture.Refused):
            capture.publish(target, meta, snapshots)
        snapshots[self.inputs] = capture.version(self.inputs.stat())
        self.log.write_bytes(CLEAN + row(13))
        with self.assertRaises(capture.Refused):
            capture.publish(target, meta, snapshots)
        self.assertEqual(set(self.root.iterdir()), before)


if __name__ == '__main__':
    unittest.main()
