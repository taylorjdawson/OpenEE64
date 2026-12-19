"""Test a real two-process match on one Mac. See docs/LOCAL_MP.md.

No normal installation or personal profile is a suitable input. Use a freshly
signed, test-capable private bundle. The only process handles stopped by this
driver are the ones it creates. All artifacts including summary.json are private.
"""
import argparse
from contextlib import contextmanager, ExitStack
import fcntl
import json
import os
from pathlib import Path
import re
import signal
import socket
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mp_compare
import mp_stage
from posix_game import parse_state, parse_telemetry, DISMISS

ROLES = ('host', 'client')
MARKER = 'EE_MP_LOOPBACK_V1'
STATUS = re.compile(r'^mp role (host|client) phase (\w+) humans (\d+) ai (\d+) ready (\d+) error (\S+) mods ([0-9a-fA-Fx]+)$', re.M)


class Failure(Exception):
    """Safe, bounded failure code. Keep game output and user paths out of stdout."""


def check_idle():
    result = subprocess.run(['/usr/bin/pgrep', '-ix', 'empire-earth'], stdout=subprocess.DEVNULL)
    if result.returncode == 0:
        raise Failure('game-already-running')
    if result.returncode != 1:
        raise Failure('process-check-failed')


@contextmanager
def reservation(port):
    # One pair per Mac user even when invocations use different profiles/ports.
    lock = Path('/tmp') / f'openee64-test-pair-{os.getuid()}.lock'
    with os.fdopen(os.open(lock, os.O_RDWR | os.O_CREAT | os.O_NOFOLLOW, 0o600), 'r+') as handle:
        try:
            fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise Failure('pair-already-running')
        check_idle()
        # No connections or discovery probes. Refuse occupied ports rather than
        # changing addresses or falling back to production listeners.
        with ExitStack() as sockets:
            for number in range(port, port + 32):
                for kind in (socket.SOCK_DGRAM, socket.SOCK_STREAM):
                    sock = sockets.enter_context(socket.socket(socket.AF_INET, kind))
                    try:
                        sock.bind(('127.0.0.1', number))
                    except OSError:
                        raise Failure(f'loopback-port-unavailable-{number}')
        yield


def validate_app(app, ai):
    exe = app / 'Contents/MacOS/empire-earth'
    if not exe.is_file() or exe.is_symlink() or MARKER.encode() not in exe.read_bytes():
        raise Failure('test-transport-not-built')
    files = ['Art of Conquest/aoc.dylib']
    if ai:
        files.append('Age of AI/ageofai.dylib')
    for item in [app] + [app / 'Contents/Resources/Mods' / name for name in files]:
        if subprocess.run(['codesign', '--verify', '--strict', item], capture_output=True).returncode:
            raise Failure('signature-check-failed')


def read(path):
    try:
        return path.read_text(encoding='latin-1')
    except FileNotFoundError:
        return ''


def state(text, role, pid):
    ui = parse_state(text)
    if ui['pid'] is None:
        return {}
    if ui['pid'] != pid:
        raise Failure(f'{role}-wrong-process')
    match = STATUS.search(text)
    if not match:
        return {}
    who, phase, humans, ai, ready, error, mods = match.groups()
    if who != role or phase == 'error':
        code = error if re.fullmatch('[a-zA-Z0-9_-]{1,48}', error) else 'unspecified'
        raise Failure(f'{role}-bridge-{code}')
    return dict(role=who, mods=mods, phase=phase, humans=int(humans), ai=int(ai), ready=int(ready),
                form=ui['form'], command=ui['command'], **parse_telemetry(text))


