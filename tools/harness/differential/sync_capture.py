"""Reserve a new classic EE_TEST_SYNC log, then bind its verified capture-close evidence.

See docs/age-of-ai/SYNC_CAPTURE.md and SYNC_OBSERVERS.md. Never launches the game.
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
import sync_observer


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


def reservation(log, plan_hash, fixed=False, observe=False):
    info = log.lstat()
    require(stat.S_ISREG(info.st_mode) and info.st_nlink == 1, 'expected the reserved regular log')
    # The writer reopens the empty file in place. Do not persist paths or filesystem IDs.
    binding = (str(log.resolve()), identity(info), getattr(info, 'st_birthtime', None))
    digest = hashlib.sha256(plan_hash + repr(binding).encode('utf-8')).hexdigest().encode('ascii')
    if observe:
        return b'fixed-v2 ' + digest
    return b'fixed-v1 ' + digest if fixed else digest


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


def verify_writer(path, first, last, seed, observe):
    """The POSIX harness sends the test fixture's stderr to game.log."""
    complete = f'TEST sync interval complete {first}:{last}\n'.encode()
    found = locked = pinned = measured = False
    with stable_file(path, 'writer report') as stream:
        for line in stream:
            require(b'TEST replay late:' not in line, 'late or unbuilt replay input')
            if b'TEST sync observer ' in line:
                require(observe and not measured and line == b'TEST sync observer complete\n',
                        'failed or unexpected observer')
                measured = True
            if b'TEST lockstep ' in line:
                require(not locked and line == b'TEST lockstep on\n', 'invalid lockstep report')
                locked = True
            if b'TEST seed pin:' in line:
                pin = re.fullmatch(rb'TEST seed pin: -?[0-9]+ -> (-?[0-9]+)\n', line)
                require(not pinned and pin and pin[1] == str(seed).encode(), 'wrong seed pin')
                pinned = True
            if b'TEST sync interval ' in line:
                require(not found and line == complete, 'ambiguous or failed writer receipt')
                found = True
    require(measured == observe, 'missing observer receipt')
    require(found and locked and pinned, 'missing interval, lockstep or seed receipt')


def verify_runner(path, last, host):
    with stable_file(path, 'runner summary') as stream:
        raw = stream.read(1048577)
    require(len(raw) <= 1048576, 'oversized runner summary')
    summary = json.loads(raw.decode('utf-8'), object_pairs_hook=preflight.unique_keys)
    require(isinstance(summary, dict) and summary.get('result') == 'PASS'
            and summary.get('exercise') == 'ai-game' and isinstance(summary.get('final'), dict),
            'missing successful ai-game run')
    if host is not None:
        exe = summary.get('exe')
        require(isinstance(exe, str) and Path(exe).is_absolute() and Path(exe).samefile(host),
                'runner used a different executable')
    ticks = summary['final'].get('ticks')
    require(type(ticks) is int and ticks >= last, 'runner did not confirm final PT')


def verify_effective_settings(path, plan):
    with stable_file(path, 'effective manifest') as stream:
        raw = stream.read(16385)
    require(len(raw) <= 16384, 'oversized effective manifest')
    actual = json.loads(raw.decode('utf-8'), object_pairs_hook=preflight.unique_keys)
    require(isinstance(actual, dict) and actual.get('schema') == 'classic-effective-v1',
            'missing effective simulation settings')
    settings = ('mode', 'engine_revision', 'aoc_revision', 'map', 'seed', 'pt_rate',
                'ai_players', 'start', 'checksum_flags')
    digests = ('build_sha256', 'data_sha256', 'settings_sha256')
    require(actual.keys() == {'schema', *settings, *digests}, 'wrong effective manifest fields')
    for key in settings:
        value = actual.get(key)
        require(type(value) is type(plan[key]) and value == plan[key], f'effective {key} mismatch')
    for key in digests:
        value = actual.get(key)
        require(isinstance(value, str) and re.fullmatch(preflight.SHA256, value)
                and value != hashlib.sha256(b'').hexdigest(), f'missing effective {key}')


