#!/usr/bin/env python3
"""Paints the loading screen with 256 colours of its own.

The original gives each pixel a colour and says light or dark. The tables give the outlines
of the people and the things, as rough polygons; inside one, light and dark become a ramp.
"""
import os
import sys

from PIL import Image, ImageDraw

import palette
from paint import ROOT, around, near, save

sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import orig  # noqa: E402

W, H = 256, 192
MEM = orig.day(1)[0]
USED = {'000': 0}
NOTHING, BLUE, RED, PINK, GREEN, CYAN, YELLOW, WHITE = range(8)


def ix(colour):
    """The index of a colour. A new colour takes the next index; 227 stays free."""
    assert colour not in ('706', '707')
    if colour not in USED:
        n = len(USED)
        USED[colour] = n if n < 227 else n + 1
    return USED[colour]


def ramp(text):
    return [ix(c) for c in text.split()]


def of(steps, t):
    return steps[max(0, min(len(steps) - 1, int(t * len(steps))))]


def original():
    """The colour of each pixel, and whether it is a bright one."""
    colour, bright = {}, {}
    for y in range(H):
        for x in range(W):
            bit = MEM[0x4000 + ((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2) + x // 8] >> (7 - x % 8) & 1
            a = MEM[0x5800 + y // 8 * 32 + x // 8]
            colour[x, y] = a & 7 if bit else a >> 3 & 7
            bright[x, y] = a >> 6 & 1
    return colour, bright


C, BRIGHT = original()
LIGHT = {p for p, c in C.items() if c == WHITE}
OUT = {}


def area(*polygons):
    im = Image.new('1', (W, H))
    draw = ImageDraw.Draw(im)
    for text in polygons:
        draw.polygon([tuple(map(int, p.split(','))) for p in text.split()], fill=1, outline=1)
    px = im.load()
    return {(x, y) for y in range(H) for x in range(W) if px[x, y]}


def part_of(points, beside=near):
    """The connected parts of a set."""
    left, parts = set(points), []
    while left:
        part, todo = set(), [left.pop()]
        while todo:
            p = todo.pop()
            part.add(p)
            for q in beside(p):
                if q in left:
                    left.discard(q)
                    todo.append(q)
        parts.append(part)
    return parts


# ---- the outlines ----

ARM = area('111,42 119,42 121,47 121,64 112,69 107,73 113,81 116,80 117,95 105,104 96,104 96,88 72,88 72,82 74,74 80,69 90,66 101,64 112,62')
FIST = area('143,88 153,88 160,96 160,104 152,108 148,111 143,111')
HEAD = area('125,65 135,65 143,73 143,81 141,84 139,90 136,96 134,104 131,108 127,112 121,112 118,107 117,100 117,90 116,86 116,76 118,71')
FACE = area('119,81 126,80 135,87 136,96 134,100 129,104 122,104 119,100 117,90')
VEST = area('104,98 112,94 117,96 118,107 122,112 127,112 134,105 136,96 143,87 144,114 138,120 135,135 120,135 96,135 88,127 88,120 95,119 95,104')
NUMBER = area('112,115 128,115 128,131 111,131')
SHORTS = area('88,128 135,128 135,143 128,144 120,151 88,151')
LEG_LEFT = area('88,143 103,151 112,151 112,158 106,162 100,170 95,179 91,185 86,189 84,191 72,191 74,184 79,175 79,168 88,168 88,152')
LEG_RIGHT = area('112,151 128,143 135,143 135,162 133,176 135,180 134,184 132,187 129,190 126,190 121,187 119,184 112,183 112,165')
SHOES = area('72,191 74,184 79,176 95,176 95,179 91,185 86,189 84,191', '119,180 135,180 134,184 132,187 129,190 126,190 121,187')
OTHER15 = area('78,88 82,88 81,96 79,104 81,108 82,112 86,112 86,118 81,118 80,112 73,104 72,102 75,96', '80,124 87,124 87,167 80,167', '84,104 87,104 87,107 84,107')
SHIRT15 = area('79,88 95,88 95,112 82,112 81,108 77,100')
BLACKS15 = area('80,112 95,112 95,119 88,127 80,124')
OTHER2 = area('159,71 167,67 170,70 172,80 168,86 176,92 176,100 168,101 160,96 159,104 153,104 153,84 160,78',
              '146,110 158,112 168,118 168,128 164,135 159,143 154,151 151,151 151,135 149,120', '136,120 144,120 144,130 140,131 136,135')
PEOPLE = ARM | FIST | HEAD | VEST | SHORTS | LEG_LEFT | LEG_RIGHT | OTHER15 | SHIRT15 | BLACKS15 | OTHER2

BROWN = '210 310 421 532 643 754'
PALE = '421 532 643 754 754 765'
SHOE = '223 334 445 667 777 777'


# ---- behind ----

def sky():
    night, day, roof = ramp('001 001 002 002 012 013 013 023'), ramp('156 167 267 377 477 577 677'), ramp('001 001 002 012 012')
    for (x, y), c in C.items():
        if y > 88:
            continue
        if c == CYAN:
            OUT[x, y] = of(day, (y - 24) / 48 if x < 8 or x > 247 else (y - 56) / 32)
        elif c in (NOTHING, BLUE):
            OUT[x, y] = of(night, y / 60) if y < 56 else of(roof, (y - 56) / 32)
        else:
            OUT[x, y] = ix('667')               # the lines of the roof


def title():
    """White letters with sides of blue, on a wall that bends to the back in the middle."""
    white = [p for p in LIGHT if p[1] < 74 and p not in ARM]
    letters = set()
    for part in part_of(white):
        if len(part) > 90 and min(y for _, y in part) >= 8:
            letters |= part
    small = {p for p in white if 7 <= p[1] < 16 and p not in letters and 56 <= p[0] < 200}
    face = ramp('777 777 777 777 677 677 577 467 457 357 347 237')
    gold, band = ramp('777 776 774 763 762 751 740 630'), ramp('013 014 015 025 015 014 013 013')
    for y in range(8, 16):
        for x in range(56, 200):
            OUT[x, y] = band[y - 8]
    for x, y in small:
        OUT[x, y] = gold[max(0, y - 8)]
    top, bottom = {}, {}
    for x, y in letters:
        top[x], bottom[x] = min(y, top.get(x, H)), max(y, bottom.get(x, 0))
    known = sorted(top)
    # The edges of the wall: a column of a letter does not always reach them.
    upper = {x: min(top.get(x + i, H) for i in range(-9, 10)) for x in range(W)}
    lower = {x: max(bottom.get(x + i, 0) for i in range(-9, 10)) for x in range(W)}
    side = ramp('136 026 025 015 014 013 003 002')
    for x in range(8, 248):
        for y in range(8, 74):
            inside = upper[x] + 1 <= y <= lower[x] - 1 and known[0] < x < known[-1]
            if (x, y) in letters:
                t = (y - upper[x]) / (lower[x] - upper[x] + 1)
                OUT[x, y] = of(face, t)
                if (x - 1, y) not in letters or (x, y - 1) not in letters:
                    OUT[x, y] = ix('777')
                elif (x, y + 1) not in letters and y > 30:
                    OUT[x, y] = ix('246')
            elif (x, y) not in ARM and (inside or C[x, y] == BLUE and y >= 16 or C[x, y] == BLUE and not 56 <= x < 200):
                if x < 26:                      # the round ends of the wall
                    OUT[x, y] = of(side[::-1], (x - 8) / 17)
                elif x > 231:
                    OUT[x, y] = of(side, (x - 231) / 17)
                else:
                    OUT[x, y] = of(ramp('014 014 013 003 003'), (y - 16) / 50)


FAR = '643 532 445 556 422 247 640 421'
CLOSE = '754 710 777 643 760 137 532 421 667 150 746 730'


def crowd():
    """Far people are one or two pixels; the near ones have a head and clothes."""
    for (x, y), c in C.items():
        if (x, y) in PEOPLE or not (x < 80 or x > 166):
            continue
        slope = 119 - x * .21
        if 66 <= y < 88 and not BRIGHT[x, y] or 72 <= y < 88 and (x < 73 or x > 171):
            colours = ramp(FAR)
            if c == WHITE:
                OUT[x, y] = colours[(x // 2 * 5 + y // 2 * 3) % 8]
            else:
                OUT[x, y] = ix('012') if y % 4 else ix('112')
            if y == 87:
                OUT[x, y] = ix('445') if c != WHITE else ix('667')
        elif 88 <= y < slope and x < 80:
            colours = ramp(CLOSE)
            OUT[x, y] = colours[(x // 4 * 7 + y // 4 * 5) % 12] if c == WHITE else ix('002')


def wall():
    """The board at the left, with its blue letters."""
    white, blue = ramp('777 777 777 667 667 556'), ramp('137 026 025 015 014 003')
    for x in range(80):
        top, bottom = 118.6 - x * .21, 151 - x * .385
        for y in range(int(top), int(bottom) + 2):
            if (x, y) in PEOPLE or y > bottom + 1:
                continue
            t = (y - top) / (bottom - top)
            if C[x, y] == WHITE and t < 1:
                OUT[x, y] = of(white, t)
            elif C[x, y] == BLUE or C[x, y] == NOTHING:
                OUT[x, y] = of(blue, t)


def field():
    far, near_ = ramp('400 410 410 510 510 510'), ramp('510 520 620 621 621 631 631 632')
    grass = ramp('020 030 031 041 141 151 152')
    for (x, y), c in C.items():
        if y < 88 or (x, y) in PEOPLE or (x, y) in OUT and x < 80:
            continue
        if c == GREEN and y < 151 and x > 166:
            OUT[x, y] = of(grass, (y - 96) / 50)
        elif c == RED and y < 97:
            OUT[x, y] = ix('600')
        elif y < 93 and x > 168:
            OUT[x, y] = ix('777') if y < 90 else ix('667')
        elif c == RED:
            OUT[x, y] = of(far, (y - 104) / 32)
        elif c == WHITE and y < 128 and sum(C.get(q) in (RED, GREEN) for q in around((x, y))) >= 3:
            OUT[x, y] = ix('777')
        elif c == WHITE:
            OUT[x, y] = of(near_, (y - 112) / 80)
        else:
            OUT[x, y] = of(far, (y - 104) / 32)
    # The lines of the lanes: thin dark ones on light ground. Those that lie flat are shade.
    thin = set()
    for (x, y), c in C.items():
        if y > 118 and c != WHITE and (x, y) not in PEOPLE | OCEAN and (x < 78 or x > 166):
            flat = sum(C.get((x + i, y), WHITE) != WHITE for i in range(-4, 5)) > 4
            if not flat and sum(C.get(q) == WHITE for q in around((x, y))) >= 4:
                thin.add((x, y))
    for part in part_of(thin, around):
        if len(part) > 9:
            OUT.update(dict.fromkeys(part, ix('777')))


OCEAN = area('0,112 80,95 80,120 0,151')


# ---- the people ----

def relief(points, steps, plain=None):
    """Light and dark become six steps: more light around a pixel, a lighter step."""
    steps = ramp(steps)
    for p in points:
        if C[p] == CYAN:
            continue
        light = sum(q in LIGHT for q in around(p))
        if p in LIGHT:
            OUT[p] = steps[3 if light < 4 else 4 if light < 8 else 5]
        else:
            OUT[p] = steps[0 if light < 1 else 1 if light < 5 else 2]


def others():
    relief(OTHER15 | OTHER2, PALE)
    shirt, bib, shorts = ramp('137 026 025 015 014 003'), ramp('777 677 577 477'), ramp('137 026 025 014 013 003')
    for x, y in SHIRT15 - {p for p in OTHER15 if p in LIGHT}:
        c = C[x, y]
        OUT[x, y] = of(bib, (y - 96) / 11) if c == CYAN else of(ramp(PALE), .6) if c == WHITE else of(shirt, (y - 88) / 24)
    for p in BLACKS15:
        if p not in LIGHT:
            OUT[p] = ix('112') if p[1] < 118 else ix('001')
    for (x, y), c in C.items():
        if 150 <= x < 169 and 95 <= y < 121:
            if c == YELLOW or c == GREEN and x < 168 and y < 104:
                OUT[x, y] = of(ramp('774 772 761 750 640'), (y - 95) / 12)
            elif c == BLUE and y >= 103:
                OUT[x, y] = of(shorts, (x + y - 256) / 34) if y < 119 else ix('002')


def athlete():
    relief(ARM | FIST | LEG_LEFT | LEG_RIGHT, BROWN)
    round_ = ramp('210 310 310 421 421 421 310 210')
    for leg in (LEG_LEFT, LEG_RIGHT):           # the dark parts are round
        for y in range(144, H):
            row = [x for x in range(W) if (x, y) in leg and (x, y) not in LIGHT]
            for x in row:
                OUT[x, y] = of(round_, (x - row[0]) / (row[-1] - row[0] + 1))
    relief((LEG_LEFT | LEG_RIGHT) & SHOES, SHOE)
    for x in range(72, 136):                    # dark pixels just past the outline
        for y in range(152, H):
            if (x, y) not in PEOPLE and C[x, y] != WHITE:
                OUT[x, y] = ix('223') if y > 175 else ix('210')
    # the vest and the shorts
    red, blue = ramp('732 710 700 600 500'), ramp('247 137 026 015 014')
    for p in VEST | SHORTS:
        x, y = p
        c = C[p]
        if c == WHITE:
            dark = sum(C.get(q) in (NOTHING, BLUE) for q in around(p))
            OUT[p] = ix('667') if dark >= 2 and p not in NUMBER else ix('777')
            if x < 96:
                OUT[p] = ix('667') if y < 128 else ix('777')
        elif c == RED:
            OUT[p] = of(red, (y - 104) / 16)
        elif c == BLUE and 119 <= y < 128:
            OUT[p] = of(blue, (y - 119) / 9)
        elif p in NUMBER and y < 131:
            OUT[p] = ix('000')
        elif p not in HEAD:
            OUT[p] = ix('445')
    # the shade of the vest: at the sides, and under the arm
    for p in VEST:
        x, y = p
        if C[p] == WHITE and (x < 100 and y > 112 or x > 141):
            OUT[p] = ix('556') if x < 97 or x > 142 else ix('667')
    # the head
    hair, skin = ramp('000 111 211 321'), ramp(BROWN)
    relief(HEAD & FACE, BROWN)
    for p in HEAD - FACE:
        x, y = p
        if y > 95 and p not in LIGHT:
            OUT[p] = skin[0] if x < 121 or x > 130 or y < 107 else skin[1]
        elif p not in LIGHT:
            curl = (x + y * 2) % 5 if y % 2 else (x + y * 2 + 2) % 4
            lit = (x - 134) ** 2 / 64 + (y - 72) ** 2 / 36
            OUT[p] = hair[max(0, (3 if lit < .8 else 2 if lit < 2.2 else 1 if lit < 5.5 else 0) - (curl == 0))]
        elif y > 103:
            OUT[p] = ix('773')                  # the chain
        else:
            OUT[p] = skin[3]
    for p in FACE:
        x, y = p
        if p not in LIGHT and (96 <= y <= 98 or 84 <= y <= 92 and (x < 125 or x > 127)):
            OUT[p] = hair[0]
    for p in ((122, 86), (123, 86), (128, 89), (129, 89), (131, 89)):
        OUT[p] = ix('777')


# x and y of the middle, colours from light to dark
RINGS = [(85.5, 151.5, '247 137 026 015 004'), (106.5, 169.5, '776 772 760 750 640'), (127.5, 151.5, '445 223 111 000 000'),
         (148.5, 169.5, '373 262 151 040 030'), (169.5, 151.5, '743 721 700 600 400')]


def rings():
    dark = {p for p, c in C.items() if c != WHITE}
    legs = LEG_LEFT | LEG_RIGHT
    for x in range(64, 192):
        for y in range(130, 190):
            on = []
            for n, (cx, cy, colours) in enumerate(RINGS):
                r = ((x - cx) ** 2 + (y - cy) ** 2) ** .5
                if 14.4 <= r <= 18.4 and ((x, y) in dark or 15 <= r <= 17.8):
                    on.append((n, r, x - cx, y - cy, colours))
            if not on:
                continue
            # Of two rings the left one is in front at the upper crossing.
            n, r, dx, dy, colours = on[0] if len(on) == 1 or y < 161 else on[1]
            t = (dy - dx * .5) / r * (1 if r > 16.4 else -1)
            OUT[x, y] = of(ramp(colours), (t + 1.1) / 2.2)


def main():
    sky()
    crowd()
    wall()
    field()
    title()
    others()
    athlete()
    rings()
    colours = ['000'] * 256
    for colour, i in USED.items():
        colours[i] = colour
    colours[227] = palette.HIDDEN
    save('loading/screen', [[OUT.get((x, y), 0) for x in range(W)] for y in range(H)], colours)


if __name__ == '__main__':
    main()
