#!/usr/bin/env python3
"""Paints the officials, the board, and the things of the field."""
from athlete import light
from paint import POSE, around, boxes, lines, near, original, points, sprite

# indexes in the officials' colours
LINE, COAT0, COAT1, _, COAT2, LEG0, LEG1, LEG2, HAT1, HAT0, FACE0, FACE1, FACE2, STEEL0, STEEL1, TIE = range(16)
COATS = (COAT0, COAT1, COAT2)
RAMP = {'J': COATS, 'T': (LEG0, LEG1, LEG2), 'W': (HAT0, HAT1, HAT1), 'K': (FACE0, FACE1, FACE2), 'P': (STEEL0, STEEL1, STEEL1),
        'B': (LINE, STEEL0, STEEL0), 'H': (LINE, STEEL0, STEEL1), 'R': (TIE, TIE, TIE), 'N': (FACE0, FACE0, FACE0)}
OFFICIALS = {
    'whole/gunner': 'J 0-31,9-21; T 0-31,22-29; B 0-31,30-31; W 18-30,4-5; K 20-28,6-11 12-14,7-8 26-27,18; P 14,4-6; R 24,12-15; N 24,7-8 23,9',
    'things/judge1': 'J 9-19,0-6 8-19,7 10-13,7-13; T 20-25,1-14 17-19,8-14; B 17-25,15; W 0-7,0-1 0-1,2 0,3-8; K 2-8,3-8 10-13,13-15; H 5-7,1-2 9,2',
    'things/judge2': 'J 13-23,0-6 12-23,7 12-17,7-13; T 24-29,1-14 21-23,8-14; B 20-22,14-15 26-29,15; W 4-11,0-1 4-5,2 4,3-8; K 6-12,3-8 12-16,13-15;'
                     ' H 9-11,1-2 13,2',
}


def official(name, text):
    p = POSE[name]
    w, h = p['w'] * 8, p['h'] * 8
    ink = points(original(name))
    part = {}
    for rule in text.split(';'):
        what, rest = rule.split(maxsplit=1)
        part.update(dict.fromkeys(boxes(rest), what))
    dark = lines(ink, w, h)
    body = ink | dark
    out = {}
    for q in ink:
        what = part.get(q, 'J')
        out[q] = RAMP[what][light(q, body, True, q[1] < h - 1)]
    for q in dark:
        next_to = {part.get(n, 'J') for n in near(q) if n in ink}
        out[q] = RAMP[part[q]][0] if part.get(q) in ('R', 'N') else LEG0 if next_to == {'T'} else LINE
    sprite(name, 2, out)


def board():
    """Blue letters on white, in a frame of gold between two blue lines."""
    ink = points(original('things/board'))
    w, h = 56, 16
    left, outside, todo = {(x, y) for x in range(-1, w + 1) for y in range(-1, h + 1)} - ink, set(), []
    left.discard((-1, -1))
    todo.append((-1, -1))
    while todo:
        q = todo.pop()
        outside.add(q)
        for n in near(q):
            if n in left:
                left.discard(n)
                todo.append(n)
    out = {}
    for y in range(h):
        for x in range(w):
            inner = 11 <= x <= 51 and 3 <= y <= 12
            if (x, y) in ink:
                out[x, y] = (4, 4, 4, 4, 4, 2, 2, 2, 2, 1, 1, 1, 1)[y] if inner else 1
            elif (x, y) not in outside:
                frame = y <= 1 or y >= 14 or x <= 9 or x >= 53
                out[x, y] = (8 if y < 8 else 9) if frame else 5 if y < 11 else 6
    sprite('things/board', 1, out)


# indexes in the colours of the things
GREY0, WHITE, LIGHT, _, MID, WOOD0, WOOD1, RED, BLACK, WOOD2, WOOD3, WOOD_LINE, SHADE, SAND1, SAND0, SAND2 = range(16)


def disc(name, colours, line):
    """A round thing: rings of colour around a point at the upper right."""
    ink = points(original(name))
    dark = lines(ink, 16, 16)
    xs, ys = [q[0] for q in ink], [q[1] for q in ink]
    rx, ry = (max(xs) - min(xs) + 1) / 2, (max(ys) - min(ys) + 1) / 2
    cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
    out = {}
    for x, y in ink:
        rim = any(n not in ink | dark for n in near((x, y)))
        t = (((x - cx) / rx - .3) ** 2 + ((y - cy) / ry + .35) ** 2) ** .5
        if rim:
            out[x, y] = colours[-1] if (x - cx) / rx - (y - cy) / ry > -.2 else colours[-2]
        else:
            out[x, y] = colours[min(len(colours) - 3, int(t * (len(colours) - 2) / 1.2))]
    for q in dark:
        out[q] = line
    sprite(name, 3, out)


def shade(name, colour):
    ink = points(original(name))
    out = dict.fromkeys(ink | {q for q in lines(ink, 16, 16)}, colour)
    sprite(name, 3, out)


def sand():
    ink = points(original('things/sand'))
    dark = lines(ink, 16, 16)
    out = {}
    for x, y in ink:
        out[x, y] = SAND2 if y < 5 else SAND1
    for x, y in dark:
        if all(n in ink for n in near((x, y))):
            out[x, y] = SAND0
    sprite('things/sand', 3, out)


def hurdle(name):
    """The slanting bar is white with red, and the legs are grey."""
    p = POSE[name]
    ink = points(original(name))
    out = {}
    for x, y in ink:
        bar = any(all((x + i, y + i) in ink for i in run) for run in ((0, 1, 2), (-1, 0, 1), (-2, -1, 0)))
        out[x, y] = (WHITE if x // 3 % 2 else RED) if bar else LIGHT
    sprite(name, 3, out)


def main():
    for name, text in OFFICIALS.items():
        official(name, text)
    board()
    for name in POSE:
        if name.startswith('things/discus') and name[-1] in '123456r':
            disc(name, (WOOD3, WOOD2, WOOD2, MID, LIGHT), WOOD_LINE)
    disc('things/shot', (WHITE, LIGHT, MID, GREY0, MID), BLACK)
    shade('things/discus_shade', SHADE)
    shade('things/shot_shade', 11)       # on the red track
    sand()
    hurdle('things/hurdle')
    hurdle('things/hurdle_down')


if __name__ == '__main__':
    main()