def verify_applied(path, binding, plan, first, last):
    """Require a positive observation at every PT, even for an empty command schedule."""
    digest = hashlib.sha256()
    header = b'classic-applied-v1 ' + binding + b' ' + plan['manifest_sha256'].encode() + b'\n'
    with stable_file(path, 'applied commands') as stream:
        require(stream.readline(256) == header, 'wrong observation run or manifest')
        for pt in range(first, last + 1):
            frame = re.fullmatch(rb'([0-9]+) (0|[1-9][0-9]{0,9})\n', stream.readline(64))
            require(frame and frame[1] == str(pt).encode(), 'missing or unordered PT observation')
            for ordinal in range(int(frame[2])):
                line = stream.readline(256)
                command = re.fullmatch(rb'([0-9]+) (between|drain) [0-7] ([0-9]+) [0-9a-f]{64}\n', line)
                require(command and command[1] == frame[1] and command[3] == str(ordinal).encode(),
                        'invalid applied command or ordinal')
                digest.update(line)
        require(not stream.read(1), 'unexpected observations after last PT')
    require(digest.hexdigest() == plan['inputs_sha256'], 'applied commands differ from plan')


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
    writer = log.parent / 'game.log'
    observed = Path(str(log) + '.observed')
    summary = log.parent / 'summary.json'
    effective = log.parent / 'effective.json'
    execution = Path(str(log) + '.execution')
    require(not args.observe or args.fixed, '--observe requires --fixed')
    if args.fixed:
        require(log.name == 'sync.log', 'fixed mode requires the POSIX harness sync.log path')
    require(not os.path.lexists(attempted), 'close already attempted, use a fresh capture')

    if args.action == 'prepare':
        require(not os.path.lexists(sidecar), 'sidecar already exists')
        require(not os.path.lexists(prepared), 'capture already prepared')
        plan, first, last, plan_hash = read_plan(args.plan)
        if args.fixed:
            require(plan['start'] == 'fresh' and 1 <= plan['ai_players'] <= 7,
                    'fixed mode requires a fresh POSIX ai-game')
            require(not any(os.path.lexists(p) for p in (writer, observed, summary, effective, execution)),
                    'existing run artifacts')
        if args.observe:
            require(first == 0 and last < 100000, 'observer requires PT 0 through at most 99999')
        create(log, b'')
        create(prepared, reservation(log, plan_hash, args.fixed, args.observe))
        if args.fixed:
            print(f'{first}:{last}')  # EE_TEST_SYNC_INTERVAL for this writer process only
        else:
            print('Reserved a fresh log. Verify the run and wait for writer exit before close.')
        return

    require(stat.S_ISREG(prepared.lstat().st_mode), 'invalid reservation')
    # An exclusive claim prevents racing closes and retrying against repaired evidence.
    os.link(prepared, attempted, follow_symlinks=False)
    require(not os.path.lexists(sidecar), 'sidecar already exists')
    sources = [log, attempted, args.plan, args.manifest, args.inputs]
    if args.fixed:
        if args.observe:
            require(not os.path.lexists(effective) and not os.path.lexists(observed), 'existing observer outputs')
            require(args.host and args.module and args.data_record,
                    'observer requires --host, --module and --data-record')
            sources.extend([execution, args.host, args.module, args.data_record])
        else:
            require(args.manifest == effective, 'fixed mode requires adjacent effective.json')
            sources.append(observed)
        sources.extend([writer, summary])
        require(all(p.is_file() for p in sources), 'inconclusive, missing runner, writer or observer evidence')
    snapshots = {path: version(path.lstat()) for path in sources}
    require(len({v[0] for v in snapshots.values()}) == len(sources), 'evidence files must be distinct')
    data, first, last, plan_hash = read_plan(args.plan)
    with stable_file(attempted, 'reservation') as stream:
        binding = reservation(log, plan_hash, args.fixed, args.observe)
        require(stream.read(128) == binding, 'log, plan or mode differs from reservation')
    verify_source(args.inputs, 'inputs', data['inputs_sha256'])
    if args.fixed:
        verify_writer(writer, first, last, data['seed'], args.observe)
        verify_runner(summary, last, args.host if args.observe else None)
    if args.observe:
        with stable_file(args.manifest, 'independent build record') as stream:
            artifact = stream.read(16385)
        build = sync_observer.build_record(artifact)
        verify_source(args.host, 'host', build['host_sha256'])
        verify_source(args.module, 'module', build['module_sha256'])
        verify_source(args.data_record, 'data inventory', build['data_sha256'])
        with stable_file(execution, 'execution') as stream:
            raw = stream.read(4 * 1024**2 + 1)
        try:
            actual, applied = sync_observer.decode(raw, binding, build, first, last)
        except (ValueError, RecursionError):
            raise Refused('inconclusive, inconsistent execution or build evidence') from None
        require(sync_observer.sha(actual) == data['manifest_sha256'], 'loaded world differs from plan')
        for path, content in ((effective, actual), (observed, applied)):
            create(path, content)
            snapshots[path] = version(path.lstat())
    verify_source(effective if args.observe else args.manifest, 'manifest', data['manifest_sha256'])
    if args.fixed:
        verify_effective_settings(effective, data)
        verify_applied(observed, binding, data, first, last)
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
        action.add_argument('--fixed', action='store_true',
                            help='require the fixed POSIX writer and independent execution evidence')
        action.add_argument('--observe', action='store_true',
                            help='with --fixed, require native opening observations from PT 0')
    close = actions.choices['close']
    close.add_argument('--manifest', required=True, type=Path,
                       help='independent manifest (with --observe, classic-build-v1 record)')
    close.add_argument('--host', type=Path, help='observed run executable')
    close.add_argument('--module', type=Path, help='staged native AoC module')
    close.add_argument('--data-record', type=Path, help='independently verified simulation content inventory')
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
