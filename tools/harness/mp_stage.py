"""Stage two private macOS peers from a clean signed app, without launching.

Call stage(app, out, ai) with independently verified, quiescent inputs. For
each role use exe with EE_DATA_ROOT=data, EE_CONFIG=config, HOME=home and
TMPDIR=tmp. Keep cwd and diagnostics in out. Neither peer writes inside its
signed bundle. The caller owns content/build checks and network isolation.
"""

import configparser
import ctypes
import errno
import os
from pathlib import Path
import plistlib
import re
import shutil
import stat
import subprocess
import sys

_AOC = 'Art of Conquest'
_AI = 'Age of AI'
_PRIVATE = {'users', 'profiles', 'history', 'logs', 'screenshots', 'replays', 'saves',
            'config.ini', 'install.json', '.ds_store'}
_CLONE_FLAGS = 0x0002 | 0x0008  # CLONE_NOOWNERCOPY | CLONE_NOFOLLOW_ANY (sys/clonefile.h)


def _personal(folder: Path, name: str) -> bool:
    name = name.casefold()
    # The engine's config belongs to the player. A mod's own config is
    # packaged input, verified by the signature along with mod.ini.
    if name == 'config.ini' and folder.name in (_AOC, _AI) and folder.parent.name == 'Mods':
        return False
    return (name in _PRIVATE or name.startswith(('saved games', 'history.', 'config.ini.', '._'))
            or name.endswith(('.ees', '.sav', '.log', '.rpl', '.bak', '.tmp')))


def _copy_file(src: Path, target: Path, clone) -> None:
    info = src.lstat()
    if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1:
        raise ValueError('staging input contains a link or non-regular file')
    # APFS clones share storage until a write, never inodes or source ACLs.
    # Both clonefile and the cross-volume fallback create exclusively.
    if clone(os.fsencode(src), os.fsencode(target), _CLONE_FLAGS):
        error = ctypes.get_errno()
        if error not in (errno.EXDEV, errno.ENOTSUP):
            raise OSError(error, 'cannot clone staging input')
        with open(src, 'rb', opener=_open_source) as stream, target.open('xb') as output:
            shutil.copyfileobj(stream, output, 1024 * 1024)
    target.chmod(0o700 if info.st_mode & 0o111 else 0o600)


def _copy_tree(src: Path, dst: Path, clone) -> None:
    """Copy only regular, independent files. Never follow source links."""
    dst.mkdir(mode=0o700)
    with os.scandir(src) as entries:
        for entry in entries:
            if _personal(src, entry.name):
                continue
            target = dst / entry.name
            if entry.is_dir(follow_symlinks=False):
                _copy_tree(Path(entry.path), target, clone)
            else:
                _copy_file(Path(entry.path), target, clone)


def _open_source(path, flags):
    return os.open(path, flags | os.O_NOFOLLOW)


