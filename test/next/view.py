#!/usr/bin/env python3
"""Compares the sprites on the Next with the pictures of art/, pixel by pixel.

usage: view.py [CASE ...] [--release]

It plays cases of test/rules. When the things of the rules stand still, sprite memory
must have the picture of each at its place, the nearest on top, and nothing else. Lines
are drawn by the program, so they only count as something that can be there.
tools/poses.py png makes art/ again from the masks.
"""
import json
import os
import shutil
import sys
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

from play import OUT, ROOT, play

sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
import rules  # noqa: E402

CASES = ['100', 'long-win', 'shot-win', 'high-win', 'hurdles', 'vault-win', 'discus-win', 'javelin-win', 'long-still']
THING, SHOWN, PICTURE = 10, 32, 1
SAME, ART = {}, {}
for pose in json.load(open(os.path.join(ROOT, 'tools', 'map', 'poses.json'))):
    for day_, a_, dx_, _ in pose['same']:
        SAME[(day_, int(a_, 16))] = (pose['id'], dx_)


def art(name):
    if name not in ART:
        im = Image.open(os.path.join(ROOT, 'art', name + '.png'))
        ART[name] = (im.width, im.height, list(im.getdata()))
    return ART[name]


def expected(things, day):
    """Pixels of the poses, the first in the list of the view on top."""
    all_ = [things[i * THING:i * THING + THING] for i in range(SHOWN)]
    poses = [t for t in all_ if t[0] == PICTURE and t[7]]
    order = [t for t in poses if t[1] not in (4, 5)] + [t for t in poses if t[1] in (4, 5)]
    out = {}
    for t in reversed(order):
        x, y = int.from_bytes(t[3:5], 'little', signed=True), t[2]
        found = SAME.get((day, t[5] | t[6] << 8))
        if not found:
            continue
        w, h, px = art(found[0])
        for i, v in enumerate(px):
            sx, sy = x + found[1] + i % w, y + i // w
            if v & 15 != 3 and 0 <= sx < 256 and 0 <= sy < 192:
                out[(sx, sy)] = v
    return out


def shown(attributes, patterns):
    out, size = {}, len(attributes) // 128
    for n in range(127, -1, -1):
        a = attributes[n * size:n * size + size]
        if not a[3] & 128:
            continue
        x, y = a[0] | (a[2] & 1) << 8, a[1] | (a[4] & 1) << 8
        p = ((a[3] & 63) * 2 + (a[4] >> 6 & 1)) * 128
        for r in range(16):
            for c in range(16):
                v = patterns[p + r * 8 + c // 2]
                v = v & 15 if c & 1 else v >> 4
                sx, sy = x - 32 + c, y - 32 + r
                if v != 3 and 0 <= sx < 256 and 0 <= sy < 192:
                    out[(sx, sy)] = (a[2] >> 4) * 16 + v
    return out


def case(name):
    event, keys, run, last = rules.CASES[name]
    day, number, _, _ = rules.EVENTS[event]
    folder = os.path.join(OUT, 'view-' + name)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    play('view-' + name, day, number, last / 50.0, keys, run, by_tick=True, build='release' if '--release' in sys.argv else 'debug',
         more={'DECATHLON_VIEW': folder})
    looked = bad = pixels = 0
    first = ''
    for f in sorted(os.listdir(folder)):
        data = open(os.path.join(folder, f), 'rb').read()
        n = SHOWN * THING
        want, got = expected(data[:n], data[n]), shown(data[n + 1:-16384], data[-16384:])
        # group 3 has the lines too
        wrong = [p for p, v in want.items() if got.get(p) != v and (got.get(p, 0) >> 4 != 3 or p not in got)]
        wrong += [p for p, v in got.items() if p not in want and v >> 4 != 3]
        looked += 1
        pixels += len(want)
        if wrong:
            bad += 1
            first = first or 'picture %s: %d pixels, the first at %s' % (f, len(wrong), wrong[0])
    return name, bad == 0 and looked > 1, '%d pictures, %d pixels, %d pictures wrong. %s' % (looked, pixels, bad, first)


if __name__ == '__main__':
    bad = 0
    with ThreadPoolExecutor(5) as pool:
        for name, good, text in pool.map(case, [a for a in sys.argv[1:] if a[0] != '-'] or CASES):
            print('%-12s %s %s' % (name, 'ok ' if good else 'BAD', text), flush=True)
            bad += not good
    sys.exit(bad > 0)
