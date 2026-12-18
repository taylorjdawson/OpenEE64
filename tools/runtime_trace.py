"""Validate closed macOS v2 or EES1 captures locally. Exit 2 overrides any observed difference."""
import argparse
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import struct
import sys

RECORD = struct.Struct("<Q14I")
MAGIC = 0x32544545
LIMIT = 524288
UNKNOWN = 0xffffffff
OBSERVATION = "observation only, no planned endpoints"
NAMES = ("header plan before after batch local input peer connect connect_result disconnect "
         "disconnect_result timeout save_begin save_end load_begin load_end no_progress footer").split()
WIDTH = [10, 5, 3, 3, 5, 3, 3, 3, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 8]


def integrity(raw):
    value = 2166136261
    for byte in raw:
        value = ((value ^ byte) * 16777619) & 0xffffffff
    return value


def contiguous(keys, start, end):
    return (bool(keys) and len(keys) == end - start + 1
            and all(key == start + i for i, key in enumerate(keys)))


class Capture:
    def __init__(self):
        self.errors = set()
        self.role = 0
        self.manifest = ()
        self.bounds = self.plan = ()
        self.observe = False
        self.steps = {}
        self.batches = {}
        self.local = {}
        self.peer = {}
        self.operations = []
        self.context = []
        self.counts = Counter()
        self.pending = None
        self.inputs = []
        self.current = None
        self.remaining = self.commands = 0
        self.next_pt = None
        self.last_ct = None
        self.last_pt = 0xffffffff
        self.last_event = None
        self.backlog = None
        self.footer = None

    def check(self, ok, reason):
        if not ok:
            self.errors.add(reason)

    def accept(self, index, raw):
        seq, magic, kind, pt, *data, check = RECORD.unpack(raw)
        if magic != MAGIC or kind >= len(NAMES) or integrity(raw[:-4]) != check:
            self.errors.add("damaged or unknown record")
            return
        name = NAMES[kind]
        self.check(seq == index, "sequence gap, reset or rotation")
        self.check(not any(data[WIDTH[kind]:]), "unknown fields")
        self.check(self.footer is None, "records after footer")
        self.counts[name] += 1
        if name != "footer":
            self.last_event = name
        a, b, c, d, e = data[:5]
        # Context events take their PT under the same producer gate as After.
        if 7 <= kind <= 17:
            self.check(pt == self.last_pt, "stale context boundary")
        if name == "header":
            self.observe = pt == a == UNKNOWN
            self.check(not self.observe, OBSERVATION)
            self.check(index == 0 and b in (1, 2) and (self.observe or pt <= a < UNKNOWN) and any(data[2:]),
                       "invalid header")
            self.next_pt = pt
            self.bounds, self.role, self.manifest = (pt, a), b, tuple(data[2:])
        elif name == "plan":
            self.check(index == 1 and a <= b and e == 31 and pt == 0, "invalid plan")
            self.plan = tuple(data[:4])
            self.check(not self.observe or self.plan == (UNKNOWN,)*4, "invalid observation plan")
        elif name == "footer":
            self.footer = data
            produced, lost = a + (b << 32), c + (d << 32)
            self.check(not lost and produced == index - 2 and 0 < e <= min(65536, produced),
                       "loss or invalid totals")
            self.check(pt == self.last_pt == data[5] and self.last_ct == data[6] and data[7] == 1,
                       "uncommitted tail")
        elif name == "batch":
            if self.observe and not self.batches:
                self.next_pt = pt
            self.check(a not in self.batches and b in (0, 1) and self.current is None,
                       "duplicate or misplaced CT")
            self.check(pt == self.next_pt and not self.commands and not self.remaining, "CT to PT mapping")
            self.backlog = e
            self.remaining, self.commands = c, d
            self.batches[a] = (pt, b, c)
            self.last_ct = a
        elif name == "local":
            self.check(a == self.last_ct and a not in self.local and a in self.batches
                       and self.batches[a][:2] == (pt, 1) and self.current is None,
                       "unpaired or duplicate local checksum")
            self.local[a] = (pt, b, c)
        elif name == "peer":
            self.check(self.role == 1 and (a, c) not in self.peer, "unexpected peer response")
            self.peer[a, c] = b
        elif name == "input":
            self.check(self.current is None and self.last_ct is not None and self.commands > 0
                       and self.batches[self.last_ct][0] == pt, "input ordering")
            self.commands -= 1
            if (a, b, c) != (256, 0, 0):
                self.check(a < 256 and b < 256 and c == len(self.inputs) + 1, "input ordinal")
                self.inputs.append((self.last_ct, a, b))
        elif name == "before":
            self.check(self.current is None and pt not in self.steps and c == len(self.inputs),
                       "duplicate PT or input count")
            self.check(pt == self.next_pt and self.remaining > 0 and not self.commands, "batch coverage")
            self.remaining -= 1
            self.current = pt
            self.steps[pt] = dict(inputs=self.inputs, seed=a, draws=b)
            self.inputs = []
        elif name == "after":
            if self.current is None or pt != self.current + 1 or c:
                self.errors.add("unpaired step")
            else:
                self.steps[self.current].update(after_seed=a, after_draws=b)
            self.current = None
            self.next_pt = self.last_pt = pt
        elif name.endswith(("_begin", "_end")):
            if name.endswith("_begin"):
                self.check(self.pending is None, "overlapping operations")
                self.pending = name[:-6]
            else:
                self.check(self.pending == name[:-4], "unpaired operation")
                self.pending = None
            self.operations.append((name, pt, a))
        else:
            if name.endswith("_result"):
                self.check(self.counts[name] <= self.counts[name[:-7]], "orphan connection result")
            self.context.append((name, pt, a))

    def finish(self):
        self.check(not self.commands and not self.remaining, "incomplete batch")
        self.check(bool(self.bounds and self.plan and self.footer), "missing header, plan or clean footer")
        self.check(self.current is None and not self.inputs and self.pending is None, "unfinished operation")
        if self.observe:
            for values, reason in ((self.steps, "PT coverage"), (self.batches, "CT coverage")):
                self.check(values and contiguous(values, next(iter(values)), next(reversed(values))), reason)
        elif self.bounds and self.plan:
            self.check(contiguous(self.steps, *self.bounds), "PT coverage")
            first, last, saves, loads = self.plan
            self.check(contiguous(self.batches, first, last), "CT coverage")
            self.check(self.counts["save_end"] == saves and self.counts["load_end"] == loads,
                       "save/load coverage")
        requested = [ct for ct, batch in self.batches.items() if batch[1]]
        self.check(bool(requested) and requested == list(self.local), "checksum coverage")
        slots = {v[2] for v in self.local.values()}
        self.check(len(slots) == 1, "local slot coverage")
        if self.role == 1:
            peers = {slot for ct, slot in self.peer}
            self.check(len(peers) == 2 and slots <= peers and
                       set(self.peer) == {(ct, s) for ct in requested for s in peers}, "server response coverage")
        for begin in ("connect", "disconnect"):
            self.check(self.counts[begin] == self.counts[begin + "_result"], "unfinished connection change")
        return self

    def report(self):
        # Allowlist only. Never echo paths, seeds, slots, manifests, inputs or checksums.
        print(f"steps={len(self.steps)} CTs={len(self.batches)} checksums={len(self.local)} "
              f"responses={len(self.peer)} saves={self.counts['save_end']} loads={self.counts['load_end']} "
              f"disconnects={self.counts['disconnect']} timeouts={self.counts['timeout']} "
              f"no_progress={self.counts['no_progress']}")
        if self.steps:
            print(f"observed pre-step PT {next(iter(self.steps))}..{next(reversed(self.steps))}, "
                  f"last completed PT {self.last_pt if self.last_pt != UNKNOWN else 'unknown'}")
        if self.batches:
            print(f"observed CT {next(iter(self.batches))}..{self.last_ct}")
        print(f"last event={self.last_event} pending={self.pending} last batch queue depth={self.backlog}")
        for name in ("timeout", "disconnect_result", "no_progress"):
            first = next((pt for kind, pt, _ in self.context if kind == name), None)
            if first is not None:
                print(f"first {name} near completed PT {first if first != 0xffffffff else 'unknown'}")
        for name in ("save_end", "load_end", "connect_result", "disconnect_result"):
            records = self.operations if name.endswith("_end") else self.context
            print(name, "nonzero results", sum(bool(code) for action, _, code in records if action == name))
        if self.footer:
            print(f"lost={self.footer[2] + (self.footer[3] << 32)} high_water={self.footer[4]}")
        else:
            print("Uncommitted tail, final loss unknown")
        for error in sorted(self.errors):
            print("Incomplete:", error)


