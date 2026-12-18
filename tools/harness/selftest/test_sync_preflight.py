"""Offline synthetic EE_TEST_SYNC fixtures. Run directly, or use --demo for three CLI examples."""
import gzip
import hashlib
import json
from pathlib import Path
import random
import subprocess
import sys
import tempfile
import unittest


CHECKER = Path(__file__).resolve().parents[1] / 'differential' / 'sync_preflight.py'
BOUNDS = ('--expected', '10', '12')


def row(pt, *, seed=1, checksum=3, inputs=0, lead=0):
    return f'{pt} {pt + 1} {seed:08x} 2 {checksum:08x} 00000004 {inputs} {lead}\n'.encode()


CLEAN = row(10) + row(11) + row(12)
TIMING = row(10, inputs=2, lead=-1) + row(11) + row(12)
DIFFERENT = row(10) + row(11, seed=23, checksum=7) + row(12, seed=33)
GAPPED = row(10) + row(12, seed=33)


def sidecar(path):
    return Path(str(path) + '.json')


def fixture(root, side, data=CLEAN, compressed=False, **updates):
    path = root / (side + ('.log.gz' if compressed else '.log'))
    path.write_bytes(gzip.compress(data) if compressed else data)
    meta = dict(schema='classic-sync-v1', pair='synthetic', side=side, mode='classic',
                engine_revision='1' * 40, aoc_revision='2' * 40, manifest_sha256='3' * 64,
                map='Continental', seed=106, pt_rate=20, ai_players=2, start='fresh',
                inputs_sha256=hashlib.sha256(b'').hexdigest(), checksum_flags='0x7f',
                log_sha256=hashlib.sha256(data).hexdigest())
    meta.update(updates)
    sidecar(path).write_text(json.dumps(meta), encoding='utf-8')
    return path


def invoke(a, b, *options):
    return subprocess.run([sys.executable, '-IB', CHECKER, a, b, *options], text=True,
                          capture_output=True, timeout=10)


def demo():
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        a = fixture(root, 'A')
        for code, data in enumerate((TIMING, DIFFERENT, GAPPED)):
            result = invoke(a, fixture(root, 'B', data), *BOUNDS)
            print(result.stdout, end='')
            print(f'Exit {result.returncode}\n')
            if result.returncode != code:
                raise SystemExit('unexpected demo result')


class PreflightTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.left = fixture(self.root, 'A')
        self.right = fixture(self.root, 'B')

    def check(self, code, *messages, options=BOUNDS):
        result = invoke(self.left, self.right, *options)
        self.assertEqual(result.stderr, '')
        self.assertEqual(result.returncode, code, result.stdout)
        self.assertEqual(result.stdout.splitlines()[-1], ('MATCH', 'DIFFERENT', 'INCONCLUSIVE')[code])
        self.assertIn('LAN stability and full state equality remain unverified', result.stdout)
        self.assertNotIn(str(self.root), result.stdout)
        for message in messages:
            self.assertIn(message, result.stdout)
        return result.stdout

    def test_timing_is_separate(self):
        fixture(self.root, 'B', TIMING)
        self.check(0, 'Coverage: complete', 'Metadata: compatible', 'Common PTs 3',
                   'simulation difference: none observed', 'excluded from verdict: PT 10 (inputs, lead)')

    def test_earliest_all_differing_fields(self):
        fixture(self.root, 'B', DIFFERENT)
        self.check(1, 'Coverage: complete', 'before difference or end: PT 10',
                   'simulation difference: PT 11 (seed, checksum)')
        fixture(self.root, 'B', CLEAN.replace(b'10 11 00000001 2 00000003 00000004',
                                             b'10 12 00000001 3 00000003 00000005'))
        self.check(1, 'PT 10 (current_tick, units, continents)')

    def test_gzip_crlf_and_numeric_hex(self):
        fixture(self.root, 'A', CLEAN.replace(b'00000001', b'abcdef01'))
        data = CLEAN.replace(b'00000001', b'ABCDEF01').replace(b'\n', b'\r\n')
        self.right = fixture(self.root, 'B', data, compressed=True)
        self.check(0)
        self.right.write_bytes(self.right.read_bytes()[:-4])
        self.check(2, 'corrupt')

    def test_gap_preserves_later_difference(self):
        fixture(self.root, 'B', GAPPED)
        self.check(2, 'right gap at PT 11..11', 'Common PTs 2, left only 1, right only 0',
                   'simulation difference: PT 12 (seed)')

    def test_same_gap_and_missing_edges(self):
        for data, error in [(row(10) + row(12), 'gap'), (row(11) + row(12), 'endpoints'),
                            (row(10) + row(11), 'endpoints')]:
            with self.subTest(error=error):
                for side in 'AB':
                    fixture(self.root, side, data)
                self.check(2, 'left ' + error, 'right ' + error, 'simulation difference: none observed')

    def test_shifted_or_disjoint_ranges(self):
        fixture(self.root, 'B', row(11) + row(12) + row(13))
        self.check(2, 'different endpoints', 'Common PTs 2, left only 1, right only 1',
                   'simulation difference: none observed')
        fixture(self.root, 'B', row(20) + row(21))
        self.check(2, 'insufficient common coverage', 'no shared samples')

    def test_bounds_and_minimum(self):
        self.check(2, 'missing --expected', options=())
        self.check(2, 'insufficient common coverage', options=(*BOUNDS, '--min-common', '4'))
        self.check(2, 'endpoints', options=('--expected', '11', '12'))
        for side in 'AB':
            fixture(self.root, side, row(10))
        self.check(2, 'insufficient common coverage', options=('--expected', '10', '10'))
        for opts in [('--expected', '2', '1'), ('--expected', '-1', '2'), ('--min-common', '0')]:
            result = invoke(self.left, self.right, *opts)
            self.assertEqual(result.returncode, 2)
            self.assertIn('error:', result.stderr)

    def test_earlier_difference_survives_bad_tail(self):
        fixture(self.root, 'B', DIFFERENT + row(13)[:-1])
        self.check(2, 'truncated row at line 4', 'PT 11 (seed, checksum)')

    def test_duplicate_and_decreasing(self):
        fixture(self.root, 'B', row(10) + row(10) + row(11) + row(12))
        self.check(2, 'duplicate PT at line 2')
        fixture(self.root, 'B', CLEAN + row(9))
        self.check(2, 'nonmonotonic PT at line 4')

    def test_malformed_rows(self):
        for bad in (b'\n', b'\xff\n', b'11 12\n', row(11).replace(b'00000001', b'bad0000z'),
                    row(11).replace(b'00000001', b'1'), row(11, lead=2**63), row(2**64),
                    row(11).replace(b' 2 ', b' -2 '), row(11)[:-1] + b' 00000000\n'):
            with self.subTest(bad=bad):
                fixture(self.root, 'B', row(10) + bad + row(12))
                self.check(2, 'malformed row at line 2', 'gap at PT 11..11')
        fixture(self.root, 'B', row(10) + b'x' * 1000 + b'\n' + row(12, seed=2))
        self.check(2, 'overlong', 'PT 12 (seed)', 'Metadata: compatible')

    def test_streaming_merge_against_keyed_samples(self):
        sys.path.insert(0, str(CHECKER.parent))
        try:
            from sync_preflight import Run, compare
        finally:
            sys.path.pop(0)

        def log(side, rows):
            data = b''.join(row(pt, seed=seed, lead=lead) for pt, (seed, lead) in rows.items())
            return Run(fixture(self.root, side, data))

        rng = random.Random(106)
        for _ in range(500):
            ticks = range(rng.randrange(65))
            a, b = ({pt: (rng.randrange(3), rng.randrange(2)) for pt in ticks if rng.random() > 0.25}
                    for _ in range(2))
            shared = sorted(a.keys() & b.keys())
            mismatch = next((pt for pt in shared if a[pt][0] != b[pt][0]), None)
            timing = next((pt for pt in shared if a[pt][1] != b[pt][1]), None)
            last = max((pt for pt in shared if mismatch is None or pt < mismatch), default=None)
            self.assertEqual(compare(log('A', a), log('B', b)), (
                len(shared),
                None if mismatch is None else f'PT {mismatch} (seed)',
                None if timing is None else f'PT {timing} (lead)',
                last,
            ))

    def test_synthetic_incident_length(self):
        # Only the interval comes from the investigation. All values are generated here.
        start, end = 450034, 519244
        data = b''.join(row(pt) for pt in range(start, end))
        fixture(self.root, 'A', data + row(end))
        fixture(self.root, 'B', data + row(end, checksum=8))
        self.check(1, 'Common PTs 69211', 'before difference or end: PT 519243',
                   'simulation difference: PT 519244 (checksum)',
                   options=('--expected', str(start), str(end), '--min-common', '69211'))

    def test_missing_empty_or_same_file(self):
        fixture(self.root, 'B', b'')
        self.check(2, 'right no valid rows')
        self.right.unlink()
        self.check(2, 'log missing')
        self.right = self.left
        self.check(2, 'same log file', 'same metadata side')

    def test_distinct_sides_required(self):
        sidecar(self.right).write_bytes(sidecar(self.left).read_bytes())
        self.check(2, 'same metadata side')

    def test_metadata_required_and_bound(self):
        path = sidecar(self.right)
        path.unlink()
        self.check(2, 'metadata missing')
        for bad in (b'{', b'[]', b'{"side":"B","side":"A"}', b'\xff', b' ' * 17000):
            path.write_bytes(bad)
            self.check(2, 'invalid metadata JSON')
        path.write_text('{}')
        self.check(2, 'missing or invalid metadata field seed')
        fixture(self.root, 'B')
        self.right.write_bytes(DIFFERENT)
        self.check(2, 'log_sha256 mismatch', 'PT 11 (seed, checksum)')

    def test_invalid_metadata_and_redaction(self):
        for key, value in [('mode', 'modded'), ('schema', 'other'), ('pt_rate', 0),
                           ('seed', True), ('ai_players', 1.0), ('checksum_flags', '0xffff'),
                           ('start', 'unknown'), ('inputs_sha256', 'new'), ('side', 'other')]:
            with self.subTest(key=key):
                meta = json.loads(sidecar(fixture(self.root, 'B')).read_text())
                meta[key] = value
                sidecar(self.right).write_text(json.dumps(meta))
                self.check(2, 'missing or invalid metadata field ' + key)
        fixture(self.root, 'B', private_detail='do-not-print')
        report = self.check(2, 'unexpected metadata fields')
        self.assertNotIn('private_detail', report)
        self.assertNotIn('do-not-print', report)

    def test_incompatible_runs(self):
        for key, value in [('pair', 'different'), ('engine_revision', 'a' * 40), ('aoc_revision', 'b' * 40),
                           ('manifest_sha256', 'a' * 64), ('map', 'Planets Small'), ('seed', 107),
                           ('pt_rate', 30), ('ai_players', 4), ('start', '4' * 64), ('inputs_sha256', '5' * 64)]:
            with self.subTest(key=key):
                fixture(self.root, 'B', **{key: value})
                self.check(2, 'Coverage: complete', 'incompatible metadata field ' + key)


if __name__ == '__main__':
    if sys.argv[1:] == ['--demo']:
        demo()
    else:
        unittest.main()
