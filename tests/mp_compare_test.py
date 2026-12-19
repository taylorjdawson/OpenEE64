"""Synthetic, offline EE_TEST_SYNC fixtures. Requires no game, data or machine-specific inputs."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools/harness'))
import mp_compare


def row(t, current=None, seed=0x1234abcd, units=37, checksum=0x80, continents=1, inputs=3, lead=0):
    # A whole CT may grant several physics ticks. This is the native writer's default order and radix.
    if current is None:
        current = (t // 15 + 1) * 15
    return f'{t} {current} {seed:08x} {units} {checksum:08x} {continents:08x} {inputs} {lead}\n'.encode()


def sequence(count, start=0, **changes):
    return b''.join(row(t, **changes) for t in range(start, start + count))


class Comparison(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.host, self.client = (Path(temp.name) / name for name in ('host', 'client'))

    def compare(self, expected, minimum=1, live=False):
        report = mp_compare.compare(self.host, self.client, minimum, live)
        self.assertEqual(expected, report['result'], report)
        self.assertEqual(report, json.loads(json.dumps(report)))
        return report

    def test_timing_and_batches(self):
        self.host.write_bytes(sequence(32, inputs=12, lead=-2))
        self.client.write_bytes(sequence(32).replace(b'\n', b'\r\n'))
        report = self.compare('PASS', 32)
        self.assertEqual(report['timing_differences'], {'inputs': 32, 'lead': 32})
        self.assertEqual(report['matched_ticks'], 32)
        self.assertIsNone(report['first_divergence'])
        self.compare('FAIL', 33)
        self.compare('PENDING', 33, True)
        for n in [0, -1, None, 1.5, True]:
            self.compare('FAIL', n)

    def test_first_difference_and_context(self):
        self.host.write_bytes(sequence(9))
        self.client.write_bytes(sequence(3) + row(3, seed=4, checksum=5) + sequence(5, 4, units=6))
        result = self.compare('FAIL', 2)
        self.assertEqual((result['common_ticks'], result['matched_ticks']), (9, 3))
        first = result['first_divergence']
        self.assertEqual(first['tick'], 3)
        self.assertEqual(first['fields'], ['seed', 'checksum'])
        self.assertEqual([r['host']['ticks_done'] for r in first['context']], [1, 2, 3, 4, 5])
        self.assertEqual(first['context'][2]['client']['seed'], 4)
        for key in ('current_tick', 'seed', 'units', 'checksum', 'continents'):
            self.client.write_bytes(row(0, **{('current' if key == 'current_tick' else key): 21}))
            self.assertEqual(self.compare('FAIL', 20, True)['first_divergence']['fields'], [key])

    def test_gaps_and_starts(self):
        for data in (row(1), row(0) + row(2), row(0) * 2, sequence(3) + row(1),
                     row(0, current=2) + row(1, current=1)):
            with self.subTest(data=data):
                self.host.write_bytes(data)
                self.client.write_bytes(data)
                self.compare('FAIL')
                self.compare('FAIL', live=True)

    def test_no_silent_skips(self):
        self.host.write_bytes(sequence(2))
        for bad in (b'\n', b'\xff\n', b'private sample\n', b'0 1 2 3 4 5 6 7\n', row(1)[:-1] + b' 12345678\n',
                    b'0' * 400, row(1, units=-2), row(1, lead=1 << 63), row(1, units=1 << 64),
                    row(1, checksum=1 << 32), row(1).replace(b'1234abcd', b'1234abcg')):
            with self.subTest(bad=bad):
                self.client.write_bytes(row(0) + bad + row(1))
                result = self.compare('FAIL')
                self.assertEqual(result['problems']['client'], 'malformed')
                self.assertNotIn('private', json.dumps(result))
                self.compare('FAIL', live=True)

    def test_separate_files(self):
        self.compare('FAIL')
        self.compare('PENDING', live=True)
        self.host.write_bytes(sequence(2))
        self.compare('FAIL')
        self.compare('PENDING', live=True)
        os.link(self.host, self.client)
        self.assertEqual(self.compare('FAIL')['reason'], 'same_file')
        self.client.unlink()
        self.client.mkdir()
        self.compare('FAIL', live=True)

    def test_uneven_and_partial_tails(self):
        self.host.write_bytes(b'')
        self.client.write_bytes(b'')
        self.compare('FAIL')
        self.compare('PENDING', live=True)
        self.host.write_bytes(sequence(4))
        self.client.write_bytes(sequence(3))
        result = self.compare('PENDING', live=True)
        self.assertEqual((result['host_ticks'], result['client_ticks'], result['common_ticks']), (4, 3, 3))
        self.assertEqual(self.compare('FAIL')['reason'], 'unequal_tails')
        self.client.write_bytes(sequence(4)[:-1])
        self.compare('PENDING', live=True)
        self.compare('FAIL')
        self.client.write_bytes(sequence(4))
        self.compare('PASS', 4, True)
        self.compare('PASS', 4)
        with self.host.open('ab') as stream:
            stream.write(row(7))
        self.assertEqual(self.compare('FAIL', live=True)['problems']['host'], 'noncontiguous')

    def test_lost_unpaired_tail(self):
        self.host.write_bytes(sequence(3))
        self.client.write_bytes(sequence(2))
        self.compare('PENDING', live=True)
        self.host.write_bytes(sequence(2))
        self.assertEqual(self.compare('FAIL', live=True)['reason'], 'prefix_changed')

    def test_live_resume(self):
        self.host.write_bytes(sequence(6, inputs=7))
        self.client.write_bytes(sequence(6))
        self.compare('PASS', live=True)
        with self.host.open('ab') as a, self.client.open('ab') as b:
            a.write(row(6))
            b.write(row(6, units=99))
        with patch.object(mp_compare, '_parse', wraps=mp_compare._parse) as parse:
            result = self.compare('FAIL', live=True)
            self.assertEqual(parse.call_count, 2)
        self.assertEqual(result['timing_differences'], {'inputs': 6, 'lead': 0})
        self.assertEqual(result['first_divergence']['tick'], 6)
        self.assertEqual(len(result['first_divergence']['context']), 3)
        self.assertEqual(self.compare('FAIL'), result)

    def test_live_rewrite(self):
        self.host.write_bytes(sequence(4))
        self.client.write_bytes(sequence(4))
        self.compare('PASS', live=True)
        self.host.write_bytes(row(0, units=38) + sequence(3, 1))
        self.assertEqual(self.compare('FAIL', live=True)['reason'], 'prefix_changed')
        self.assertEqual(self.compare('FAIL')['first_divergence']['tick'], 0)
        self.client.write_bytes(sequence(1))
        self.assertEqual(self.compare('FAIL', live=True)['reason'], 'prefix_changed')

    def test_cli(self):
        self.host.write_bytes(sequence(1))
        args = [sys.executable, '-IB', mp_compare.__file__, self.host, self.client, '--min-ticks', '1']
        for options, code in [([], 1), (['--live'], 2), ([], 0)]:
            if code == 0:
                self.client.write_bytes(sequence(1))
            output = subprocess.run(args + options, capture_output=True)
            self.assertEqual(output.returncode, code)
            self.assertNotIn(str(self.host), output.stdout.decode())
            self.assertEqual(json.loads(output.stdout)['result'], ('PASS', 'FAIL', 'PENDING')[code])


if __name__ == '__main__':
    unittest.main()
