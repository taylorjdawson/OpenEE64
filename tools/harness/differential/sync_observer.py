"""Decode test-only classic opening observations. No engine or plan access.

For a pre-run design, pass independent build and expected settings records plus
the PT rate. Prints the expected manifest digest only. See SYNC_OBSERVERS.md.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys


def sha(data):
    return hashlib.sha256(data).hexdigest()


def canonical(value):
    return (json.dumps(value, sort_keys=True, separators=(',', ':')) + '\n').encode('ascii')


def check(condition):
    if not condition:
        raise ValueError('incomplete or inconsistent execution evidence')


def unique(items):
    check(len(dict(items)) == len(items))
    return dict(items)


def build_record(raw):
    check(len(raw) <= 16384)
    build = json.loads(raw.decode('utf-8'), object_pairs_hook=unique)
    pins = ('engine_revision', 'aoc_revision')
    hashes = ('host_sha256', 'module_sha256', 'data_sha256', 'overrides_sha256')
    check(isinstance(build, dict) and build.keys() == {'schema', *pins, *hashes})
    check(build['schema'] == 'classic-build-v1')
    for key in (*pins, *hashes):
        value = build[key]
        length = 40 if key in pins else 64
        check(isinstance(value, str) and len(value) == length and re.fullmatch('[0-9a-f]+', value)
              and value != sha(b'') and value != '0' * length)
    return build


def numbers(line, tag, count):
    fields = line.split(b' ')
    check(fields[0] == tag and len(fields) == count + 1)
    check(all(re.fullmatch(rb'0|[1-9][0-9]{0,9}', v) for v in fields[1:]))
    return [int(v) for v in fields[1:]]


def effective(build, settings, rate):
    """Use the same encoding for an independently designed opening and loaded world."""
    check(1 <= rate <= 255 and settings.endswith(b'\n'))
    rows = iter(settings[:-1].split(b'\n'))
    generator, seed = None, None
    for attempt in range(11):
        index, value, connected = numbers(next(rows, b''), b'map', 3)
        check(connected in (0, 1) and value < 2**32)
        if attempt == 0:
            generator, seed = index, value
        check(index == generator)
        if connected:
            break
    check(connected)
    world = re.fullmatch(rb'world (-?[0-9]{1,10}) ([1-7]) (Continental|Planets Small)', next(rows, b''))
    check(world and -(2**31) <= int(world[1]) < 2**31 and int(world[1]) % 2**32 == seed)
    ai = int(world[2])
    rules = numbers(next(rows, b''), b'rules', 21)
    check(rules[0] > 0 and rules[2] <= rules[3] and 0 < rules[5] < 0x7f800000)
    check(all(x in (0, 1) for x in rules[11:]) and rules[15] == 0)
    for i in range(ai + 1):
        slot, kind, team, color, citizens = numbers(next(rows, b''), b'slot', 5)
        check(i == slot and kind == int(i == 0) and color < 16)
    names = set()
    overrides = hashlib.sha256()
    for row in rows:
        match = re.fullmatch(rb'override [012] ([!-~]{1,4096})', row)
        check(match and match[1] not in names)
        names.add(match[1])
        overrides.update(row + b'\n')
    check(1 <= len(names) <= 4096 and overrides.hexdigest() == build['overrides_sha256'])
    return canonical(dict(schema='classic-effective-v1', mode='classic', start='fresh', checksum_flags='0x7f',
                          engine_revision=build['engine_revision'], aoc_revision=build['aoc_revision'],
                          build_sha256=sha(canonical(build)), data_sha256=build['data_sha256'],
                          map=world[3].decode('ascii'), seed=int(world[1]), pt_rate=rate, ai_players=ai,
                          settings_sha256=sha(settings)))


def decode(raw, binding, build, first, last):
    """Reconcile actual communication turns, committed operations and PT callbacks."""
    check(first == 0 and last < 100000 and raw.endswith(b'\n') and len(raw) <= 4 * 1024**2)
    header = b'classic-execution-v1 ' + binding + b'\n'
    check(raw.startswith(header))
    offset = raw.index(b'\nturn ') + 1
    rate = None
    remaining = count = pt = 0
    commands = []
    frames = bytearray()
    for line in raw[offset:-1].split(b'\n'):
        check(pt <= last)
        if line.startswith(b'turn '):
            check(not remaining and not count)
            current, remaining, count = numbers(line, b'turn', 3)
            check(remaining <= 254 and count <= 4096 and (rate is None or rate == current))
            rate = current
        elif line in (b'shift 1', b'shift 0'):
            check(count > 0)
            # Host kSlotServer is the sole human in lobby slot 0. Shift execution
            # reads only the requested boolean. The wire game-time field is unused.
            operation = sha(line + b'\n')
            commands.append(f'{pt} drain 0 {len(commands)} {operation}\n'.encode())
            count -= 1
        else:
            check(remaining and not count and line == f'pt {pt}'.encode())
            frames.extend(f'{pt} {len(commands)}\n'.encode())
            frames.extend(b''.join(commands))
            commands.clear()
            pt += 1
            remaining -= 1
        check(len(frames) <= 8 * 1024**2 and len(commands) <= 4096)
    check(pt == last + 1 and rate is not None)
    manifest = effective(build, raw[len(header):offset], rate)
    return manifest, b'classic-applied-v1 ' + binding + b' ' + sha(manifest).encode() + b'\n' + frames


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    parser.add_argument('--settings', type=Path, required=True)
    parser.add_argument('--rate', type=int, required=True)
    args = parser.parse_args()
    try:
        with args.build.open('rb') as source:
            build = build_record(source.read(16385))
        with args.settings.open('rb') as source:
            settings = source.read(4 * 1024**2 + 1)
        check(len(settings) <= 4 * 1024**2)
        print(sha(effective(build, settings, args.rate)))
    except (OSError, ValueError, RecursionError):
        print('Invalid or incomplete design evidence', file=sys.stderr)
        return 2
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
