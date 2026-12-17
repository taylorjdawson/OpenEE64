"""Decode one closed OpenEE64 trace, or compare two from one matched run."""
import argparse
from pathlib import Path
import struct
import sys
from typing import NamedTuple


class Event(NamedTuple):
    seq: int
    mono_ns: int
    wall_ns: int
    magic: int
    kind: int
    tick: int
    dropped: int
    a: int
    b: int
    c: int
    d: int
    e: int
    checksum: int


FORMAT = struct.Struct("<QQQ10I")
NAMES = dict(enumerate("tick local peer connect connect_result disconnect disconnect_result "
                       "timeout load_begin load_end save_begin save_end bad_link".split(), 1))
NAMES.update(enumerate("reset invalidate free_node owner_insert owner_remove tile_link "
                       "tile_unlink resort".split(), 32))


class Events(list):
    damaged = 0


def read(path):
    records = Events()
    damaged = 0
    with path.open("rb") as stream:
        for _ in range(131072):
            raw = stream.read(FORMAT.size)
            if not raw:
                break
            if len(raw) != FORMAT.size:
                damaged += 1
                break
            if not any(raw):
                continue  # sparse region
            event = Event(*FORMAT.unpack(raw))
            digest = 2166136261
            for byte in raw[:-4]:
                digest = ((digest ^ byte) * 16777619) & 0xffffffff
            if event.magic != 0x31544545 or digest != event.checksum or event.kind not in NAMES:
                damaged += 1
                continue
            records.append(event)
        if stream.read(1):
            raise ValueError("file exceeds v1 capacity")
    if not records:
        raise ValueError("no intact v1 records")
    records.sort()
    records.damaged = damaged
    print(f"{path.name} retained={len(records)} damaged={damaged} "
          f"dropped={records[-1].dropped & 0x7fffffff} summary_loss={records[-1].dropped >> 31} last_sequence={records[-1].seq}", file=sys.stderr)
    return records


def index(events, kind):
    result = {}
    for event in events:
        if event.kind == kind:
            key = event.a
            if key in result or (result and key < next(reversed(result))):
                raise ValueError(f"ambiguous {NAMES[kind]} sequence at {key}, use a single match")
            result[key] = event
    return result


def compare(left, right):
    mismatch = False
    gaps = any(events.damaged or events[-1].dropped >> 31 for events in (left, right))
    if gaps:
        print("Damaged records or dropped summary events")
    for kind, label, fields in [(1, "physics tick", ("seed", "draws", "inputs", "digest")),
                                (2, "checksum CT", ("checksum",))]:
        a, b = index(left, kind), index(right, kind)
        common = sorted(a.keys() & b.keys())
        if not common:
            if kind == 1:
                raise ValueError("no shared physics ticks")
            print("No shared local checksum samples")
            gaps |= bool(a or b)
            continue
        first, last = common[0], common[-1]
        print(f"{label} {first}..{last}, {len(common)} shared, {len(a.keys() ^ b.keys())} unpaired")
        gaps |= a.keys() != b.keys()
        if kind == 1 and len(common) != last - first + 1:
            print("Gap inside shared physics interval")
            gaps = True
        for key in common:
            diff = [f"{name} {x} vs {y}" for name, x, y in zip(fields, a[key][8:], b[key][8:]) if x != y]
            if diff:
                print(f"First observed difference at {label} {key}: {', '.join(diff)}")
                mismatch = True
                break
    if not mismatch:
        print("No difference in shared samples")
    return 1 if mismatch else 2 if gaps else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("left", type=Path)
    parser.add_argument("right", type=Path, nargs="?")
    args = parser.parse_args()
    try:
        left = read(args.left)
        if args.right:
            return compare(left, read(args.right))
        print("seq mono_ns wall_ns event tick dropped a b c d e")
        for event in left:
            print(*event[:3], NAMES[event.kind], event.tick, event.dropped & 0x7fffffff, *event[7:-1])
    except (OSError, ValueError) as error:
        parser.error(str(error))
    return 0


if __name__ == "__main__":
    sys.exit(main())
