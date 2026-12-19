"""Run two isolated macOS protocol peers, never the game or the legacy single-process test."""
from contextlib import ExitStack
import errno
import os
from pathlib import Path
import random
import select
import socket
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'tools'))
import ee
import xbuild


def build(tmp):
    ee.set_game('ee')
    target = xbuild.Target('macos-arm64')
    assert target.native() and sys.platform == 'darwin'
    subprocess.run([sys.executable, '-IB', root / 'tools/xbuild.py', 'tcptest', '--target', target.name, '--no-run'],
                   check=True, cwd=root, stdout=subprocess.DEVNULL)
    out = target.out / 'tcp_test'
    inc = [xbuild.COMPAT, root / 'include', xbuild.TCP_UNIT.parent, *[root / 'src' / d for d in ee.EEX_INCLUDE_DIRS]]
    obj = tmp / 'driver.o'
    subprocess.run([target.clang(), *target.base_flags(), '-std=c++17', '-O0', *xbuild.game_dialect_flags(target, True),
                    '-fno-strict-aliasing', '-fwrapv', '-w', *[f'-I{p}' for p in inc],
                    '-DEE_STATIC', '-DWIN32', '-DNDEBUG', '-D_WINDOWS', '-c', Path(__file__).with_suffix('.cpp'), '-o', obj],
                   check=True)
    exe = tmp / 'peer'
    objects = [out / (p.stem + '.o') for p in [*xbuild.TCP_ENGINE_UNITS, *xbuild.platform_sources(target)]]
    subprocess.run([target.clang(), *target.link_flags(), '-o', exe, obj, *objects,
                    '-framework', 'IOKit', '-framework', 'CoreFoundation'], check=True)
    return exe


def free_block():
    for port in random.sample(range(40000, 49001), 100):
        with ExitStack() as sockets:
            try:
                for n in range(port, port + 32):
                    for kind in (socket.SOCK_DGRAM, socket.SOCK_STREAM):
                        s = sockets.enter_context(socket.socket(socket.AF_INET, kind))
                        s.bind(('127.0.0.1', n))
            except OSError as exc:
                if exc.errno != errno.EADDRINUSE:
                    raise
                continue
            return port
    raise RuntimeError('no free test block')


def test(tmp):
    exe = build(tmp)
    port = str(free_block())
    base = {k: v for k, v in os.environ.items() if not k.startswith('EE_TEST_')}
    for role in ('host', 'client'):
        (tmp / role).mkdir()

    def env(role, value=port, ui=True):
        settings = base.copy()
        if role is not None:
            settings['EE_TEST_MP_ROLE'] = role
        if value is not None:
            settings['EE_TEST_MP_PORT'] = value
        if ui:
            settings['EE_TEST_UI'] = str(tmp / ('client' if role == 'client' else 'host'))
        return settings

    for args, mode in [(base, 'normal'), (env(None, None), 'normal'), (env(None), 'invalid'),
                       (env('host', None), 'invalid'), (env('host', ui=False), 'invalid'), (env('other'), 'invalid'),
                       *((env('host', bad), 'invalid') for bad in ('', '39999', '49001', '43000x', '43 00', '-43000'))]:
        result = subprocess.run([exe, mode], env=args, check=True, timeout=5, capture_output=True)
        assert b'EE_MP_LOOPBACK_V1' not in result.stderr
    for limit in ('40000', '49000'):
        result = subprocess.run([exe, 'boundary'], env=env('client', limit), check=True, timeout=5, capture_output=True)
        assert result.stderr.splitlines() == [f'EE_MP_LOOPBACK_V1 client {limit}'.encode()]
    with subprocess.Popen([exe, 'host'], env=env('host'), stdout=subprocess.PIPE, stderr=subprocess.PIPE) as host:
        try:
            assert select.select([host.stdout], [], [], 8)[0] and host.stdout.readline() == b'ready\n'
            client = subprocess.run([exe, 'client'], env=env('client'), capture_output=True, timeout=12)
            _, stderr = host.communicate(timeout=8)
            assert host.returncode == client.returncode == 0, (stderr, client.stderr)
            for role, log in [('host', stderr), ('client', client.stderr)]:
                assert log.splitlines().count(f'EE_MP_LOOPBACK_V1 {role} {port}'.encode()) == 1, log
        finally:
            if host.poll() is None:
                host.kill()
    print('PASS isolated two-process TCP/UDP, transfer, discovery, direct connect, role and port gates')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as directory:
        test(Path(directory))
