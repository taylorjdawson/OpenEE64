"""Compare two fresh native EE_TEST_SYNC logs, without opening either game.

EEPhysics::Tick calls EETestFixtureTick before incrementing mNumTicksDone.
mCurrentTick is a batch boundary, so it may repeat or jump. Inputs and lead
are wall-clock observations. The writer already subtracts the input count.
Only the default eight-column format is accepted. Use the same default flags
on both peers, since the file does not record flags or match identity.

GetOutOfSynchChecksum(false, 0x7f) covers more than the stock network request
(flags 1). It advances a 64x64 map window, sums visibility across players
and includes the presence of a unit's active group. The player's selection
list needs flag 0x200. Simple units add zero to the sum. Matching rows cover
only the sampled fields.

Live polls validate the bytes of the previous matched prefix and parse new
rows, including any outstanding tail. PASS applies only to that snapshot.
Call again with live=False after both writers finish for an independent scan.
"""
import argparse
from collections import deque
from contextlib import ExitStack
from functools import lru_cache
import hashlib
from itertools import zip_longest
import json
import os
from pathlib import Path
import re
import stat
import sys

FIELDS = ('ticks_done', 'current_tick', 'seed', 'units', 'checksum', 'continents', 'inputs', 'lead')
ROW = re.compile(rb'(\d+) (\d+) ([0-9a-fA-F]{8}) (\d+) ([0-9a-fA-F]{8}) ([0-9a-fA-F]{8}) (-?\d+) (-?\d+)\r?\n')


def _parse(line):
    match = ROW.fullmatch(line)
    if not match:
        return None
    row = tuple(int(value, 16 if i in (2, 4, 5) else 10) for i, value in enumerate(match.groups()))
    if max(row[0], row[1], row[3]) >= 1 << 64 or any(not -(1 << 63) <= n < 1 << 63 for n in row[6:]):
        return None
    return row


class _Log:
    def __init__(self, stack, path):
        self.count = self.offset = self.end = 0
        self.digest = hashlib.blake2b()
        self.problem = self.identity = None
        try:
            if not stat.S_ISREG(path.stat().st_mode):
                self.problem = 'not_regular'
                return
            self.file = stack.enter_context(path.open('rb'))
            info = os.fstat(self.file.fileno())
            self.identity = info.st_dev, info.st_ino
            self.end = info.st_size
        except FileNotFoundError:
            self.problem = 'missing'

    def resume(self, identity, offset, end, digest):
        # Verify all previously observed bytes, including a longer peer's
        # unpaired suffix. A truncated tail must never turn into a match.
        if identity is None:
            return True
        if identity != self.identity or end > self.end:
            return False
        for limit in (offset, end):
            while self.file.tell() < limit:
                data = self.file.read(min(65536, limit - self.file.tell()))
                if not data:
                    return False
                self.digest.update(data)
            if limit == offset:
                prefix = self.digest.copy()
        valid = self.digest.digest() == digest
        self.file.seek(offset)
        self.offset, self.digest = offset, prefix
        return valid

    def rows(self, count, current, live):
        if self.problem:
            return
        self.count = count
        while self.file.tell() < self.end:
            # Snapshot the size once, so an active writer cannot prolong a poll.
            line = self.file.readline(min(160, self.end - self.file.tell()))
            if live:
                self.digest.update(line)
            if not line:
                self.problem = 'truncated'
                return
            if not line.endswith(b'\n') and len(line) < 160:
                self.problem = 'partial'
                return
            row = _parse(line)
            if row is None:
                self.problem = 'malformed'
            elif row[0] != self.count:
                self.problem = 'bad_start' if not self.count else 'noncontiguous'
            elif row[1] < current:
                self.problem = 'current_tick_regressed'
            if self.problem:
                return
            current = row[1]
            self.count += 1
            yield row, line


@lru_cache(maxsize=1)
def _live_prefix(host, client):
    # One active pair per harness. No open file handles or full rows beyond context.
    return {}


def compare(host: Path, client: Path, min_ticks: int, live: bool = False) -> dict:
    """Compare complete paired rows from tick zero.

    common_ticks counts overlapping valid rows and matched_ticks counts the
    matching prefix. Live polls return PENDING for an unfinished or unequal
    tail, absent initial files or too few ticks. Use fresh paths per trial.
    """
    result = dict(result='FAIL', reason=None, common_ticks=0, matched_ticks=0, host_ticks=0,
                  client_ticks=0, first_divergence=None, timing_differences=dict(inputs=0, lead=0))
    if type(min_ticks) is not int or min_ticks <= 0:
        return dict(result, reason='invalid_min_ticks')
    try:
        paths = Path(host).absolute(), Path(client).absolute()
        if paths[0] == paths[1]:
            return dict(result, reason='same_file')
        cache = _live_prefix(*paths) if live else {}
        with ExitStack() as stack:
            logs = [_Log(stack, path) for path in paths]
            if logs[0].identity is not None and logs[0].identity == logs[1].identity:
                return dict(result, reason='same_file')
            if cache and not all(log.resume(*saved) for log, saved in zip(logs, cache['files'])):
                return dict(result, reason='prefix_changed')
            matched = cache.get('matched', 0)
            previous = deque(cache.get('previous', ()), maxlen=2)
            current = previous[-1]['host']['current_tick'] if previous else 0
            timing = result['timing_differences']
            timing.update(cache.get('timing', {}))
            first = None
            for a, b in zip_longest(*(log.rows(matched, current, live) for log in logs)):
                if a is None or b is None:
                    continue  # still validate the longer peer
                left, right = a[0], b[0]
                for i in (6, 7):
                    timing[FIELDS[i]] += left[i] != right[i]
                if first and left[0] > first['tick'] + 2:
                    continue
                pair = dict(host=dict(zip(FIELDS, left)), client=dict(zip(FIELDS, right)))
                if not first and left[:6] != right[:6]:
                    first = dict(tick=left[0], fields=[FIELDS[i] for i in range(6) if left[i] != right[i]],
                                 context=list(previous))
                if first:
                    first['context'].append(pair)
                else:
                    previous.append(pair)
                    matched += 1
                    if live:
                        logs[0].offset += len(a[1])
                        logs[1].offset += len(b[1])
            h, c = logs
            result.update(host_ticks=h.count, client_ticks=c.count, common_ticks=min(h.count, c.count),
                          matched_ticks=matched, first_divergence=first)
            problems = {side: log.problem for side, log in zip(('host', 'client'), logs) if log.problem}
            if problems:
                result['problems'] = problems
            if first:
                return dict(result, reason='divergence')
            if problems and (not live or set(problems.values()) - {'partial', 'missing'}):
                return dict(result, reason='invalid_evidence')
            if live:
                cache.update(files=[(log.identity, log.offset, log.end, log.digest.digest()) for log in logs],
                             matched=matched, timing=timing.copy(), previous=list(previous))
            reason = ('incomplete' if problems else 'unequal_tails' if h.count != c.count else
                      'too_short' if matched < min_ticks else None)
            if reason:
                return dict(result, result='PENDING' if live else 'FAIL', reason=reason)
            return dict(result, result='PASS')
    except OSError:
        return dict(result, reason='read_error')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('host', type=Path)
    parser.add_argument('client', type=Path)
    parser.add_argument('--min-ticks', type=int, required=True)
    parser.add_argument('--live', action='store_true')
    args = parser.parse_args()
    report = compare(args.host, args.client, args.min_ticks, args.live)
    print(json.dumps(report))
    return {'PASS': 0, 'FAIL': 1, 'PENDING': 2}[report['result']]


if __name__ == '__main__':
    sys.exit(main())
