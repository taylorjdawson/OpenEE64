"""Synthetic installs through the real archive reader and the mod's file resolver."""
from argparse import Namespace
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import data_mod


def archive(folder, files):
    names = [name.encode('ascii') + b'\0' for name in files]
    fat = 4 + sum(16 + len(name) for name in names)
    offset = 16 + fat
    raw = struct.pack('<4I', 0x73736172, 1, 0, fat)
    for name, data in zip(names, files.values()):
        raw += struct.pack('<I', len(name)) + name + struct.pack('<3i', offset, offset + len(data), len(data))
        offset += len(data)
    (folder / 'data.ssa').write_bytes(raw + bytes(4) + b''.join(files.values()))


def read(places, name):
    return data_mod.find_place(places, name).read(name)


with tempfile.TemporaryDirectory() as work:
    base, aoc = Path(work) / 'base', Path(work) / 'expansion'
    for root in [base, aoc]:
        (root / 'Data/db').mkdir(parents=True)
        (root / 'Data/db/dbworld.dat').write_bytes(b'patch')
        (root / 'Data/both').write_bytes(root.name.encode())
    (base / 'Data/Clash').write_bytes(b'base loose')
    (base / 'Data/other').write_bytes(b'base loose')
    archive(aoc / 'Data', {'clash': b'expansion packed', 'both': b'packed', 'db\\dbworld.dat': b'95'})
    archive(base / 'Data', {'other': b'base packed', 'old': b'base only', 'db\\dbworld.dat': b'84'})
    args = Namespace(data=None, game=aoc, base=base)
    normal, _, _ = data_mod.file_places(args)
    assert read(normal, 'clash') == b'base loose'
    args.aoc_data_order = True
    selected, original, source = data_mod.file_places(args)
    assert 'first' in source
    assert read(selected, 'clash') == b'expansion packed'
    for places in (selected, normal):
        assert read(places, 'both') == b'expansion'
        assert read(places, 'other') == b'base loose'
        assert read(places, 'old') == b'base only'
        assert read(places, 'db\\dbworld.dat') == b'95'
    assert read(original, 'db\\dbworld.dat') == b'84'
    dest = Path(work) / 'out'
    result = subprocess.run([sys.executable, '-IB', ROOT / 'tools/data_mod.py', 'make', dest,
                             '--aoc-data-order', '--data', work], capture_output=True, text=True)
    assert result.returncode == 2 and 'before their files are merged' in result.stderr and not dest.exists()
print('PASS default order, opt-in AoC priority, root fallbacks, loose patch exclusion and merged-tree refusal')
