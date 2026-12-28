#!/usr/bin/env python3
"""Paints the pictures on Layer 2: the word of the title, and two moments of the crowd."""
import palette
from paint import boxes, original, points, save
from palette import CROWD_AT, LOGO


def logo():
    """Red, white and cyan, each a ramp down its eight rows. The lines cross the word."""
    rows = original('layer2/logo')
    h, w = len(rows), len(rows[0])
    out = [[0] * w for _ in range(h)]
    across = [y for y in range(h) if y % 24 in (4, 11, 19)]
    for y in range(h):
        for x in range(w):
            band = y // 8
            if y in across:
                letter = not rows[y][x] and (rows[y - 1][x] or rows[y + 1][x])
                out[y][x] = LOGO + (24 + 4 if rows[y][x] else 24 + (6, 3, 7)[band] if letter else 0) if rows[y][x] or letter else 0
            elif rows[y][x]:
                step = y % 8
                if x + 1 == w or not rows[y][x + 1]:
                    step = min(7, step + 2)
                elif not x or not rows[y][x - 1]:
                    step = max(0, step - 1)
                out[y][x] = LOGO + band * 8 + step
    save('layer2/logo', out, palette.layer2())


# Each person: hair, skin, clothes; then the boxes of the hair, the face and the clothes in
# the two moments. In a face, a clear pixel is an eye or the mouth. Later ones are in front.
PEOPLE = [
    ('black skinB black', '39-41,0 39,1 45-46,0-2', '41-44,1-3', '40-46,4', '39-41,0-1', '41-44,1-3', '41-46,4'),
    ('brown skinA white', '33-38,0-2', '34-38,3-5', '39,3-5', '33-39,0-2', '33-39,3-5', '39-40,3-5'),
    ('blond skinA green', '2-6,0-1', '1-7,2-5', '1-6,6-15', '2-6,0', '1-7,1-4', '1-6,5-15'),
    ('blond skinB red', '10-14,12', '10-14,13-15', '10-14,16', '10-14,13', '10-14,14-15', '10-14,16'),
    ('ginger skinA red', '17-21,13-14', '17-21,15', '17-21,16', '17-21,14', '17-21,15', '17-21,16'),
    ('black skinC red', '24-29,12', '24-29,13-15', '24-29,16', '24-29,12', '24-29,13-15', '24-29,16'),
    ('black skinC yellow', '33-37,6-7', '33-37,8-10', '31-38,11-15', '33-37,6-7', '33-37,8-10', '32-38,11-15'),
    ('ginger skinA cyan', '40-45,5-6', '42-44,7-10', '40-46,11-15', '40-45,5-6', '42-44,7-9', '40-46,10-15'),
    ('brown skinA red', '48-52,1-2', '47-53,3-5', '46-49,6-10 50-54,7-15', '48-52,0-2', '47-53,3-5', '48-49,6-10 50-55,6-15'),
    ('blond skinB blue', '57-62,2-4', '57-62,5-7', '56-61,8-15', '57-62,1-3', '57-62,4-7', '56-62,8-15'),
]
EYES = ('58,5 60,5', '58,4 60,4')
ARMS = ('0,0-2 62-63,0-2 6,5-6 47-48,12-15', '0,0-2 62-63,0-2 29-32,8-10')
# The banner: the rows of its upper and lower edge in each part of 4 columns.
BANNER = (((8, 0, 9), (12, 1, 10), (16, 2, 11), (20, 2, 11), (24, 1, 10), (28, 0, 9)),
          ((9, 2, 10), (12, 3, 11), (16, 4, 12), (20, 4, 12), (24, 3, 11), (28, 2, 9)))
END = (32, 29)


def crowd(moment):
    name = 'layer2/crowd%d' % (moment + 1)
    ink = points(original(name))
    w, h = 64, 16
    out = {(x, y): CROWD_AT['back'] for x in range(w) for y in range(h)}
    done = set()
    for x, y in ink:
        out[x, y] = CROWD_AT['skinA'] + 1
    for person in PEOPLE:
        kinds, places = person[0].split(), person[1 + 3 * moment:4 + 3 * moment]
        for kind, place in list(zip(kinds, places))[::-1]:
            face = kind.startswith('skin')
            box = boxes(place)
            low = max(y for _, y in box)
            for x, y in box:
                if (x, y) not in out:
                    continue
                if (x, y) in ink:
                    shade = face and y >= low or not face and ((x + 1, y) not in ink and (x - 1, y) in ink)
                    out[x, y] = CROWD_AT[kind] + shade
                    done.add((x, y))
                elif face:
                    if (x - 1, y) in ink and (x + 1, y) in ink:
                        out[x, y] = CROWD_AT['back'] + 1
                elif sum(n in ink for n in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1))) >= 2:
                    out[x, y] = CROWD_AT[kind] + 1
    for q in boxes(ARMS[moment]) & ink:
        out[q] = CROWD_AT['skinB']
    for q in boxes(EYES[moment]):
        out[q] = CROWD_AT['back'] + 1
    parts = BANNER[moment]
    for i, (x0, top, bottom) in enumerate(parts):
        for x in range(x0, parts[i + 1][0] if i + 1 < len(parts) else END[moment]):
            for y in range(top, bottom + 1):
                if (x, y) in ink:
                    out[x, y] = CROWD_AT['yellow'] if y in (top, bottom) else CROWD_AT['white']
                else:
                    out[x, y] = CROWD_AT['cloth'] + (y == bottom - 1)
    for x, y in ink:                            # the poles
        if x in (8, 9) or 29 <= x <= 31 and y < 11 and not moment:
            out[x, y] = CROWD_AT['yellow'] + 1
    save(name, [[out[x, y] for x in range(w)] for y in range(h)], palette.layer2())


def main():
    logo()
    crowd(0)
    crowd(1)


if __name__ == '__main__':
    main()
