#!/usr/bin/env python3
"""The rules on the Next beside the same rules on this computer, tick by tick.

usage: lockstep.py [CASE ...] [--release] [--sheet]

The computer's build is the one that test/rules compares with the original. The Next
gets the same keys at the same ticks, so speed, passes, digits and the rest must be
the same at each tick.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from play import OUT, ROOT, play, sheet

sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
import rules  # noqa: E402

HOST = os.path.join(rules.OUT, 'host')
WATCH = 'ticks+0:2 speed+0:1 passes+0:2 line_x+0:1 angle+0:1 digits+0:5 qualified+0:1'


def ours(name, day, number, keys, run, last):
    path = os.path.join(OUT, name + '.ticks')
    subprocess.run([HOST, rules.TAPE, str(day), str(number), keys, run, str(last)], env=dict(os.environ, DECATHLON_TICKS=path),
                   stdout=subprocess.DEVNULL)
    with open(path) as f:
        return {int(w[0]): w[1:] for w in map(str.split, f)}


def case(name):
    event, keys, run, last = rules.CASES[name]
    day, number, _, _ = rules.EVENTS[event]
    want = ours(name, day, number, keys, run, last)
    snaps = ','.join('%.1f' % (last / 50.0 * (i + 1) / 12.5) for i in range(12)) if '--sheet' in sys.argv else ''
    folder, log, said = play('lock-' + name, day, number, last / 50.0 + 1, keys, run, snaps, WATCH, by_tick=True,
                             build='release' if '--release' in sys.argv else 'debug')
    if snaps:
        sheet(folder, os.path.join(OUT, 'lock-%s.png' % name))
    same = wrong = 0
    first = ''
    base = None
    with open(log) as f:
        for line in f:
            w = line.split()
            if not w[0][0].isdigit() or float(w[0]) < 1000:
                continue
            tick = int(float(w[0])) - 1000
            if tick > min(last, max(want)) - 2:
                break
            got = [w[3], w[4][2:] + w[4][:2], w[5], w[6], w[7], str(int(w[8], 16))]
            near = [want[t] for t in (tick, tick + 1, tick - 1) if t in want]
            if got in near:
                same += 1
                continue
            # in the middle of a pass some of the values are already the next ones
            if near and all(any(got[i] == n[i] for n in near) for i in range(6)):
                same += 1
                continue
            wrong += 1
            first = first or 'tick %d: %s, here %s' % (tick, ' '.join(got), ' '.join(want.get(tick, ['none'])))
    return name, wrong == 0 and same > 100, '%d frames the same, %d not. %s' % (same, wrong, first)


if __name__ == '__main__':
    rules.build()
    os.makedirs(OUT, exist_ok=True)
    names = [a for a in sys.argv[1:] if a[0] != '-'] or [n for n in rules.CASES if n not in ('400', '1500')]
    bad = 0
    with ThreadPoolExecutor(6) as pool:
        for name, good, text in pool.map(case, names):
            print('%-12s %s %s' % (name, 'ok ' if good else 'BAD', text), flush=True)
            bad += not good
    sys.exit(bad > 0)
