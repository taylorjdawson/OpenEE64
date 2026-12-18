"""Reserve a new classic EE_TEST_SYNC log, then bind its verified capture-close evidence.

See docs/age-of-ai/SYNC_CAPTURE.md. Never launches the game or infers metadata from a log.
"""
import argparse
from contextlib import contextmanager, nullcontext
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import sys
import tempfile
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
import sync_preflight as preflight


class Refused(Exception):
    """Only fixed diagnostics and schema field names may appear in the report."""


def require(condition, message):
    if not condition:
        raise Refused(message)


def identity(info):
    return info.st_dev, info.st_ino


def version(info):
    return identity(info), info.st_size, info.st_mtime_ns, info.st_ctime_ns


@contextmanager
def stable_file(path, label):
    """Read one regular file and reject writes or path replacement during inspection."""
    before = path.lstat()
    require(stat.S_ISREG(before.st_mode), f'{label} must be a regular file')
    with os.fdopen(os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK), 'rb') as stream:
        require(version(before) == version(os.fstat(stream.fileno())), f'{label} changed before reading')
        yield stream
        require(version(before) == version(os.fstat(stream.fileno())) == version(path.lstat()),
                f'{label} changed while reading')


def read_plan(path):
    with stable_file(path, 'plan') as stream:
        raw = stream.read(16385)
    require(len(raw) <= 16384, 'oversized plan')
    data = json.loads(raw.decode('utf-8'), object_pairs_hook=preflight.unique_keys)
    fields = preflight.METADATA.keys() - {'log_sha256'}
    require(isinstance(data, dict) and data.keys() == fields | {'first_pt', 'last_pt', 'input_kind'},
            'wrong plan fields (no log_sha256 allowed)')
    first, last = data.pop('first_pt'), data.pop('last_pt')
    require(type(first) is int and type(last) is int and 0 <= first <= last < 2**64,
            'invalid planned PT bounds')
    kind = data.pop('input_kind')
    require(kind in ('commands', 'verified-empty'), 'missing or invalid input provenance')
    for key, value in data.items():
        spec = preflight.METADATA[key]
        if isinstance(spec, tuple):
            valid = type(value) is int and spec[0] <= value <= spec[1]
        else:
            valid = isinstance(value, str) and re.fullmatch(spec, value)
        require(valid, f'invalid plan field {key}')
    empty = hashlib.sha256(b'').hexdigest()
    require(data['manifest_sha256'] != empty, 'empty manifest')
    require((kind == 'verified-empty') == (data['inputs_sha256'] == empty),
            'input kind disagrees with planned digest')
    require(data['manifest_sha256'] != data['inputs_sha256'], 'manifest and inputs must be independent')
    return data, first, last, hashlib.sha256(raw).digest()


def reservation(log, plan_hash):
    info = log.lstat()
    require(stat.S_ISREG(info.st_mode) and info.st_nlink == 1, 'expected the reserved regular log')
    # The writer reopens the empty file in place. Do not persist paths or filesystem IDs.
    binding = (str(log.resolve()), identity(info), getattr(info, 'st_birthtime', None))
    return hashlib.sha256(plan_hash + repr(binding).encode('utf-8')).hexdigest().encode('ascii')


def create(path, data):
    with os.fdopen(os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600), 'wb') as stream:
        stream.write(data)


def verify_source(path, label, expected):
    with stable_file(path, label) as stream:
        digest = hashlib.sha256()
        content = False
        while chunk := stream.read(65536):
            digest.update(chunk)
            content |= bool(chunk.strip())
        require(content or stream.tell() == 0, f'blank {label}')
    require(digest.hexdigest() == expected, f'{label} digest mismatch')


