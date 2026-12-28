#!/usr/bin/env python3
"""Writes tools/map/map.json, the list of what is where in DECATHLN.TAP.

usage: items.py

docs/map.md explains the items. Code comes from following it (dis.py), and the poses
from poses.json. The rest is the lists below. Addresses are those of the running game,
and each day has its own 48616 bytes from 0x4000.
"""
import json
import os
import subprocess
import sys

import orig

HERE = os.path.dirname(os.path.abspath(__file__))
# more ways into the code than the start: tables, addresses that the code writes in itself
ENTRIES = {
    1: '6a99 6f3e 6f26 6f59 6c74 6ce1 6bcd 7e01 aaa7 aaf7 5be6 78e8 7958 93e9 60f2 6119 6184 61ef 6216 6639 8292 86d5 7204 b2c0 b2c8 '
       '8cdc 8d30 8d3a 8d44 8d4e 8d5c 8d6a 8d74 8d85 8d96 8da7 8ded 8e05 6fc4 702a 7046 727c 9e36 a0bd a48f aa52',
    2: '6a99 6f3e 6f26 6f59 6c74 6ce1 6bcd 7e01 aaa7 aaf7 5be1 78e8 7958 91b2 614d 6174 61d5 622e 669b 8292 86d5 7204 b2c0 9c77 879a '
       '9262 6fc4 702a 7046 727c a616 aa4a'}
# name: address on each day, codes in the font, bytes for each letter
FONTS = {'wide': (0xEFE0, 0xEFE0, 26), 'thin': (0xF0B0, 0xF0B0, 26), 'small': (0xDE30, 0xDE30, 34), 'heavy': (0xDED0, 0xDED0, 11),
         'numbers': (0xDD90, 0xDD90, 20), 'dial': (0x62B5, 0x62CB, 11), 'commas': (0x85E6, 0x85E6, 2), 'ball': (0x9974, 0x9A43, 1)}
# texts that the program shows: place, codes, 0xFF. Both days have the first list
TEXTS = [0x75F5, 0x8350, 0x8591, 0x8612, 0x8616, 0x861A, 0x861E, 0x8622, 0x8633, 0x863D, 0x8645, 0x864F, 0x8656, 0x865F, 0x8668, 0x8671,
         0x8677, 0x867D, 0x8683, 0x868C, 0x8695, 0x869E, 0x86A7, 0x86B0, 0x86B9, 0xAC25, 0xAC39, 0xAC49, 0xAC58, 0xAC66, 0xAC70, 0xAC75, 0xAC84,
         0xAC8B, 0xAC92, 0xAC9A, 0xACA4, 0xACAE, 0xACB5, 0xACD4, 0xACE6]
TITLE = [0x62AD, 0x62B1, 0x630D, 0x6313, 0x6319, 0x631F, 0x6323, 0x6399, 0x63A1, 0x63AC, 0x63B0, 0x63B4, 0x63B8, 0x63BC, 0x63C0, 0x63C4, 0x63C8,
         0x63D3, 0x63E8, 0x63FB, 0x6410, 0x6417, 0x6424] + [0x6244 + 4 * i for i in range(26)]
MORE = {1: [0x66B4, 0x66E7, 0x66ED, 0x66F6, 0x6702, 0x670E, 0x671A, 0x6720, 0x6726, 0x672A, 0x6735, 0x9930, 0x993C, 0x9944, 0xAF12, 0xAF16,
            0xAF1A, 0xAF1E, 0xAF2A, 0xAF37, 0xAF3E],
        2: [0x6716, 0x6749, 0x674F, 0x6759, 0x6762, 0x6770, 0x6779, 0x6783, 0x678A, 0x6790, 0x6794, 0x679F, 0x9A07, 0x9A14, 0x9A1C, 0xAF02,
            0xAF06, 0xAF0A, 0xAF0E, 0xAF1A, 0xAF27, 0xAF2E]}