def _verify(path: Path) -> None:
    result = subprocess.run(['/usr/bin/codesign', '--verify', '--strict', str(path)],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if result.returncode:
        raise ValueError('signature verification failed, use a clean signed package without user files')


def _require_file(path: Path) -> None:
    if not path.is_file() or not path.stat().st_size:
        raise ValueError('incomplete package, missing or empty ' + path.name)


def _module(folder: Path) -> Path:
    ini = folder / 'mod.ini'
    _require_file(ini)
    spec = configparser.ConfigParser(interpolation=None)
    spec.read_string(ini.read_text(encoding='utf-8-sig'))
    native = spec.get('Mod', 'Native', fallback='')
    if not re.fullmatch(r'[A-Za-z0-9_-]+', native):
        raise ValueError('invalid or missing native module name')
    module = folder / (native + '.dylib')
    _require_file(module)
    return module


def _config(role: str, ai: bool) -> str:
    mods = f'[Mods]\n{_AOC} = 1\n'
    if ai:
        mods += f'{_AI} = 1\n'
    return (mods + f'\n[Game]\nPlayer Name = Test{role.title()}\n'
            'Full Screen = 0\nGame Window Width = 800\nGame Window Height = 600\n'
            'Game Bit Depth = 32\nSkip Intro Movies = 1\n'
            'Min PTs per Second = 20\nMax PTs per Second = 20\n')


def _peer(app: Path, root: Path, ai: bool, clone) -> dict[str, str]:
    bundle = root / 'Game.app'
    _copy_tree(app, bundle, clone)
    # Check the filtered copy before using anything from it. A signature
    # sealing personal state cannot be preserved and is refused.
    _verify(bundle)
    contents = bundle / 'Contents'
    with (contents / 'Info.plist').open('rb') as stream:
        program = plistlib.load(stream)['CFBundleExecutable']
    if program != 'empire-earth':
        raise ValueError('expected the Empire Earth host executable')
    exe = contents / 'MacOS' / program
    _require_file(exe)
    if not os.access(exe, os.X_OK):
        raise ValueError('host is not executable')
    resources = contents / 'Resources'
    data = root / 'data'
    config = root / 'config.ini'
    paths = dict(exe=exe, data=data, home=root / 'home', tmp=root / 'tmp', out=root / 'out', config=config)
    for key in ('data', 'home', 'tmp', 'out'):
        paths[key].mkdir(mode=0o700)
    for name in ('Data', 'Strings', 'Language'):
        if name == 'Data' or (resources / name).is_dir():
            _copy_tree(resources / name, data / name, clone)
    for name in ('WONLobby.cfg', 'zzWONVersion.cfg'):
        if (resources / name).exists():
            _copy_file(resources / name, data / name, clone)
    if not any(p.is_file() and p.stat().st_size for p in (data / 'Data').rglob('*')):
        raise ValueError('empty game Data')
    (data / 'Data' / 'Saved Games').mkdir(mode=0o700)
    (data / 'Users').mkdir(mode=0o700)
    (data / 'Mods').mkdir(mode=0o700)
    for name in ([_AOC, _AI] if ai else [_AOC]):
        mod = data / 'Mods' / name
        _copy_tree(resources / 'Mods' / name, mod, clone)
        module = _module(mod)
        _verify(module)
        # PlatPathGetDataRoot and native module lookup use PLAT_MAX_PATH.
        if len(os.fsencode(module)) >= 260:
            raise ValueError('use a shorter staging path for the engine')
    _require_file(data / 'Mods' / _AOC / 'data.lua')
    with config.open('x', encoding='ascii') as stream:
        stream.write(_config(root.name, ai))
    config.chmod(0o600)
    return {key: str(path) for key, path in paths.items()}


def stage(app: Path, out: Path, ai: bool) -> dict[str, dict[str, str]]:
    """Create host and client exclusively under out. Refuse existing peer paths."""
    if sys.platform != 'darwin':
        raise RuntimeError('macOS staging requires clonefile and codesign')
    if type(ai) is not bool:
        raise TypeError('ai must be a boolean')
    if app.is_symlink() or not app.is_dir() or app.suffix != '.app':
        raise ValueError('expected a real .app directory')
    app = app.resolve(strict=True)
    if out.is_symlink():
        raise ValueError('staging destination cannot be a symlink')
    out = out.resolve()
    # Resolve spelling aliases on case-insensitive volumes too. Never
    # create out (or clean up a failed attempt) inside the input.
    if (out.is_relative_to(app) or app.is_relative_to(out)
            or any(parent.exists() and parent.samefile(app) for parent in (out, *out.parents))):
        raise ValueError('use disjoint package and staging directories')
    clone = ctypes.CDLL(None, use_errno=True).clonefile
    clone.argtypes = (ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32)
    clone.restype = ctypes.c_int
    created = []
    try:
        if not out.exists():
            out.mkdir(mode=0o700)
            created.append(out)
        for role in ('host', 'client'):
            peer = out / role
            peer.mkdir(mode=0o700)
            created.append(peer)
        host = _peer(app, out / 'host', ai, clone)
        # Both peers derive from the same verified snapshot.
        client = _peer(out / 'host/Game.app', out / 'client', ai, clone)
        return {'host': host, 'client': client}
    except BaseException:
        for path in reversed(created):
            if path == out:
                path.rmdir()
            else:
                shutil.rmtree(path)
        raise
