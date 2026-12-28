#!/usr/bin/env python3
"""Paints the athlete: tops, legs, whole figures, and the thrower from above.

The outline is the original's. The table says which boxes of a pose are which material;
what no box has is skin. A later box wins over an earlier one.
V vest, S shorts, C sock, F shoe, H hair, K skin, D a dark mark on the face, L a line in the skin.
'head X Y' is a head that looks right, 'left SUM Y' its mirror image: SUM is x + the x
that it has in the head at 3.
'red' and 'blue' are the stripes of the vest: a row (y), a column (x), or a slant.
"""
import re

from paint import POSE, around, boxes, lines, near, original, points, sprite
from palette import BLACK, BLUE, HAIR0, HAIR1, RED, SHORT0, SHORT2, SKIN0, SKIN1, SKIN2, SKIN3, SKIN4, VEST0, VEST1, VEST2

STRIPES = 'red y 15; blue y 17'
TOP = 'S 0-39,20-23; '
SPEAR = TOP + 'head 11 0; V 16-18,10 17-19,11-14 13-19,15-19; ' + STRIPES
FOUL = TOP + 'head 8 0; V 10-16,11-13 10-17,14 9-17,15-19; K 18-22,20; ' + STRIPES
HEAD = TOP + 'left 18 0; V 7-12,11-13 6-13,14 6-14,15-19; K 3-5,20; ' + STRIPES
SIT = 'head 4 0; V 3-8,10-14 3-11,15-17 6-10,18 10,19; S 2,18 1-5,19-22 6-9,20-21 6-7,22 5-6,23; ' + STRIPES