# tables: name, address, length
TABLES = {
    0: [('sprite/movers', 0x6900, 256), ('runner/legs', 0x760D, 26), ('runner/tops', 0x7627, 18), ('speed/strides', 0x7707, 19),
        ('boards/pictures', 0x85E0, 6), ('movers/first', 0x8399, 144), ('movers/run', 0x8598, 16), ('movers/stand', 0x85A8, 16),
        ('movers/foul', 0x85B8, 32), ('javelin/carried', 0x8431, 4), ('javelin/paths', 0x8435, 18), ('javelin/steps', 0x8447, 331),
        ('runner/javelin', 0x86C0, 18), ('player/name', 0x86D2, 3), ('records/panel', 0x831F, 6), ('hurdles/down', 0xAB84, 32),
        ('hurdles/over', 0xABA4, 16), ('hurdles/hurdle', 0xABB4, 32), ('race/runner', 0xABD4, 32), ('race/crouch', 0xAC0D, 16),
        ('race/gunner', 0xAC29, 16), ('race/end', 0xAD00, 32), ('race/bands', 0xABF4, 25), ('field/bands', 0x85F6, 28), ('tune/board', 0xB11C, 0), ('lines/ways', 0x75FD, 16), ('lines/panel', 0x8358, 60), ('panel/numbers', 0x771A, 60), ('limits/units', 0x8325, 10), ('track/mark', 0x8429, 8),
        ('boards/order', 0x85D8, 8), ('foul/tops', 0x8314, 4), ('speed/bar', 0xACBE, 22), ('race/retired', 0xACF0, 16), ('names/shift', 0x7067, 25)],
    1: [('controls/names', 0xAEE1, 40), ('controls/ways', 0xAFB7, 44), ('speed/joystick', 0xB09C, 20), ('tune/podium', 0xB1D0, 0),
        ('long/steps', 0x9051, 70), ('long/angles', 0x9097, 16), ('long/tuck', 0x90A7, 16), ('long/land', 0x90B7, 32), ('long/bands', 0x90D7, 34),
        ('long/judge', 0x9041, 16), ('end/despair', 0x8FE1, 48), ('end/cheer', 0x9011, 48), ('high/bands', 0x9958, 28), ('high/turns', 0x9948, 16),
        ('shot/top', 0x9DE5, 18), ('shot/shot', 0x9DF7, 32), ('shot/runner', 0x9E17, 16), ('demo/order', 0x6850, 10), ('title/logo', 0x6373, 16),
        ('title/bands', 0x6383, 22), ('names/places', 0x632B, 57), ('records/100', 0x67A1, 35), ('records/long', 0x67C4, 35), ('records/shot', 0x67E7, 35),
        ('records/high', 0x680A, 35), ('records/400', 0x682D, 35), ('podium/boxes', 0x66C2, 37)],
    2: [('controls/names', 0xAED4, 40), ('controls/ways', 0xAFA1, 44), ('tune/podium', 0xC028, 0), ('end/despair', 0x9DCD, 48),
        ('end/cheer', 0x9DFD, 45), ('vault/tops', 0x99F9, 14), ('vault/bands', 0x9A30, 19), ('vault/poses', 0x9A4C, 112), ('vault/straight', 0x9ABC, 21),
        ('vault/runs', 0x9AD1, 102), ('vault/ways', 0x9B37, 33), ('vault/bends', 0x9B58, 91), ('vault/lowers', 0x9BB3, 26), ('discus/arcs', 0x8CFF, 35),
        ('discus/bands-far', 0x8D22, 7), ('discus/lines', 0x8D29, 29), ('discus/movers', 0x8D47, 48), ('discus/bands', 0x8D77, 16),
        ('discus/runs', 0x8D90, 104), ('discus/lines-far', 0x8E2E, 11), ('demo/order', 0x68BC, 8), ('title/logo', 0x6389, 16), ('title/bands', 0x6399, 22),
        ('names/places', 0x6341, 57), ('records/hurdles', 0x680B, 35), ('records/vault', 0x682E, 35), ('records/discus', 0x6851, 35),
        ('records/javelin', 0x6874, 35), ('records/1500', 0x6899, 35), ('podium/boxes', 0x6724, 37)]}
