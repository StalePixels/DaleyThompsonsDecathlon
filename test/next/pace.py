#!/usr/bin/env python3
"""How fast each event runs on the Next: ticks of the rules and pictures in each second.

usage: pace.py [EVENT ...] [--release] [--sheet]

The rules must have 50 ticks in a second. One second can have less, for a new scene.
What a sound takes is not counted.
"""
import os
import sys
from concurrent.futures import ThreadPoolExecutor

from play import OUT, START, play, sheet

# event: day, number, seconds, keys, runs
EVENTS = {
    '100': (1, 0, 20, '', '5.8-18/3'),
    'long': (1, 1, 20, '8.4:S 8.75:-', '1-8/3'),
    'shot': (1, 2, 16, '5:S 5.6:-', '1-5/3'),
    'high': (1, 3, 16, '1:N 1.6:- 9.8:S 10.1:- 10.4:S 11.2:-', ''),
    '400': (1, 4, 20, '', '5.8-20/3'),
    'hurdles': (2, 5, 20, '', '6-20/3'),
    'vault': (2, 6, 16, '1:N 1.6:- 8.2:S 12.5:-', ''),
    'discus': (2, 7, 14, '1:N 1.6:- 5.0:S 5.6:-', ''),
    'javelin': (2, 8, 18, '6.2:S 6.9:-', '1-6.2/3'),
    '1500': (2, 9, 20, '6.5:N 20:-', ''),
}


def case(name):
    day, event, seconds, keys, run = EVENTS[name]
    snaps = ','.join('%.1f' % (seconds * (i + 1) / 12.5) for i in range(12)) if '--sheet' in sys.argv else ''
    folder, log, said = play('pace-' + name, day, event, seconds, keys, run, snaps, 'ticks+0:2 pictures+0:2 frames+0:1',
                             build='release' if '--release' in sys.argv else 'debug')
    if snaps:
        sheet(folder, os.path.join(OUT, 'pace-%s.png' % name))
    rows = []
    with open(log) as f:
        for line in f:
            w = line.split()
            if w[0][0].isdigit() and float(w[0]) >= START:
                rows.append((float(w[0]) - START, int(w[2][2:] + w[2][:2], 16), int(w[3][2:] + w[3][:2], 16), int(w[4], 16)))
    if not rows:
        return name, said[-300:], True
    ticks, made = [], []
    for s in range(int(seconds)):
        w = [r for r in rows if s <= r[0] <= s + 1]
        # frames stand still in a sound
        moved = sum((b[3] - a[3]) & 255 for a, b in zip(w, w[1:]))
        if moved > 40:
            ticks.append(((w[-1][1] - w[0][1]) & 0xFFFF) * 50 // moved)
            made.append(((w[-1][2] - w[0][2]) & 0xFFFF) * 50 // moved)
    return name, 'ticks %s\n%8s pictures %s' % (ticks, '', made), sorted(ticks)[1] < 47


if __name__ == '__main__':
    names = [a for a in sys.argv[1:] if a[0] != '-'] or list(EVENTS)
    bad = 0
    with ThreadPoolExecutor(5) as pool:
        for name, text, wrong in pool.map(case, names):
            print('%-8s %s%s' % (name, text, '   SLOW' if wrong else ''), flush=True)
            bad += wrong
    sys.exit(bad > 0)
