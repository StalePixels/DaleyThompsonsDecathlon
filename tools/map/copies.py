#!/usr/bin/env python3
"""Finds every copy of every pose in both days, and writes them to poses.json.

usage: copies.py

The original keeps a picture again for each phase, moved by 2 pixels. This program moves
the first picture of each pose to every place in its cells where all of it is inside, and
looks for those bytes in the memory of each day.
"""
import json
import os

import orig

PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'poses.json')


def main():
    poses = json.load(open(PATH))
    mem = {day: bytes(orig.day(day)[0]) for day in (1, 2)}
    more = 0
    for p in poses:
        w, h, a = p['w'], p['h'], int(p['address'], 16)
        data = mem[p['day']][a:a + w * h * 8]
        # a row as one number, the left pixel first: the columns go from right to left
        rows = [sum(data[(w - 1 - c) * h * 8 + y] << 8 * (w - 1 - c) for c in range(w)) for y in range(h * 8)]
        every = 0
        for r in rows:
            every |= r
        same = {(d, b): (d, b, dx, dy) for d, b, dx, dy in p['same']}
        for dx in range(-w * 8 + 1, w * 8):
            if (every >> dx if dx >= 0 else every << -dx) >> (w * 8) or dx > 0 and every & (1 << dx) - 1:
                continue
            moved = [r >> dx if dx >= 0 else r << -dx for r in rows]
            want = bytes(moved[y] >> 8 * (w - 1 - c) & 255 for c in range(w - 1, -1, -1) for y in range(h * 8))
            for day in (1, 2):
                b = mem[day].find(want, 0xB000)
                while b >= 0:
                    key = (day, '0x%04X' % b)
                    if key not in same:
                        same[key] = key + (dx, 0)
                        more += 1
                    b = mem[day].find(want, b + 1)
        p['same'] = [list(s) for s in sorted(same.values())]
    with open(PATH, 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(p) for p in poses) + '\n]\n')
    print(more, 'more copies,', sum(len(p['same']) for p in poses), 'in all')


if __name__ == '__main__':
    main()