LOGO = {1: 0xB9E8, 2: 0xB720}
CROWD = {1: (0xDF40, 0xF7A8), 2: (0xDF40, 0xF3E0)}


def code_ranges(day):
    subprocess.run([sys.executable, '-B', os.path.join(HERE, 'dis.py'), str(day)] + ENTRIES[day].split(), check=True, stdout=subprocess.DEVNULL)
    out = []
    with open(os.path.join(orig.OUT, 'day%d.lst' % day)) as f:
        for line in f:
            if line.startswith('; references'):
                break
            if line[:2] == '  ' and line[2] != ' ':
                a, n = int(line[2:6], 16), len(line[8:20].split()[0]) // 2
                if out and out[-1][1] == a:
                    out[-1][1] = a + n
                else:
                    out.append([a, a + n])
    return out


def main():
    items = []

    def add(day, name, kind, a, n, **more):
        items.append(dict({'id': 'day%d/%s' % (day, name), 'kind': kind, 'pieces': [{'file': 1, 'offset': orig.BLOCKS[day] + a - orig.FIRST, 'length': n}],
                           'address': '0x%04X' % a}, **more))
    at = 0
    for n in range(10):
        length = orig.TAP[at] | orig.TAP[at + 1] << 8
        if length != 48618:
            items.append({'id': 'tape/block%d' % n, 'kind': 'loader' if length > 19 else 'header', 'pieces': [{'file': 1, 'offset': at, 'length': length + 2}]})
        else:
            items.append({'id': 'tape/start%d' % n, 'kind': 'tape', 'pieces': [{'file': 1, 'offset': at, 'length': 3}, {'file': 1, 'offset': at + length + 1, 'length': 1}]})
        at += length + 2
    poses = json.load(open(os.path.join(HERE, 'poses.json')))
    for day in (1, 2):
        mem = orig.day(day)[0]
        add(day, 'loading/screen', 'screen', 0x4000, 6912)
        for a, b in code_ranges(day):
            add(day, 'code/%04x' % a, 'code', a, b - a)
        for p in poses:
            for d, a, dx, _ in p['same']:
                if d == day:
                    add(day, 'poses/%s-%s' % (p['id'].replace('/', '-'), a[2:].lower()), 'pose', int(a, 16), p['w'] * p['h'] * 8, w=p['w'], h=p['h'], moved=dx)
        for name, (one, two, count) in FONTS.items():
            add(day, 'fonts/' + name, 'font', one if day == 1 else two, count * 8)
        # its size is 27 x 3 cells, and the original's sum for its place has 8 bits
        add(day, 'title/logo-picture', 'pose', LOGO[day], 27 * 3 * 8, w=27, h=3)
        for i, a in enumerate(CROWD[day]):
            add(day, 'crowd/%s' % ('stands' if not i else 'jumps'), 'crowd', a, 128)
        for a in TEXTS + [t + (0 if day == 1 else 0x16) for t in TITLE] + MORE[day]:
            n = 0
            while mem[a + n] != 0xFF:
                n += 1
            add(day, 'texts/%04x' % a, 'text', a, n + 1)
        for name, a, n in TABLES[0] + TABLES[day]:
            if name.startswith('tune/'):        # to a pitch of 0
                n = 2
                while mem[a + n - 2] or mem[a + n - 1]:
                    n += 4
            add(day, name, 'tune' if name.startswith('tune/') else 'table', a, n)
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in items) + '\n]\n')
    print(len(items), 'items')


if __name__ == '__main__':
    main()