def log_digest(log, first, last):
    digest = hashlib.sha256()
    expected = first
    with stable_file(log, 'log') as source:
        reader = gzip.GzipFile(fileobj=source, mode='rb') if log.suffix == '.gz' else nullcontext(source)
        with reader as stream:
            while line := stream.readline(256):
                try:
                    pt = preflight.parse_row(line)[0]
                except ValueError:
                    raise Refused('malformed or truncated sync row') from None
                require(pt == expected and pt <= last, 'unexpected PT sequence or bounds')
                digest.update(line)
                expected += 1
    require(expected == last + 1, 'log ended before planned last PT')
    return digest.hexdigest()


def publish(sidecar, data, snapshots):
    # Link only a complete, independently validated temporary file. Never replace an existing entry.
    with tempfile.NamedTemporaryFile(dir=sidecar.parent, mode='wb') as staged:
        staged.write((json.dumps(data, indent=2) + '\n').encode('utf-8'))
        staged.flush()
        os.fsync(staged.fileno())
        issues = []
        require(preflight.read_metadata(Path(staged.name), issues) == data and not issues,
                'sidecar failed preflight validation')
        for path, snapshot in snapshots.items():
            require(version(path.lstat()) == snapshot, 'capture evidence changed before publication')
        os.link(staged.name, sidecar)


def capture(args):
    log = args.log
    sidecar = Path(str(log) + '.json')
    prepared = Path(str(log) + '.prepared')
    attempted = Path(str(log) + '.attempted')
    require(not os.path.lexists(attempted), 'close already attempted, use a fresh capture')

    if args.action == 'prepare':
        require(not os.path.lexists(sidecar), 'sidecar already exists')
        require(not os.path.lexists(prepared), 'capture already prepared')
        _, _, _, plan_hash = read_plan(args.plan)
        create(log, b'')
        create(prepared, reservation(log, plan_hash))
        print('Reserved a fresh log. Verify the run and wait for writer exit before close.')
        return

    require(stat.S_ISREG(prepared.lstat().st_mode), 'invalid reservation')
    # An exclusive claim prevents racing closes and retrying against repaired evidence.
    os.link(prepared, attempted, follow_symlinks=False)
    require(not os.path.lexists(sidecar), 'sidecar already exists')
    sources = [log, attempted, args.plan, args.manifest, args.inputs]
    snapshots = {path: version(path.lstat()) for path in sources}
    require(len({v[0] for v in snapshots.values()}) == len(sources), 'evidence files must be distinct')
    data, first, last, plan_hash = read_plan(args.plan)
    with stable_file(attempted, 'reservation') as stream:
        require(stream.read(65) == reservation(log, plan_hash), 'log or plan differs from reservation')
    verify_source(args.manifest, 'manifest', data['manifest_sha256'])
    verify_source(args.inputs, 'inputs', data['inputs_sha256'])
    data['log_sha256'] = log_digest(log, first, last)
    publish(sidecar, data, snapshots)
    print('Created classic-sync-v1 sidecar. Paired preflight and LAN validation remain separate.')


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    actions = parser.add_subparsers(dest='action', required=True)
    for name in ('prepare', 'close'):
        action = actions.add_parser(name, allow_abbrev=False)
        action.add_argument('log', type=Path, help='fresh log path (.gz for a gzip writer)')
        action.add_argument('--plan', required=True, type=Path, help='unchanged pre-run JSON plan')
    close = actions.choices['close']
    close.add_argument('--manifest', required=True, type=Path, help='independently resolved simulation manifest')
    close.add_argument('--inputs', required=True, type=Path, help='verified ordered command schedule')
    close.add_argument('--verified-closed', required=True, action='store_true',
                       help='confirm writer exit, successful run and verified configuration and inputs')
    args = parser.parse_args(argv)
    try:
        capture(args)
    except Refused as error:
        print(f'Refused: {error}', file=sys.stderr)
    except FileExistsError:
        print('Refused: capture or output already exists', file=sys.stderr)
    except (OSError, EOFError, zlib.error, ValueError, RecursionError):
        print('Refused: missing, unreadable or corrupt evidence, or output unavailable', file=sys.stderr)
    else:
        return 0
    return 2


if __name__ == '__main__':
    raise SystemExit(main())
