"""Check two classic EE_TEST_SYNC logs and their adjacent .json metadata offline.

Only the default eight-column format is supported. See docs/age-of-ai/SYNC_PREFLIGHT.md.
"""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import re
import zlib


FIELDS = ('current_tick', 'seed', 'units', 'checksum', 'continents', 'inputs', 'lead')
DEC = rb'(0|[1-9][0-9]{0,19})'
HEX = rb'([0-9a-fA-F]{8})'
SIGNED = rb'(0|-?[1-9][0-9]{0,18})'
ROW = re.compile(b' '.join((DEC, DEC, HEX, DEC, HEX, HEX, SIGNED, SIGNED)) + rb'\r?\n')
SHA256 = r'[0-9a-f]{64}'
# All fields except side and the content binding must match. Never print metadata values.
METADATA = {
    'schema': 'classic-sync-v1',
    'pair': r'[A-Za-z0-9_.-]{1,64}',
    'side': 'A|B',
    'mode': 'classic',
    'engine_revision': r'[0-9a-f]{40}',
    'aoc_revision': r'[0-9a-f]{40}',
    'manifest_sha256': SHA256,
    'map': r'[A-Za-z0-9][A-Za-z0-9 ._-]{0,79}',
    'seed': (-(2**31), 2**31 - 1),
    'pt_rate': (1, 2**31 - 1),
    'ai_players': (0, 8),
    'start': 'fresh|' + SHA256,
    'inputs_sha256': SHA256,
    'checksum_flags': '0x7f',
    'log_sha256': SHA256,
}


def unique_keys(items):
    result = {}
    for key, value in items:
        if key in result:
            raise ValueError('duplicate metadata key')
        result[key] = value
    return result


def read_metadata(path, issues):
    try:
        with path.open('rb') as stream:
            raw = stream.read(16385)
        if len(raw) > 16384:
            raise ValueError
        data = json.loads(raw.decode('utf-8'), object_pairs_hook=unique_keys)
        if not isinstance(data, dict):
            raise ValueError
    except OSError:
        issues.append('metadata missing or unreadable (append .json to the log filename)')
        return {}
    except (ValueError, RecursionError):
        issues.append('invalid metadata JSON')
        return {}

    if data.keys() - METADATA.keys():
        issues.append('unexpected metadata fields')
    for name, spec in METADATA.items():
        value = data.get(name)
        if isinstance(spec, tuple):
            valid = type(value) is int and spec[0] <= value <= spec[1]
        else:
            valid = isinstance(value, str) and re.fullmatch(spec, value)
        if not valid:
            issues.append(f'missing or invalid metadata field {name}')
    return data


def parse_row(line):
    match = ROW.fullmatch(line)
    if not match:
        raise ValueError
    values = tuple(int(v, base) for v, base in zip(match.groups(), (10, 10, 16, 10, 16, 16, 10, 10)))
    if max(values[:6]) >= 2**64 or any(not -(2**63) <= v < 2**63 for v in values[6:]):
        raise ValueError
    return values


class Run:
    def __init__(self, path):
        self.path = path
        self.metadata_issues = []
        self.meta = read_metadata(Path(str(path) + '.json'), self.metadata_issues)
        self.issues = []
        self.first = self.last = None
        self.count = 0
        self.errors = {}

    def error(self, kind, where):
        # Bound diagnostics even for a long run with a recurring error.
        self.errors.setdefault(kind, where)

    def rows(self):
        """Yield strictly increasing PTs. Preserve observations across gaps, never shift rows."""
        digest = hashlib.sha256()
        try:
            opener = gzip.open if self.path.suffix == '.gz' else open
            with opener(self.path, 'rb') as stream:
                number = 0
                while line := stream.readline(256):
                    number += 1
                    digest.update(line)
                    if not line.endswith(b'\n'):
                        self.error('overlong or truncated row', f'line {number}')
                        # Drain the bad line before trying to align later samples.
                        while line and not line.endswith(b'\n'):
                            line = stream.readline(256)
                            digest.update(line)
                        continue
                    try:
                        pt, *fields = parse_row(line)
                    except ValueError:
                        self.error('malformed row', f'line {number}')
                        continue
                    if self.last is None:
                        self.first = pt
                    elif pt <= self.last:
                        self.error('duplicate PT' if pt == self.last else 'nonmonotonic PT', f'line {number}')
                        continue
                    elif pt > self.last + 1:
                        self.error('gap', f'PT {self.last + 1}..{pt - 1}')
                    self.count += 1
                    self.last = pt
                    yield pt, fields
            if 'log_sha256' in self.meta and digest.hexdigest() != self.meta['log_sha256']:
                self.metadata_issues.append('log_sha256 mismatch')
        except (OSError, EOFError, zlib.error):
            self.issues.append('log missing, unreadable or corrupt')
            self.metadata_issues.append('log_sha256 unverified')
        self.issues.extend(f'{kind} at {where}' for kind, where in self.errors.items())
        if not self.count:
            self.issues.append('no valid rows')

    @property
    def bounds(self):
        return self.first, self.last