POSES = {
    'tops/cheer1': TOP + 'left 26 0; V 15-16,11 20,11 14-20,12-13 14-22,14-19; ' + STRIPES,
    'tops/cheer2': TOP + 'left 18 0; V 7-8,11 12,11 6-12,12-13 6-14,14-19; ' + STRIPES,
    'tops/end': TOP + 'left 18 0; V 8-10,10-14 13,17 12-13,18 7-12,19; ' + STRIPES,
    'tops/foul1': FOUL + '; K 10-13,3 9-10,4 8-9,5 7-8,6 6-8,7; L 11,2 9,3 8,4 11,4 10,5 9,6-7',
    'tops/foul2': FOUL + '; K 9-10,6 7-9,7; L 9-10,5 11-12,6 10-11,7',
    'tops/head1': HEAD + '; K 13-14,6 14-16,7; L 13-14,5 11-12,6 12-13,7',
    'tops/head2': HEAD + '; K 10-13,3 13-14,4 14-15,5 15-16,6 15-17,7; L 12,2 14,3 15,4 12,4 13,5 14,6-7',
    'tops/high_rise': TOP + 'left 16 0; V 5-9,10-19 10-11,14-18 10,19; K 11-13,19-20; ' + STRIPES,
    'tops/long_rise': TOP + 'head 7 0; V 12-14,10 13-15,11-14 9-15,15-19; ' + STRIPES,
    'tops/run1': TOP + 'head 3 0; V 5-7,10-14 9-10,10 5-11,15-19; ' + STRIPES,
    'tops/run2': TOP + 'head 3 0; V 5-11,10-19; K 6-8,13-14 7-9,15 8-14,16 7-12,17; ' + STRIPES,
    'tops/run3': TOP + 'head 3 0; V 5-11,10-19; K 5-7,11-14 5-8,15 5-11,16 7-11,17; ' + STRIPES,
    'tops/run4': TOP + 'head 3 0; V 5-11,10-19; K 4-7,11-12 4-6,13 3-5,14-15 2-4,16 2-6,17 4-7,18 6,19; ' + STRIPES,
    'tops/run5': TOP + 'head 3 0; V 4-11,10-19; K 4-6,11-12 4-5,13 4,14 1-3,18 2-4,19 3-5,20; ' + STRIPES,
    'tops/shot': TOP + 'head 3 0; K 3-7,6-10; V 7-11,11-19 5-6,18-19; ' + STRIPES,
    'tops/spear1': SPEAR, 'tops/spear2': SPEAR, 'tops/spear3': SPEAR,
    'tops/throw': 'head 21 2; S 18-19,20 18-26,21-23; V 22-26,12 21-25,13-16 20-28,17-19 23-26,20; red y 16; blue y 18',
    'tops/vault_down': TOP + 'head 0 0; V 2-4,10 2-3,11-14 2-8,15-19; ' + STRIPES,

    'legs/apart': 'S 0-23,0; C 0-23,12-13; F 0-23,14-15',
    'legs/end': 'S 0-15,0; C 0-15,12-13; F 0-15,14-15',
    'legs/foul': 'S 0-23,0; C 0-23,12-13; F 0-23,14-15',
    'legs/stand': 'S 0-15,0; C 0-15,12-13; F 0-15,14-15',
    'legs/high_rise': 'S 0-23,0-1; C 12-13,8-10 10-13,15; F 14-15,8-14 10-12,16-18',
    'legs/long_rise': 'S 0-23,0; C 9,8-9 10-11,14; F 7-8,7-12 10-13,15-17',
    'legs/run1': 'S 13-19,8; C 11-13,19 18-19,15; F 9-12,20-23 17-21,16-17',
    'legs/run2': 'S 13-19,8; C 10-12,19 25-26,12-13; F 8-11,20-23 23-28,14-16',
    'legs/run3': 'S 11-17,8; C 3-4,15-17 26-29,13; F 0-2,15-20 28-33,14-15',
    'legs/run4': 'S 13-19,8; C 9-10,13-14 25-27,18-19; F 4-8,11-16 25-30,20-21',
    'legs/run5': 'S 13-19,8; C 8-9,11-12 16-17,20-21; F 4-7,8-12 8,8-10 15-21,22-23',
    'legs/run6': 'S 13-19,8; C 9-10,14-15 15-16,20-21; F 8,15 7-9,16-17 14-20,22-23',
    'legs/run7': 'S 11-17,8; C 9-11,19 16-17,15; F 7-10,20-23 15-19,16-17',
    'legs/run8': 'S 13-19,8; C 8-9,13-14 24-26,18-19; F 3-7,11-16 24-29,20-21',
    'legs/run9': 'S 11-17,8; C 6-7,11-12 14-15,20-21; F 2-5,8-12 6,8-10 13-19,22-23',
    'legs/run10': 'S 13-19,8; C 9-10,14-15 15-16,20-21; F 8,15 7-9,16-17 14-20,22-23',
    'legs/walk_back': 'S 0-23,0; C 7-8,5 14-16,10-11; F 4-6,2-5 7,2-4 14-20,12-15',

    'whole/crouch': 'S 9-12,6-8 7-12,9-10 11-12,11; V 13-22,6-8 14-17,9 14-16,10-12; H 23-31,3-6 28-31,6-13 29-31,7-9;'
                    ' C 1-4,19-20 11-12,19-20; F 0-5,21-23 10-14,21-23; red x 18; blue x 16; D 27,11',
    'whole/high_back': 'S 13-18,14-19; V 21-29,12 18-29,13-14 17-28,15 19-28,16 20-28,17-18; H 32-36,1-8 31,1-2; C 7-9,3 3-4,8-10;'
                       ' F 8-10,0-2 0-2,4-10; red x 25; blue x 22; D 29,3',
    'whole/high_flat': 'S 17-21,5-12; V 22-27,5-11; H 39-42,5-11 38,10; C 8-9,12-13 4,9-11; F 4-10,14-15 0-3,10-13; red x 26; blue x 24; D 37,5',
    'whole/hurdling': 'head 3 0; V 4-7,10-12 3-7,13-14 2-10,15-17; S 2-9,19-20 2-6,21-22; C 2-3,25-26 20-21,21-24;'
                      ' F 3-5,27-30 22-25,19-24; ' + STRIPES,
    'whole/long_sit1': SIT + '; C 18-19,24-25 12-14,27-28; F 19-20,26 20-23,22-26 12-19,29-30',
    'whole/long_sit2': SIT + '; C 18-19,21-23; F 20-23,19-24',
    'whole/long_sit3': SIT + '; K 9-11,11-13 8-11,14-15 7-9,16 7-8,17-18 7-9,19; V 11,16 10,17-18; C 18-19,21-23; F 20-23,19-24',
    'whole/vault_back': 'S 21-24,14-21; V 14-20,15-21; H 1-3,14-20 1-8,20-23; C 28-30,6-7 35-36,9-12; F 29-32,2-5 31-32,6 37-39,6-12 36,8;'
                        ' red x 18; blue x 16; D 5,15',
    'whole/vault_hang': 'head 0 1; V 2-4,11 2-3,12-14 2-6,15 3-8,16-18 4-6,19; S 9,19 4-9,20-24; C 14-16,26-27 19-20,24-25;'
                        ' F 14-20,28-29 21-24,24-27; ' + STRIPES,
    'whole/vault_over': 'S 18-22,8-15; V 10-17,9-11 14-17,12-15; H 0-7,6-8 0-2,9-15; C 30-31,7-8 34-35,9-10; F 29-35,5-6 36-39,7-11;'
                        ' red x 14; blue x 16; D 4,14',
    'whole/vault_up': 'S 16-22,15-22; V 10-15,18-23 16-17,19-23; H 1-7,17-19 0-2,18-26; C 19-22,4-5 27-28,5-6; F 18-23,0-3 26-31,3-4;'
                      ' red x 13; blue x 16; D 5,25',
}

RAMP = {'K': (SKIN0, SKIN1, SKIN2, SKIN3, SKIN4), 'V': (VEST0, VEST1, VEST2, VEST2, VEST2), 'S': (BLACK, SHORT0, SHORT0, SHORT0, SHORT2),
        'C': (VEST0, VEST1, VEST1, VEST2, VEST2), 'F': (VEST0, VEST1, VEST2, VEST2, VEST2), 'H': (BLACK, HAIR0, HAIR0, HAIR0, HAIR1)}