class Peer:
    def __init__(self, role, paths, args):
        self.role = role
        self.proc = None
        self.seq = 0
        self.out = Path(paths['out'])
        self.ui = self.out / 'ui'
        self.sync = self.out / 'sync.log'
        self.log = self.out / 'game.log'
        self.data = Path(paths['data'])
        self.exe = Path(paths['exe'])
        self.ui.mkdir(mode=0o700)
        env = {k: v for k, v in os.environ.items() if k in ('PATH', 'LANG', 'LC_ALL', 'USER', 'LOGNAME')}
        env.update(HOME=paths['home'], CFFIXED_USER_HOME=paths['home'], TMPDIR=paths['tmp'],
                   EE_DATA_ROOT=paths['data'], EE_CONFIG=paths['config'], EE_TEST_UI=str(self.ui),
                   EE_TEST_MP_ROLE=role, EE_TEST_MP_PORT=str(args.port), EE_TEST_MP_AI=str(args.computers),
                   EE_TEST_MOD_JOIN_DIRECT='1', EE_TEST_MP_TICKS=str(args.ticks),
                   EE_TEST_SEED=str(args.seed), EE_TEST_SYNC=str(self.sync), EE_TEST_LOCKSTEP='1')
        with self.log.open('xb') as output:
            self.proc = subprocess.Popen([str(self.exe)], env=env, cwd=self.out, stdin=subprocess.DEVNULL,
                                         stdout=output, stderr=subprocess.STDOUT, start_new_session=True)

    def poll(self):
        if self.proc.poll() is not None:
            raise Failure(f'{self.role}-exit-{self.proc.returncode}')
        return state(read(self.ui / 'ui-state.txt'), self.role, self.proc.pid)

    def send(self, text):
        self.seq += 1
        temp = self.ui / 'test.command.tmp'
        temp.write_text(f'{self.seq} {text}\n', encoding='ascii')
        temp.replace(self.ui / 'test.command')

    def stop(self):
        if self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=8)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait(timeout=5)


def evidence(peer, args):
    """Report activation and gameplay independently of the physics checksum."""
    if f'{MARKER} {peer.role} {args.port}' not in read(peer.log).splitlines():
        raise Failure(f'{peer.role}-no-transport-proof')
    mods = peer.data / 'Mods'
    records = read(mods / 'mods.log')
    active = re.findall(r'^ *on +(.+?) \(', records, re.M)
    started = re.findall(r'^(.+?): its native module \S+\.dylib started\r?$', records, re.M)
    expected = ['Art of Conquest'] + (['Age of AI'] if args.ai else [])
    if active != expected or started != expected or 'NOT RUNNING' in records:
        raise Failure(f'{peer.role}-activation')
    chains = {name: len(re.findall('^' + re.escape(name) + ': its native module overrides ', records, re.M))
              for name in expected}
    if chains['Art of Conquest'] != 410 or (args.ai and chains['Age of AI'] != 286):
        raise Failure(f'{peer.role}-override-count')
    result = dict(overrides=chains)
    if args.ai:
        sealed = re.findall(r"^synced files: grille\.ageofai plays (\d+) files, (\d+) bytes( \(the host's\))?\r?$",
                            records, re.M)
        if not sealed or any('none came from the host' in line for line in records.splitlines()):
            raise Failure(f'{peer.role}-ai-files-not-synced')
        files, size, received = sealed[-1]
        if not int(files) or not int(size) or (peer.role == 'client') != bool(received):
            raise Failure(f'{peer.role}-ai-files-origin')
        result.update(files=int(files), bytes=int(size), received_from_host=bool(received))
        log = read(mods / 'Age of AI/ageofai/ageofai_log.csv')
        expected_slots = set(range(3, args.computers + 3))
        if (log.count('# session ') != 1 or log.count('time_ms,player,phase,') != 1 or
                log.count('# eeaimod loaded: hook targets=ok assign=ok update=ok') != 1 or
                log.count('# game start: mode=') != 1 or "# collide: the spaceships' hook FAILED" in log):
            raise Failure(f'{peer.role}-ai-hooks')
        owned = set()
        last = {}
        beats = {str(i): 0 for i in sorted(expected_slots)}
        for line in log.splitlines():
            taken = re.fullmatch(r"# game ai: P(\d+) at \d+\.\d min: the game's computer player is off for it "
                                 r"\(aoai_enabled=1\) - only the mod's own code plays it", line)
            if taken:
                player = int(taken[1])
                if player in owned or player not in expected_slots:
                    raise Failure(f'{peer.role}-ai-takeover')
                owned.add(player)
            elif re.match(r'^\d+,\d+,tick,', line):
                fields = line.split(',')
                ms, player = map(int, fields[:2])
                if (len(fields) != 49 or fields[5:7] != ['0', '0'] or player not in expected_slots or
                        ms <= last.get(player, -1) or
                        not all(re.fullmatch(r'-?\d+', x) for x in fields[3:39] + fields[40:46] + fields[-1:]) or
                        not re.fullmatch(r'(?:0x[0-9a-f]+|\(nil\))', fields[39]) or
                        not re.fullmatch('[0-9a-f]{18}', fields[-3]) or not re.fullmatch('[0-9a-f]{36}', fields[-2])):
                    raise Failure(f'{peer.role}-invalid-economy')
                last[player] = ms
                if player in owned:
                    beats[str(player)] += 1
        if owned != expected_slots:
            raise Failure(f'{peer.role}-ai-takeover')
        result['economy_updates'] = beats
        if not all(result['economy_updates'].values()):
            raise Failure(f'{peer.role}-missing-economy')
    return result


