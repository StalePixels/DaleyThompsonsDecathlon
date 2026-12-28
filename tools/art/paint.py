"""What the painting programs share: the original's pixels, the regions and the light."""
import json
import os
import sys

from PIL import Image

import palette

ROOT = palette.ROOT
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import poses  # noqa: E402

POSE = {p['id']: p for p in poses.POSES}


def original(name):
    """Rows of 0 and 1."""
    if name in POSE:
        p = POSE[name]
        return poses.bits(p['day'], int(p['address'], 16), p['w'], p['h'])
    for i, day, a, w, h, right in poses.LAYER2:
        if i == name:
            return poses.bits(day, a, w, h, right)
    raise KeyError(name)


def points(rows):
    return {(x, y) for y, row in enumerate(rows) for x, v in enumerate(row) if v}


def boxes(text):
    """'5-7,10-14 9,10' -> the pixels of the boxes: columns, rows."""
    out = set()
    for box in text.split():
        xs, ys = box.split(',')
        x0, _, x1 = xs.partition('-')
        y0, _, y1 = ys.partition('-')
        out |= {(x, y) for x in range(int(x0), int(x1 or x0) + 1) for y in range(int(y0), int(y1 or y0) + 1)}
    return out


def near(p):
    x, y = p
    return ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1))


def around(p):
    x, y = p
    return [(x + i, y + j) for j in (-1, 0, 1) for i in (-1, 0, 1) if i or j]


def lines(ink, w, h, leave=()):
    """The dark lines in a figure: clear pixels with ink at both sides, and small holes."""
    found = set()
    for y in range(h):
        for x in range(w):
            if (x, y) not in ink and (x, y) not in leave:
                if {(x - 1, y), (x + 1, y)} <= ink or {(x, y - 1), (x, y + 1)} <= ink:
                    found.add((x, y))
    left = {(x, y) for y in range(-1, h + 1) for x in range(-1, w + 1)} - ink - found
    while left:
        part, todo = set(), [left.pop()]
        while todo:
            p = todo.pop()
            part.add(p)
            for q in near(p):
                if q in left:
                    left.discard(q)
                    todo.append(q)
        if len(part) <= 6 and not part & set(leave):
            found |= part
    return found


def save(name, rows, colours):
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette(palette.flat(colours))
    im.putdata([v for r in rows for v in r])
    im.save(path)


def sprite(name, group, pixels):
    """Saves a picture from {(x, y): index in the group}."""
    p = POSE[name]
    save(name, [[group * 16 + pixels.get((x, y), palette.CLEAR) for x in range(p['w'] * 8)] for y in range(p['h'] * 8)], palette.sprites())