def compare(a, b):
    """Merge by completed PT, exhausting both streams even after the first mismatch."""
    left, right = a.rows(), b.rows()
    x, y = next(left, None), next(right, None)
    common = 0
    first = timing = last_match = None
    while x is not None or y is not None:
        if y is None or (x is not None and x[0] < y[0]):
            x = next(left, None)
        elif x is None or y[0] < x[0]:
            y = next(right, None)
        else:
            common += 1
            if first is None:
                if x[1][:5] == y[1][:5]:
                    last_match = x[0]
                else:
                    first = difference(x, y, slice(0, 5))
            if timing is None and x[1][5:] != y[1][5:]:
                timing = difference(x, y, slice(5, 7))
            x, y = next(left, None), next(right, None)
    return common, first, timing, last_match


def difference(x, y, part):
    names = [name for name, a, b in zip(FIELDS[part], x[1][part], y[1][part]) if a != b]
    return f'PT {x[0]} ({", ".join(names)})'


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('left', type=Path)
    parser.add_argument('right', type=Path)
    parser.add_argument('--expected', type=int, nargs=2, metavar=('FIRST', 'LAST'),
                        help='required for a conclusive result, inclusive completed PTs')
    parser.add_argument('--min-common', type=int, default=2, help='minimum shared PT count (default 2)')
    args = parser.parse_args(argv)
    if args.expected and not 0 <= args.expected[0] <= args.expected[1] < 2**64:
        parser.error('expected bounds must be ordered unsigned PTs')
    if args.min_common < 1:
        parser.error('minimum common PT count must be positive')

    a, b = Run(args.left), Run(args.right)
    compatibility = []
    if not a.metadata_issues and not b.metadata_issues:
        for key in METADATA:
            if key not in ('side', 'log_sha256') and a.meta[key] != b.meta[key]:
                compatibility.append(f'incompatible metadata field {key}')
        if a.meta['side'] == b.meta['side']:
            compatibility.append('same metadata side')
    try:
        if args.left.samefile(args.right):
            compatibility.append('same log file')
    except OSError:
        pass  # Report unreadable logs by side below.

    common, first, timing, last_match = compare(a, b)
    issues = []
    if args.expected:
        print(f'Expected PT {args.expected[0]}..{args.expected[1]} inclusive')
    else:
        issues.append('missing --expected bounds')
    for label, run in [('left', a), ('right', b)]:
        span = f'PT {run.first}..{run.last}' if run.count else 'no range'
        print(f'{label} {span}, {run.count} increasing rows')
        if args.expected and run.bounds != tuple(args.expected):
            run.issues.append('endpoints differ from expected bounds')
        compatibility.extend(f'{label} {issue}' for issue in run.metadata_issues)
        issues.extend(f'{label} {issue}' for issue in run.issues)
    if a.bounds != b.bounds:
        issues.append('different endpoints')
    if common < args.min_common:
        issues.append(f'insufficient common coverage (minimum {args.min_common})')
    print(f'Common PTs {common}, left only {a.count - common}, right only {b.count - common}')
    print('Coverage:', 'incomplete or unverified' if issues else 'complete')
    print('Metadata:', 'incompatible or unverified' if compatibility else 'compatible')
    for issue in compatibility + issues:
        print(f'Issue: {issue}')
    none = 'none observed' if common else 'no shared samples'
    if last_match is not None:
        print(f'Last matching simulation sample before difference or end: PT {last_match}')
    print('Earliest observed simulation difference:', first or none)
    print('Timing only (inputs, lead), excluded from verdict:', timing or none)
    print('Scope: retained increasing rows only. LAN stability and full state equality remain unverified.')
    if issues or compatibility:
        print('INCONCLUSIVE')
        return 2
    print('DIFFERENT' if first else 'MATCH')
    return 1 if first else 0


if __name__ == '__main__':
    raise SystemExit(main())
