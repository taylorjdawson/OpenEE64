"""Offline macOS staging tests. No game processes or network access."""
import configparser
import ctypes
import errno
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from harness import mp_stage


def sign(path):
    # A synthetic bundle made from copies of a system executable. Neither
    # this executable nor either test module is ever run.
    subprocess.run(['/usr/bin/codesign', '--force', '--sign', '-', '--timestamp=none', str(path)],
                   check=True, capture_output=True)


@unittest.skipUnless(sys.platform == 'darwin', 'macOS signatures and filesystem required')
class Staging(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name).resolve()
        self.app = self.root / 'AI.app'
        self.out = self.root / 'private peers'
        contents = self.app / 'Contents'
        self.resources = contents / 'Resources'
        self.exe = contents / 'MacOS' / 'empire-earth'
        self.exe.parent.mkdir(parents=True)
        shutil.copyfile('/usr/bin/true', self.exe)
        self.exe.chmod(0o755)
        (contents / 'Info.plist').write_bytes(plistlib.dumps({
            'CFBundleExecutable': self.exe.name, 'CFBundleIdentifier': 'test.local.mp-stage',
            'CFBundlePackageType': 'APPL', 'CFBundleVersion': '1',
        }))
        self.asset = self.resources / 'Data/Db/dbobjects.dat'
        self.asset.parent.mkdir(parents=True)
        self.asset.write_bytes(b'synthetic')
        self.asset.chmod(0o444)
        self.mods = self.resources / 'Mods'
        for folder, stem in (('Art of Conquest', 'aoc'), ('Age of AI', 'ageofai')):
            mod = self.mods / folder
            mod.mkdir(parents=True)
            (mod / 'mod.ini').write_text(f'[Mod]\nNative = {stem}\n')
            module = mod / (stem + '.dylib')
            shutil.copyfile('/usr/bin/true', module)
            module.chmod(0o755)
            sign(module)
        aoc = self.mods / 'Art of Conquest'
        (aoc / 'data.lua').write_text('-- synthetic')
        (aoc / 'Data/Db').mkdir(parents=True)
        (aoc / 'Data/Db/dbcivpowers.dat').write_bytes(b'powers')
        (self.mods / 'Extra').mkdir()
        (self.mods / 'Extra/mod.ini').write_text('[Mod]\nDefaultOn = 1\n')
        sign(self.app)

    def test_private_peers(self):
        original = self.exe.read_bytes()
        peers = mp_stage.stage(self.app, self.out, True)
        self.assertEqual(set(peers), {'host', 'client'})
        names = set()
        for role, peer in peers.items():
            self.assertEqual(set(peer), {'exe', 'data', 'home', 'tmp', 'out', 'config'})
            for value in peer.values():
                self.assertIsInstance(value, str)
                path = Path(value)
                self.assertTrue(path.is_absolute() and path.exists() and path.is_relative_to(self.out / role))
                self.assertFalse(path.stat().st_mode & 0o077)
            config = configparser.ConfigParser()
            config.read(peer['config'])
            self.assertEqual(list(config['Mods'].items()), [('art of conquest', '1'), ('age of ai', '1')])
            for key, value in [('Full Screen', 0), ('Game Window Width', 800), ('Game Window Height', 600),
                               ('Skip Intro Movies', 1), ('Min PTs per Second', 20), ('Max PTs per Second', 20)]:
                self.assertEqual(config.getint('Game', key), value)
            names.add(config['Game']['Player Name'])
            data = Path(peer['data'])
            self.assertFalse((data / 'Mods/Extra').exists())
            self.assertEqual(Path(peer['exe']).read_bytes(), original)
            (data / 'Data/Saved Games/save.ees').write_text(role)
            (data / 'Mods/mods.log').write_text(role)
            mp_stage._verify(Path(peer['exe']).parents[2])
        self.assertEqual(len(names), 2)
        host, client = (Path(peers[r]['data']) / 'Data/Db/dbobjects.dat' for r in ('host', 'client'))
        host.write_bytes(b'host')
        self.assertEqual(client.read_bytes(), b'synthetic')
        client.write_bytes(b'client')
        self.assertEqual(host.read_bytes(), b'host')
        self.assertEqual(self.asset.read_bytes(), b'synthetic')
        self.assertEqual(self.asset.stat().st_mode & 0o777, 0o444)
        self.assertEqual(self.exe.read_bytes(), original)
        mp_stage._verify(self.app)
        with self.assertRaises(FileExistsError):
            mp_stage.stage(self.app, self.out, False)
        self.assertEqual(host.read_bytes(), b'host')

    def test_package_settings_and_empty_directories(self):
        static = {
            'WONLobby.cfg': b'lobby',
            'zzWONVersion.cfg': b'version',
            'Strings/en.txt': b'string',
            'Language/0409.txt': b'language',
            'Mods/Art of Conquest/Strings/en.txt': b'expansion',
            'Mods/Art of Conquest/config.ini': b'expansion settings',
            'Mods/Age of AI/config.ini': b'AI settings',
        }
        for name, payload in static.items():
            path = self.resources / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(payload)
        for name in ('Users/default', 'Data/Saved Games'):
            (self.resources / name).mkdir(parents=True)
        sign(self.app)
        peers = mp_stage.stage(self.app, self.out, True)
        for peer in peers.values():
            data = Path(peer['data'])
            for name, payload in static.items():
                self.assertEqual((data / name).read_bytes(), payload)
            self.assertEqual(list((data / 'Users').iterdir()), [])
            self.assertEqual(list((data / 'Data/Saved Games').iterdir()), [])
            self.assertFalse((data / 'config.ini').exists())
            mp_stage._verify(Path(peer['exe']).parents[2])
        mp_stage._verify(self.app)

    def test_no_ai_or_personal_inputs(self):
        shutil.rmtree(self.mods / 'Age of AI')
        sign(self.app)
        for name in ('Users/default/player', 'Data/Saved Games/one.ees', 'Data/Saved Games backup/file',
                     'Mods/History/session', 'Mods/mods.log', 'Data/record.EES', 'config.ini'):
            source = self.resources / name
            source.parent.mkdir(parents=True, exist_ok=True)
            source.write_text('private')
        peers = mp_stage.stage(self.app, self.out, False)
        for peer in peers.values():
            data = Path(peer['data'])
            self.assertEqual([m.name for m in (data / 'Mods').iterdir()], ['Art of Conquest'])
            self.assertNotIn('Age of AI', Path(peer['config']).read_text())
            for path in (data, Path(peer['exe']).parents[1] / 'Resources'):
                self.assertFalse(any(p.is_file() and p.read_bytes() == b'private' for p in path.rglob('*')))
        with self.assertRaises((ValueError, OSError)):
            mp_stage.stage(self.app, self.root / 'need-ai', True)
        self.assertFalse((self.root / 'need-ai').exists())

    def test_aoc_only_excludes_installed_ai(self):
        peers = mp_stage.stage(self.app, self.out, False)
        for peer in peers.values():
            self.assertFalse((Path(peer['data']) / 'Mods/Age of AI').exists())
            self.assertNotIn('Age of AI', Path(peer['config']).read_text())

    def test_missing_module(self):
        (self.mods / 'Age of AI/ageofai.dylib').unlink()
        sign(self.app)
        with self.assertRaisesRegex(ValueError, 'missing or empty'):
            mp_stage.stage(self.app, self.out, True)
        self.assertFalse(self.out.exists())

    def test_invalid_module_path(self):
        (self.mods / 'Art of Conquest/mod.ini').write_text('[Mod]\nNative = ../other\n')
        sign(self.app)
        with self.assertRaisesRegex(ValueError, 'native module'):
            mp_stage.stage(self.app, self.out, False)
        self.assertFalse(self.out.exists())

    def test_empty_data(self):
        self.asset.unlink()
        sign(self.app)
        with self.assertRaisesRegex(ValueError, 'empty game Data'):
            mp_stage.stage(self.app, self.out, False)
        self.assertFalse(self.out.exists())

    def test_bad_signature(self):
        (self.mods / 'Art of Conquest/data.lua').write_text('tampered')
        with self.assertRaisesRegex(ValueError, 'signature'):
            mp_stage.stage(self.app, self.out, False)
        self.assertFalse(self.out.exists())

    def test_sealed_personal_file(self):
        (self.resources / 'config.ini').write_text('private')
        sign(self.app)
        with self.assertRaisesRegex(ValueError, 'signature'):
            mp_stage.stage(self.app, self.out, False)
        self.assertFalse(self.out.exists())

    def test_disjoint_and_exclusive(self):
        with self.assertRaises(ValueError):
            mp_stage.stage(self.app, self.resources / 'peers', False)
        self.out.mkdir()
        sentinel = self.out / 'client'
        sentinel.symlink_to(self.app, target_is_directory=True)
        with self.assertRaises(FileExistsError):
            mp_stage.stage(self.app, self.out, True)
        self.assertFalse((self.out / 'host').exists())
        self.assertTrue(sentinel.is_symlink())
        self.assertTrue(self.exe.exists())

    def test_link_and_special_file(self):
        link = self.resources / 'Data/link'
        link.symlink_to(self.root, target_is_directory=True)
        with self.assertRaisesRegex(ValueError, 'link'):
            mp_stage.stage(self.app, self.out, False)
        self.assertFalse(self.out.exists())
        link.unlink()
        os.mkfifo(link)
        with self.assertRaisesRegex(ValueError, 'non-regular'):
            mp_stage.stage(self.app, self.out, False)
        self.assertFalse(self.out.exists())

    def test_cross_volume_copy(self):
        def cross_volume(*args):
            ctypes.set_errno(errno.EXDEV)
            return -1

        mp_stage._copy_tree(self.asset.parent, self.out, cross_volume)
        target = self.out / self.asset.name
        self.assertEqual(target.read_bytes(), self.asset.read_bytes())
        self.assertFalse(target.samefile(self.asset))

    def test_partial_failure(self):
        original = mp_stage._peer

        def fail_second(app, root, ai, clone):
            if root.name == 'client':
                raise OSError('synthetic failure')
            return original(app, root, ai, clone)

        self.out.mkdir()
        with mock.patch.object(mp_stage, '_peer', side_effect=fail_second), self.assertRaises(OSError):
            mp_stage.stage(self.app, self.out, False)
        self.assertEqual(list(self.out.iterdir()), [])


if __name__ == '__main__':
    unittest.main()
