#!/usr/bin/env python3
"""Checks tools/map/map.json against the original, and decodes every item.

usage: check.py

Writes pictures and fonts as PNGs, and texts, tables and tunes as text, to build/map/items/.
It stops when an item is outside the file, a text does not end in it, a tune has no end, a
pointer of a table leads to nothing, or two items share bytes that cannot be both. Then it
lists the ranges of the file that are in no item.
"""
import json
import os
import sys

import orig

OUT = os.path.join(orig.OUT, 'items')
ITEMS = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map.json')))
WHITE, BLACK = (255, 255, 255), (0, 0, 0)
# tables of addresses: which day, name, how the entries are used
POINTERS = {'runner/legs': 'pose', 'runner/tops': 'pose', 'boards/pictures': 'pose', 'runner/javelin': 'pose', 'vault/tops': 'pose', 'shot/top': 'pose'}
# a pose's pictures start one size after its base for the first phase
PHASES = range(1, 9)


def fail(item, text):
    sys.exit('%s: %s' % (item['id'], text))


def bitmap(data, w, h, right_first):
    return [[WHITE if data[((w - 1 - (x >> 3)) if right_first else x >> 3) * h * 8 + y] >> (7 - (x & 7)) & 1 else BLACK for x in range(w * 8)]
            for y in range(h * 8)]


def write(item, text):
    path = os.path.join(OUT, item['id'].replace('/', '_') + '.txt')
    with open(path, 'w') as f:
        f.write(text + '\n')


def main():
    os.makedirs(OUT, exist_ok=True)
    owner, places, seen = {}, {}, set()
    for item in ITEMS:
        if item['id'] in seen:
            fail(item, 'is there twice')
        seen.add(item['id'])
        data = b''
        for piece in item['pieces']:
            a, n = piece['offset'], piece['length']
            if a < 0 or a + n > len(orig.TAP):
                fail(item, 'is outside the file')
            data += orig.TAP[a:a + n]
            for i in range(a, a + n):
                owner.setdefault(i, []).append(item)
        if 'address' in item:
            places[(item['id'][:4], int(item['address'], 16))] = item
        kind = item['kind']
        png = os.path.join(OUT, item['id'].replace('/', '_') + '.png')
        if kind == 'screen':
            orig.png(png, orig.screen_rows(data))
        elif kind == 'pose':
            orig.png(png, bitmap(data, item['w'], item['h'], True), 4)
        elif kind == 'crowd':
            orig.png(png, bitmap(data, 8, 2, False), 4)
        elif kind == 'font':
            orig.png(png, bitmap(data, len(data) // 8, 1, False), 4)
        elif kind == 'text':
            if data[-1] != 0xFF or 0xFF in data[:-1]:
                fail(item, 'does not end where the item does')
            write(item, 'place %d %d, codes %s' % (data[0], data[1], data[2:-1].hex(' ')))
        elif kind == 'tune':
            notes = [data[i] | data[i + 1] << 8 for i in range(0, len(data) - 1, 2)]
            pairs = [(notes[i], notes[i + 1] if i + 1 < len(notes) else 0) for i in range(0, len(notes), 2)]
            if pairs[-1][0] != 0 or any(not p for p, _ in pairs[:-1]):
                fail(item, 'does not end with a pitch of 0')
            seconds = sum(p * (n >> 1) * 85 for p, n in pairs) / 3.5e6
            write(item, '%.2f s\n' % seconds + '\n'.join('%6.0f Hz for %d' % (3.5e6 / 85 / p / 2, n >> 1) for p, n in pairs[:-1]))
        elif kind != 'code':
            write(item, data.hex(' '))
    # the tables of addresses lead to pictures
    for item in ITEMS:
        name = item['id'][5:]
        if POINTERS.get(name) != 'pose':
            continue
        day, a = int(item['id'][3]), item['pieces'][0]
        data = orig.TAP[a['offset']:a['offset'] + a['length']]
        for i in range(0, len(data) - 1, 2):
            base = data[i] | data[i + 1] << 8
            if base >> 8 == 0xFF or not base:
                continue
            if not any((item['id'][:4], base + w * h * 8 * p) in places for p in PHASES for w, h in ((3, 3), (4, 3), (5, 3), (7, 2))):
                fail(item, 'entry %d, 0x%04X on day %d, leads to no picture' % (i // 2, base, day))
    # what shares bytes: pictures in other phases, and code beside nothing
    for i, them in owner.items():
        kinds = {x['kind'] for x in them}
        if 'code' in kinds and len(them) > 1:
            fail(them[1], 'shares byte %d with %s' % (i, them[0]['id']))
    free, start = [], None
    for i in range(len(orig.TAP) + 1):
        if i < len(orig.TAP) and i not in owner:
            start = i if start is None else start
        elif start is not None:
            free.append((start, i - start))
            start = None
    print(len(ITEMS), 'items are right. In no item:')
    for a, n in free:
        day = 1 if a < orig.BLOCKS[2] else 2
        data = orig.TAP[a:a + n]
        print('  %6d %5d  day %d 0x%04X  %s' % (a, n, day, a - orig.BLOCKS[day] + orig.FIRST, 'zeros' if not any(data) else data[:12].hex(' ')))
    print(sum(n for _, n in free), 'bytes')


if __name__ == '__main__':
    main()