SUMMARY_MAGIC = 0x31534545
BLOCK_STEPS = 1024
SUMMARY_LIMIT = 16 * 1024 * 1024
STATS, FINGERPRINT, SEAL = 19, 20, 21


class Summary:
    """EES1 stores block evidence only. Retain a readable prefix after a crash."""

    def __init__(self):
        self.errors = set()
        self.blocks = []
        self.role = 0
        self.identity = self.binding = None
        self.lost = self.peak = self.last_ct = None
        self.flags = 0

    def check(self, ok, reason):
        if not ok:
            self.errors.add(reason)

    def report(self):
        steps, batches, checks, inputs, saves, loads, disconnects, retries, pauses, events = self.totals()
        print(f"Summary only: blocks={len(self.blocks)} steps={steps} CTs={batches} checksums={checks} "
              f"broadcasts={inputs} saves={saves} loads={loads} disconnects={disconnects} "
              f"timeouts={retries} no_progress={pauses}")
        print(f"represented events={events}/{SUMMARY_LIMIT} accepted, high_water={self.peak}, "
              f"lost={self.lost if self.lost is not None else 'unknown'}")
        if self.blocks and steps:
            start = self.blocks[0][0]
            print(f"Retained PT boundaries {start}..{start+steps}")
        if self.last_ct is not None and batches:
            # A contiguous CT origin can only be inferred for a validated stream.
            if self.errors <= {OBSERVATION}:
                print(f"observed CT {self.last_ct+1-batches}..{self.last_ct}")
            else:
                print(f"last CT {self.last_ct}")
        if self.flags & 2:
            print("Observed server checksum disagreement")
        for error in sorted(self.errors):
            print("Incomplete:", error)

    def totals(self):
        return [sum(counts[i] for _, counts, _ in self.blocks) for i in range(10)]

    def lines(self):
        identity = digest("EES1", self.identity, self.binding)
        coverage = [(pt, counts[:3]) for pt, counts, _ in self.blocks]
        lines = [f"EES1 {self.role} {identity}", "coverage " + digest(identity, coverage),
                 "server " + digest(identity, self.flags & 2)]
        for pt, counts, value in self.blocks:
            lines.append(f"block {pt} {counts[0]} " + digest(identity, pt, counts[:6], value))
        return lines