def head(part, w, h, sum_, x0, y0):
    """The head of the athlete, by its place in the head at 3, 0."""
    marks = {}
    for y in range(y0, y0 + 9):
        for x in range(w):
            a, b = (sum_ - x if sum_ else x - x0 + 3), y - y0
            if not 3 <= a <= 13:
                continue
            if b <= 2 or b == 3 and a <= 9 or b <= 7 and a <= 6 or (a, b) == (8, 4):
                part[x, y] = 'H'
            else:
                part[x, y] = 'K'
            if (a, b) in ((11, 4), (11, 7), (12, 7)):
                marks[x, y] = BLACK if b == 4 else HAIR0
    return marks


def regions(text, w, h):
    part, marks, stripes = {}, {}, []
    for rule in filter(None, (r.strip() for r in text.split(';'))):
        what, rest = re.match(r'(\w+) (.*)', rule).groups()
        if what == 'head':
            marks.update(head(part, w, h, 0, *map(int, rest.split())))
        elif what == 'left':
            s, y = map(int, rest.split())
            marks.update(head(part, w, h, s, 0, y))
        elif what in ('red', 'blue'):
            axis, at = rest.split()
            stripes.append((RED if what == 'red' else BLUE, axis, int(at)))
        elif what in 'DL':
            marks.update(dict.fromkeys(boxes(rest), BLACK if what == 'D' else SKIN0))
        else:
            part.update(dict.fromkeys(boxes(rest), what))
    return part, marks, stripes


def light(p, body, open_up=True, open_down=True):
    """0 dark to 2 light: the light comes from above and from the right."""
    x, y = p
    up = open_up and (x, y - 1) not in body
    right = (x + 1, y) not in body
    down = open_down and (x, y + 1) not in body
    left = (x - 1, y) not in body
    lit, dim = up + right, down + left
    return 2 if lit > dim else 0 if dim > lit else 1


def paint(name, text):
    p = POSE[name]
    w, h = p['w'] * 8, p['h'] * 8
    ink = points(original(name))
    part, marks, stripes = regions(text, w, h)
    dark = lines(ink, w, h)
    dark |= {q for q in marks if q not in ink and any(n in ink for n in near(q))}
    body = ink | dark
    legs, top = name.startswith('legs'), name.startswith('tops')
    out = {}
    for q in ink:
        what = part.get(q, 'K')
        hem = what == 'S' and legs
        level = light(q, body, not hem, not hem and not (top and q[1] == h - 1))
        edge = any(n in dark for n in near(q))
        ramp = RAMP[what]
        out[q] = ramp[(1, 2 if edge else 3, 4)[level]]
        if what == 'K' and level == 1 and edge:
            out[q] = SKIN2
        if what == 'H':
            out[q] = HAIR1 if level == 2 or level == 1 and (q[0] + 2 * q[1]) % 5 == 0 else HAIR0
        if what == 'V':
            for colour, axis, at in stripes:
                if q['xy'.index(axis)] == at:
                    out[q] = colour
    for q in dark:
        next_to = [part.get(n, 'K') for n in around(q) if n in ink]
        own = part.get(q)
        if q in marks:
            out[q] = marks[q]
        elif own == 'H' or next_to.count('H') > len(next_to) / 2:
            out[q] = HAIR0
        elif 'S' in next_to:
            out[q] = BLACK
        elif 'K' in next_to:
            out[q] = SKIN0
        else:
            out[q] = VEST0
    sprite(name, 0, out)


def above(name):
    """The thrower from above: the round head, shoulders in the vest, and the arms."""
    p = POSE[name]
    w, h = p['w'] * 8, p['h'] * 8
    ink = points(original(name))
    left, parts = set(ink), []
    while left:
        part, todo = set(), [left.pop()]
        while todo:
            q = todo.pop()
            part.add(q)
            for n in around(q):
                if n in left:
                    left.discard(n)
                    todo.append(n)
        parts.append(part)
    out = {}
    # The head is the round part: the middle of the ink that is 6 pixels wide each way.
    core = {q for q in ink if all((q[0] + i, q[1] + j) in ink for i in range(-2, 3) for j in range(-2, 3) if abs(i) + abs(j) < 4)}
    cx, cy = (sum(q[i] for q in core) / len(core) for i in (0, 1))
    round_ = {q for q in ink if (q[0] - cx) ** 2 + (q[1] - cy) ** 2 < 21}
    dark = lines(ink, w, h)
    body = ink | dark
    for q in ink:
        far = ((q[0] - cx) ** 2 + (q[1] - cy) ** 2) ** .5
        level = light(q, body)
        if q in round_:
            curl = (q[0] - cx - 1.2) ** 2 + (q[1] - cy + 1.2) ** 2
            out[q] = HAIR1 if .4 < curl < 3.2 else BLACK if level == 0 else HAIR0
        elif far < 7.4:
            out[q] = (VEST1, VEST2, VEST2)[level]
        else:
            out[q] = (SKIN1, SKIN3, SKIN4)[level]
    for q in dark:
        out[q] = BLACK if any(n in round_ for n in near(q)) else SKIN0
    sprite(name, 0, out)


def main():
    for name, text in POSES.items():
        paint(name, text)
    for name in POSE:
        if name.startswith('above/'):
            above(name)


if __name__ == '__main__':
    main()
