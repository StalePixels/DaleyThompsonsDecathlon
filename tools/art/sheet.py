#!/usr/bin/env python3
"""Sheets to look at, in build/art/: the original beside the painted picture, 4 times larger,
on the colours of the field. joined.png has the tops on their legs.

usage: sheet.py            all of them
       sheet.py NAME ...   only the pictures whose name starts so, large, in some.png
"""
import os
import sys

from PIL import Image, ImageDraw

import palette
from paint import POSE, ROOT, original

FIELD = ['040', '520', '026', '753']        # grass, track, wall, sand
PAIRS = [('run%d' % (n % 5 or 5), 'run%d' % n) for n in range(1, 11)] + [
    ('cheer2', 'apart'), ('end', 'end'), ('foul1', 'foul'), ('foul2', 'foul'), ('head1', 'apart'), ('head2', 'apart'), ('high_rise', 'high_rise'),
    ('long_rise', 'long_rise'), ('shot', 'stand'), ('spear1', 'run6'), ('spear2', 'run5'), ('spear3', 'run10'), ('vault_down', 'walk_back')]
LAYER2 = ['layer2/logo', 'layer2/crowd1', 'layer2/crowd2']
OUT = os.path.join(ROOT, 'build', 'art')


def colour(im, back, at=(0, 0)):
    """Puts a painted picture on an RGB one."""
    px, w = list(im.getdata()), im.size[0]
    pal = im.getpalette()
    for i, v in enumerate(px):
        if v & 15 != palette.CLEAR or im.size[0] in (64, 216):
            x, y = i % w + at[0], i // w + at[1]
            if 0 <= x < back.size[0] and 0 <= y < back.size[1]:
                back.putpixel((x, y), tuple(pal[v * 3:v * 3 + 3]))


def field(w, h, only=None):
    im = Image.new('RGB', (w, h))
    for x in range(w):
        im.paste(palette.rgb(FIELD[only if only is not None else x * 4 // w]), (x, 0, x + 1, h))
    return im


def art(name):
    return Image.open(os.path.join(ROOT, 'art', name + '.png'))


def sheet(names, path, scale, make, wide=1500):
    pictures = [(n, make(n)) for n in names]
    page = Image.new('RGB', (wide, 6000), (70, 70, 70))
    draw, x, y, tall = ImageDraw.Draw(page), 4, 4, 0
    for name, im in pictures:
        w, h = im.size[0] * scale, im.size[1] * scale
        if x + w > wide:
            x, y, tall = 4, y + tall + 6, 0
        draw.text((x, y), name if isinstance(name, str) else ' + '.join(name), fill=(255, 255, 0))
        page.paste(im.resize((w, h), Image.NEAREST), (x, y + 12))
        x, tall = x + w + 8, max(tall, h + 12)
    page.crop((0, 0, wide, y + tall + 4)).save(os.path.join(OUT, path))


def pair(name):
    rows = original(name)
    w, h = len(rows[0]), len(rows)
    grounds = (0, 1, 2) if name in POSE else (0,)
    out = Image.new('RGB', ((w + 1) * (1 + len(grounds)), h))
    for y in range(h):
        for x in range(w):
            out.putpixel((x, y), (255, 255, 255) if rows[y][x] else (0, 0, 0))
    for i, ground in enumerate(grounds):
        back = field(w, h, ground)
        colour(art(name), back)
        out.paste(back, ((w + 1) * (i + 1), 0))
    return out


def joined(names):
    top, legs = art('tops/' + names[0]), art('legs/' + names[1])
    run = legs.size[1] == 24 and names[1].startswith('run')
    back = field(56, 48)
    y = 16 if run else 24
    small = legs.size[0] < 40
    colour(legs, back, (4, y))
    colour(top, back, (4 + 8 * (names[0] == 'vault_down') if small or names[0].startswith('spear') else 12, 0))
    return back


def main():
    scale = 4
    os.makedirs(OUT, exist_ok=True)
    if len(sys.argv) > 1:
        sheet([n for n in list(POSE) + LAYER2 if n.startswith(tuple(sys.argv[1:]))], 'some.png', 9, pair)
        return
    for group in ('tops', 'legs', 'whole', 'above', 'things'):
        sheet([n for n in POSE if n.startswith(group + '/')], group + '.png', scale, pair)
    sheet(PAIRS, 'joined.png', scale, joined)
    sheet(LAYER2, 'layer2.png', scale, pair, 1760)


if __name__ == '__main__':
    main()