def read_summary(stream):
    summary = Summary()
    check = summary.check
    index = 0

    def take(kind):
        nonlocal index
        raw = stream.read(RECORD.size)
        if len(raw) != RECORD.size:
            raise ValueError("partial or missing record")
        seq, magic, tag, pt, *data, checksum = RECORD.unpack(raw)
        if (seq != index or magic != SUMMARY_MAGIC or tag != kind or integrity(raw[:-4]) != checksum):
            raise ValueError("damage, rotation or sequence gap")
        index += 1
        return pt, data

    try:
        first, header = take(0)
        zero, plan = take(1)
        last, summary.role, *manifest = header
        first_ct, last_ct, saves, loads = plan[:4]
        observe = first == last == UNKNOWN
        check(not observe, OBSERVATION)
        check(not observe or plan[:4] == [UNKNOWN]*4, "invalid observation plan")
        check((observe or first <= last < UNKNOWN) and summary.role in (1, 2) and any(manifest)
              and first_ct <= last_ct and plan[4:] == [31, 0, 0, 0, 0, 0] and not zero, "header or plan")
        summary.identity = (first, last, manifest, plan)
        next_pt = first
        for _ in range(SUMMARY_LIMIT // BLOCK_STEPS + 1):
            pt, counts = take(STATS)
            key, fingerprint = take(FINGERPRINT)
            flags, dropped, *value = fingerprint
            steps, batches, checks, inputs, nsaves, nloads, _, _, _, events = counts
            if observe and not summary.blocks:
                next_pt = pt
            check(key == pt == next_pt and steps <= BLOCK_STEPS, "block boundaries")
            check(checks <= batches and events >= 2*steps + batches + checks + inputs
                  + nsaves + nloads + sum(counts[6:9]), "block counts")
            check(not dropped, "dropped events")
            check(flags & ~2 == 0 and flags & summary.flags == summary.flags, "stream validation or reply overflow")
            summary.flags = flags
            summary.blocks.append((pt, counts, value))
            next_pt += steps
            if steps < BLOCK_STEPS:
                break
        else:
            raise ValueError("summary capacity exceeded")
        end, seal = take(SEAL)
        responses, status, *summary.binding = seal
        completed, footer = take(18)
        if stream.read(1):
            raise ValueError("records after footer")
        steps, batches, checks, _, actual_saves, actual_loads, _, _, _, events = summary.totals()
        summary.last_ct = footer[6]
        check(steps and end == next_pt == completed == footer[5], "PT coverage")
        check(batches and batches <= summary.last_ct + 1, "CT coverage")
        if not observe:
            check(completed == last+1, "PT coverage")
            check(batches == last_ct-first_ct+1 and summary.last_ct == last_ct, "CT coverage")
            check((actual_saves, actual_loads) == (saves, loads), "save/load coverage")
        check(checks > 0 and responses == (2*checks if summary.role == 1 else 0), "response coverage")
        check(status == summary.flags and any(summary.binding), "invalid seal")
        produced = footer[0] + (footer[1] << 32)
        summary.lost = footer[2] + (footer[3] << 32)
        summary.peak = footer[4]
        check(not summary.lost and produced == events <= SUMMARY_LIMIT
              and 0 < summary.peak <= min(events, 65536) and footer[7:] == [1, 0, 0], "loss or uncommitted totals")
    except ValueError as error:
        summary.errors.add(str(error))
        summary.errors.add("uncommitted tail, final loss unknown")
    return summary


def compare_summaries(host, client):
    incomplete = bool(host.errors or client.errors)
    if ((host.role, client.role) != (1, 2) or host.identity != client.identity
            or host.binding != client.binding or len(host.blocks) != len(client.blocks)):
        print("Unpaired summary roles, plan, binding or block count")
        incomplete = True
    different = bool((host.flags | client.flags) & 2)
    reported = False
    for (pt, a, x), (key, b, y) in zip(host.blocks, client.blocks):
        if pt != key or a[:3] != b[:3]:
            incomplete = True
        if pt == key and a[0] == b[0] and (x != y or a[:6] != b[:6]) and not reported:
            print(f"Earliest observed unequal block starting at PT {pt} ({a[0]} steps)")
            reported = different = True
    if incomplete:
        print("Inconclusive")
        return 2
    print("Observed summary difference" if different else "Summary blocks agree, exact events unavailable")
    return int(different)


def read(path):
    capture = Capture()
    with path.open("rb") as stream:
        prefix = stream.read(12)
        stream.seek(0)
        if prefix[8:] == b"EES1":
            return read_summary(stream)
        for index in range(LIMIT):
            raw = stream.read(RECORD.size)
            if not raw:
                break
            if len(raw) != RECORD.size:
                capture.errors.add("partial record")
                break
            capture.accept(index, raw)
        if stream.read(1):
            capture.errors.add("oversized segment")
    return capture.finish()


def compare(left, right):
    if isinstance(left, Summary) and isinstance(right, Summary):
        return compare_summaries(left, right)
    if isinstance(left, Summary) or isinstance(right, Summary):
        print("Inconclusive: summary and event evidence cannot be mixed")
        return 2
    incomplete = bool(left.errors or right.errors)
    different = False
    if (left.role, right.role) != (1, 2) or (left.manifest, left.bounds, left.plan) != (
            right.manifest, right.bounds, right.plan):
        print("Unpaired roles, manifest or plan")
        incomplete = True
    for label, a, b in (("PT", left.steps, right.steps), ("CT batch", left.batches, right.batches),
                        ("CT checksum", {k: v[:2] for k, v in left.local.items()},
                         {k: v[:2] for k, v in right.local.items()}),
                        ("save/load event", dict(enumerate(left.operations)), dict(enumerate(right.operations)))):
        common = sorted(a.keys() & b.keys())
        if a.keys() != b.keys() or (not common and label != "save/load event"):
            print(f"{label} uneven or absent coverage")
            incomplete = True
        previous = None
        for key in common:
            if a[key] != b[key]:
                fields = [f for f in a[key] if a[key][f] != b[key].get(f)] if label == "PT" else []
                print(f"Earliest observed difference at {label} {key} {' '.join(fields)} "
                      f"(previous equal sample {previous})")
                different = True
                break
            previous = key
    expected = {}
    for side in (left, right):
        for ct, (_, checksum, slot) in side.local.items():
            if (ct, slot) in expected:
                incomplete = True
            expected[ct, slot] = checksum
    if left.peer.keys() != expected.keys():
        print("Unpaired server responses")
        incomplete = True
    for key in sorted(left.peer.keys() & expected.keys()):
        if left.peer[key] != expected[key]:
            print(f"Earliest observed server response difference at CT {key[0]}")
            different = True
            break
    if left.context != right.context:
        for kind in ("connect_result", "disconnect_result", "timeout", "no_progress"):
            def context(side):
                return [(pt, code) for name, pt, code in side.context if name == kind]
            if context(left) != context(right):
                print(f"Role-dependent {kind} context differs")
    if incomplete:
        print("Inconclusive")
        return 2
    print("Observed difference" if different else "Recorded simulation fields agree")
    return int(different)


def digest(*values):
    body = json.dumps(values, separators=(",", ":"), sort_keys=True).encode("ascii")
    return hashlib.sha256(b"OpenEE64/trace/v2/" + body).hexdigest()


def fingerprints(capture, detail):
    """Bind the client slot, plan and coverage. Only compare complete local captures."""
    slot = next(iter(capture.local.values()))[2]
    remote = slot
    if capture.role == 1:
        remote = next(s for _, s in capture.peer if s != slot)
    first, last = capture.bounds
    if detail is not None and (detail < first or detail > last or (detail-first) % 1024):
        raise ValueError("invalid block start")
    identity = digest("run", capture.manifest, capture.bounds, capture.plan, remote)
    lines = [f"v2 {capture.role} {identity}", "coverage " + digest(identity, list(capture.local)),
             "operations " + digest(identity, capture.operations)]

    def sample(ct):
        local = capture.local.get(ct)
        if local is None:
            return ()
        # Both observed server replies must equal the client's local sample.
        pt, value, _ = local
        if capture.role == 1:
            return pt, value, capture.peer[ct, slot], capture.peer[ct, remote]
        return pt, value, value, value

    cts = list(capture.batches)
    for i in range(0, len(cts), 1024):
        block = [(ct, capture.batches[ct], sample(ct)) for ct in cts[i:i+1024]]
        lines.append(f"CT {cts[i]} {len(block)} " + digest(identity, "CT", block))
    for start in range(first, last+1, 1024):
        block = [(k, capture.steps[k]) for k in range(start, min(start+1024, last+1))]
        lines.append(f"PT {start} {len(block)} " + digest(identity, "PT", block))
        if start == detail:
            for pt, values in block:
                for field, value in values.items():
                    lines.append(f"{pt} {field} " + digest(identity, "PT", pt, field, value))
    return lines


def private_summary(capture, path, detail=None, *, compare_peer=False):
    if capture.errors:
        print("Inconclusive, incomplete local evidence")
        return 2
    compact = isinstance(capture, Summary)
    if compact and detail is not None:
        print("Exact event detail unavailable in summary mode")
        return 2
    lines = capture.lines() if compact else fingerprints(capture, detail)
    if not compare_peer:
        fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
        with os.fdopen(fd, "w", encoding="ascii") as stream:
            stream.write("\n".join(lines) + "\n")
            stream.write("end " + digest(lines) + "\n")
        return 0
    with path.open("rb") as stream:
        data = stream.read(1024*1024)
        if stream.read(1):
            raise ValueError("oversized summary")
    peer = data.decode("ascii").splitlines()
    schema = "EES1" if compact else "v2"
    lines[0] = lines[0].replace(f"{schema} {capture.role} ", f"{schema} {3-capture.role} ")
    if (len(peer) != len(lines)+1 or peer[-1] != "end " + digest(peer[:-1])
            or peer[:2] != lines[:2]):
        print("Inconclusive, check summary integrity, roles, plan, coverage and detail selection")
        return 2
    differences = set()
    for local, other in zip(lines[2:], peer[2:]):
        key, _, value = other.rpartition(" ")
        if (key != local.rpartition(" ")[0] or len(value) != 64
                or any(ch not in "0123456789abcdef" for ch in value)):
            print("Inconclusive, damaged or unpaired summary")
            return 2
        stream = key.split()[0]
        if stream.isdigit():
            stream = "field"
        if local != other and stream not in differences:
            print("Earliest observed difference in", key)
            differences.add(stream)
    if not differences:
        print("Summary blocks agree, exact events unavailable" if compact else "Recorded simulation fields agree")
    return int(bool(differences))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("host", type=Path, help="single capture of either role, or host if paired")
    parser.add_argument("client", type=Path, nargs="?")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--blocks", type=Path, help="new private SHA-256 comparison file")
    modes.add_argument("--peer", type=Path, help="compare local capture to a private peer summary")
    parser.add_argument("--detail", type=int, help="include separate field hashes for a block starting at this PT")
    args = parser.parse_args()
    summary = args.blocks or args.peer
    if (summary and args.client) or (args.detail is not None and not summary):
        parser.error("--blocks or --peer requires one capture, optionally with --detail")
    try:
        left = read(args.host)
        left.report()
        if summary:
            return private_summary(left, summary, args.detail, compare_peer=bool(args.peer))
        if args.client:
            right = read(args.client)
            right.report()
            return compare(left, right)
        return 2 if left.errors else 0
    except (OSError, ValueError):
        print("Inconclusive: file I/O, encoding or block selection error")
        return 2


if __name__ == "__main__":
    sys.exit(main())