def write_json(path, data):
    temp = path.with_suffix('.tmp')
    temp.write_text(json.dumps(data, indent=2, sort_keys=True) + '\n', encoding='utf-8')
    temp.replace(path)


class Session:
    def __init__(self, peers, args, report):
        self.peers = peers
        self.args = args
        self.report = report

    def capture(self):
        snapshots = {role: peer.poll() for role, peer in self.peers.items()}
        self.report['peers'] = snapshots
        return snapshots

    def phase(self, name):
        self.report['phase'] = name
        print(name, flush=True)
        write_json(self.args.out / 'progress.json', self.report)

    def wait(self, name, predicate):
        self.phase(name)
        until = time.monotonic() + self.args.timeout
        while time.monotonic() < until:
            peers = self.capture()
            if all(p and p.get('command') == self.peers[r].seq for r, p in peers.items()) and predicate(peers):
                return
            time.sleep(0.2)
        raise Failure(f'timeout-{name}')

    def lobby(self):
        host, client = (self.peers[r] for r in ROLES)
        self.wait('menus', lambda pair: all(p['form'] == 12 and p['phase'] == 'idle' for p in pair.values()))
        current = self.report['peers']
        if current['host']['mods'] != current['client']['mods']:
            raise Failure('mod-checksum-mismatch')
        self.report['mods'] = current['host']['mods']
        host.send('mp_host 0 0')
        self.wait('hosting', lambda pair: pair['host']['phase'] == 'lobby')
        client.send('mp_join 0 0')

        def joined(pair):
            return all(p['phase'] == 'lobby' and p['humans'] == 2 and p['ai'] == self.args.computers
                       for p in pair.values())

        self.wait('joined', joined)
        for peer in (client, host):
            peer.send('mp_ready 0 0')
        self.wait('ready', lambda pair: joined(pair) and pair['host']['ready'] == 2)
        host.send('mp_start 0 0')
        self.wait('loading', lambda pair: all(p['phase'] == 'game' and p.get('map') for p in pair.values()))

    def compare(self, live):
        check = mp_compare.compare(self.peers['host'].sync, self.peers['client'].sync, self.args.ticks, live=live)
        self.report['sync'] = check
        if check['result'] == 'FAIL' or (not live and check['result'] != 'PASS'):
            raise Failure('sync-' + str(check['reason']))
        return check

    def play(self):
        self.phase('playing')
        start = time.monotonic()
        last, advanced = {}, {role: start for role in ROLES}
        first = {}
        samples = self.args.out / 'samples.jsonl'
        with samples.open('x') as stream:
            while True:
                now = time.monotonic()
                pair = self.capture()
                for r, p in pair.items():
                    peer = self.peers[r]
                    if p.get('form') in DISMISS and p.get('command') == peer.seq:
                        peer.send(DISMISS[p['form']])
                    if not p or p.get('phase') != 'game' or not p.get('map'):
                        raise Failure(f'{r}-left-game')
                    if p['world_players'] != self.args.computers + 3 or p['local'] != ROLES.index(r) + 1:
                        raise Failure(f'{r}-wrong-players')
                    if sorted(x['index'] for x in p['players'] if not x['observer'] and x['index']) != list(
                            range(1, self.args.computers + 3)):
                        raise Failure(f'{r}-missing-player')
                    if p['ticks'] < last.get(r, 0):
                        raise Failure(f'{r}-tick-regression')
                    first.setdefault(r, p['ticks'])
                    if last.get(r) != p['ticks']:
                        advanced[r] = now
                        last[r] = p['ticks']
                    elif now - advanced[r] > self.args.timeout:
                        raise Failure(f'{r}-stalled')
                    if any(peer.data.glob('OOS *.log')):
                        raise Failure(f'{r}-out-of-sync')
                check = self.compare(live=True)
                stream.write(json.dumps(dict(seconds=round(now - start, 2), peers=pair,
                                             common_ticks=check['common_ticks'])) + '\n')
                stream.flush()
                write_json(self.args.out / 'progress.json', self.report)
                if check['result'] == 'PASS' and all(last[r] > first[r] for r in ROLES):
                    self.report['activation'] = {r: evidence(peer, self.args) for r, peer in self.peers.items()}
                    if self.args.ai:
                        for key in ('files', 'bytes'):
                            if len({info[key] for info in self.report['activation'].values()}) != 1:
                                raise Failure('different-ai-package')
                    return
                if any(p['over'] for p in pair.values()):
                    raise Failure('early-game-end')
                if now - start >= self.args.duration:
                    raise Failure('duration-limit')
                time.sleep(1)


def run_pair(args, paths, report):
    peers = {}
    with ExitStack() as cleanup:
        for role in ROLES:
            peer = Peer(role, paths[role], args)
            cleanup.callback(peer.stop)
            peers[role] = peer
        run = Session(peers, args, report)
        run.lobby()
        run.play()
        for peer in peers.values():
            if peer.proc.poll() is not None:
                raise Failure(f'{peer.role}-premature-exit')
    # Include any additional flushed rows between observing the target and teardown.
    run.compare(live=False)


def parser():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--app', type=Path, required=True, help='private test-capable AoC app')
    p.add_argument('--out', type=Path, required=True, help='new private run directory')
    p.add_argument('--ai', action='store_true', help='require Age of AI on both peers')
    p.add_argument('--computers', type=int, default=2)
    p.add_argument('--seed', type=int, default=106)
    p.add_argument('--port', type=int, default=43000, help='first of 32 private loopback ports')
    p.add_argument('--ticks', type=int, default=400, help='record the first N common physics ticks')
    p.add_argument('--timeout', type=int, default=120, help='startup phase and stall deadline, seconds')
    p.add_argument('--duration', type=int, default=300, help='maximum play time, seconds')
    p.add_argument('--stage-only', action='store_true', help='assemble the two private copies without launching')
    return p


def interrupt(*_):
    raise KeyboardInterrupt


def main(argv=None):
    p = parser()
    args = p.parse_args(argv)
    if not 40000 <= args.port <= 49000 or not 0 <= args.seed < 2**31:
        p.error('expected a port base in 40000..49000 and a nonnegative 31-bit seed')
    if not 1 <= args.computers <= 6 or min(args.ticks, args.timeout, args.duration) < 1:
        p.error('expected 1..6 computer opponents and positive tick and time limits')
    if args.ai and args.ticks < 200:
        p.error('use at least 200 ticks to capture AI economy updates')
    if sys.platform != 'darwin':
        p.error('this test requires macOS')
    os.umask(0o077)
    args.out = args.out.absolute()
    signal.signal(signal.SIGTERM, interrupt)
    result = dict(result='FAIL', phase='preflight', seed=args.seed, computers=args.computers,
                  ai=args.ai, min_ticks=args.ticks, port=args.port)
    created = False
    try:
        if not args.stage_only:
            check_idle()
        if args.out.resolve().is_relative_to(args.app.resolve()):
            raise Failure('output-inside-package')
        validate_app(args.app, args.ai)
        args.out.mkdir(mode=0o700, parents=True)
        created = True
        result['phase'] = 'staging'
        paths = mp_stage.stage(args.app, args.out / 'peers', args.ai)
        if args.stage_only:
            result.update(result='STAGED', phase='staged')
        else:
            result['phase'] = 'launch'
            with reservation(args.port):
                run_pair(args, paths, result)
            result.update(result='PASS', phase='complete')
    except Failure as exc:
        result['reason'] = str(exc)
    except KeyboardInterrupt:
        result['reason'] = 'interrupted'
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError) as exc:
        result['reason'] = type(exc).__name__
        if created:
            (args.out / 'error.txt').write_text(str(exc), encoding='utf-8')
    finally:
        if created:
            write_json(args.out / 'summary.json', result)
    print(json.dumps({k: v for k, v in result.items() if k != 'peers'}))
    return int(result['result'] == 'FAIL')


if __name__ == '__main__':
    sys.exit(main())
