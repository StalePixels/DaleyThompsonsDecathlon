#!/usr/bin/env python3
"""Pictures of the original that gfx/pictures.json cannot describe, and their masks.

The original keeps a picture in columns of cells, the right column first. The
program brings it to rows and puts a mask over it, as SPO/OGE does.

usage: poses.py png [--force]    art/<id>.png of all pictures, from the mask, or in
                                 black and white when there is none yet
       poses.py make             gfx/poses.msk, gfx/layer2.msk and src/view/poses.h from the PNGs
       poses.py check            compares every PNG with its mask

tools/map/poses.json has the place of each pose. A pose becomes sprite tiles of 16 x 16
pixels with 4 bits for each pixel: its PNG has the indexes of one group of 16 colours,
and the third of each group is transparent. The pictures in LAYER2 have 8 bits.
"""
import json
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
CLEAR = 3
# id: day, address, width in cells, height, columns from the right
LAYER2 = [('layer2/logo', 1, 0xB9E8, 27, 3, True), ('layer2/crowd1', 1, 0xDF40, 8, 2, False), ('layer2/crowd2', 1, 0xF7A8, 8, 2, False)]
POSES = json.load(open(os.path.join(ROOT, 'tools', 'map', 'poses.json')))
HEAD = '/* Written by tools/poses.py from tools/map/poses.json. Do not edit. */\n'


def bits(day, a, w, h, right_first=True):
    import orig
    mem = orig.day(day)[0]
    return [[mem[a + ((w - 1 - (x >> 3)) if right_first else x >> 3) * h * 8 + y] >> (7 - (x & 7)) & 1 for x in range(w * 8)] for y in range(h * 8)]


def tiles(w, h):
    return [(x, y) for y in range(0, h * 8, 16) for x in range(0, w * 8, 16)]


def png_path(name):
    return os.path.join(ROOT, 'art', name + '.png')


def palettes():
    with open(os.path.join(ROOT, 'gfx', 'palettes', 'sprites.nxp'), 'rb') as f:
        sprites = f.read()
    with open(os.path.join(ROOT, 'gfx', 'palettes', 'layer2.nxp'), 'rb') as f:
        return sprites, f.read()


def rgb(nxp):
    """The 256 colours of a palette file, for a PNG."""
    out = []
    for i in range(0, 512, 2):
        a, b = nxp[i], nxp[i + 1]
        out += [round(v * 255 / 7) for v in (a >> 5, a >> 2 & 7, (a & 3) << 1 | b & 1)]
    return out


def read_masks():
    try:
        with open(os.path.join(ROOT, 'gfx', 'poses.msk'), 'rb') as f:
            poses = f.read()
        with open(os.path.join(ROOT, 'gfx', 'layer2.msk'), 'rb') as f:
            layer2 = f.read()
        return poses, layer2
    except FileNotFoundError:
        return None, None


def finished():
    """id: rows of indexes, from the original and the masks."""
    poses, layer2 = read_masks()
    out, at = {}, 0
    if poses is None:
        return None
    for p in POSES:
        w, h = p['w'], p['h']
        b = bits(p['day'], int(p['address'], 16), w, h)
        group, at = poses[at], at + 1
        rows = [[group * 16 + CLEAR] * (w * 8) for _ in range(h * 8)]
        for tx, ty in tiles(w, h):
            for y in range(16):
                for x in range(16):
                    v = poses[at + y * 8 + (x >> 1)]
                    v = v & 15 if x & 1 else v >> 4
                    if tx + x < w * 8 and ty + y < h * 8:
                        rows[ty + y][tx + x] = group * 16 + (v ^ 15 * b[ty + y][tx + x])
            at += 128
        out[p['id']] = rows
    at = 0
    for name, day, a, w, h, right in LAYER2:
        b = bits(day, a, w, h, right)
        out[name] = [[layer2[at + y * w * 8 + x] ^ 255 * b[y][x] for x in range(w * 8)] for y in range(h * 8)]
        at += w * h * 64
    return out


def png(force):
    done = finished()
    sprites, layer2 = palettes() if done else (None, None)
    plain = [0, 0, 0] * 256
    plain[45:48] = [255] * 3
    plain[3 * CLEAR:3 * CLEAR + 3] = [40, 90, 40]
    for name, day, a, w, h, right, sprite in [(p['id'], p['day'], int(p['address'], 16), p['w'], p['h'], True, True) for p in POSES] + \
            [x + (False,) for x in LAYER2]:
        path = png_path(name)
        if os.path.exists(path) and not force:
            continue
        os.makedirs(os.path.dirname(path), exist_ok=True)
        if done:
            rows, pal = done[name], rgb(sprites if sprite else layer2)
        else:
            rows, pal = [[15 if v else CLEAR for v in r] for r in bits(day, a, w, h, right)], plain
        im = Image.new('P', (w * 8, h * 8))
        im.putpalette(pal)
        im.putdata([v for r in rows for v in r])
        im.save(path)


def masks_of_pngs():
    poses, layer2 = bytearray(), bytearray()
    for p in POSES:
        w, h = p['w'], p['h']
        im = Image.open(png_path(p['id']))
        if im.mode != 'P' or im.size != (w * 8, h * 8):
            sys.exit('%s: not a palette PNG of %d x %d' % (p['id'], w * 8, h * 8))
        px = list(im.getdata())
        group = {v >> 4 for v in px}
        if len(group) != 1:
            sys.exit('%s: indexes of more than one group of 16: %s' % (p['id'], sorted(group)))
        b = bits(p['day'], int(p['address'], 16), w, h)
        poses.append(group.pop())
        for tx, ty in tiles(w, h):
            for y in range(16):
                row = []
                for x in range(16):
                    inside = tx + x < w * 8 and ty + y < h * 8
                    row.append((px[(ty + y) * w * 8 + tx + x] & 15) ^ 15 * b[ty + y][tx + x] if inside else CLEAR)
                poses += bytes(row[i] << 4 | row[i + 1] for i in range(0, 16, 2))
    for name, day, a, w, h, right in LAYER2:
        px = list(Image.open(png_path(name)).getdata())
        b = bits(day, a, w, h, right)
        layer2 += bytes(px[y * w * 8 + x] ^ 255 * b[y][x] for y in range(h * 8) for x in range(w * 8))
    return bytes(poses), bytes(layer2)


def header():
    """The poses, and for each day the addresses that show one of them, in order."""
    out, tile = [HEAD, '#define POSES %d\n' % len(POSES), '#define POSE_TILES %d\n' % sum(len(tiles(p['w'], p['h'])) for p in POSES)], 0
    out.append('\n/* day, address, width and height in cells, first tile */\n#define POSE_LIST \\\n')
    for p in POSES:
        out.append('    { %d, %s, %d, %d, %d }, \\\n' % (p['day'], p['address'], p['w'], p['h'], tile))
        tile += len(tiles(p['w'], p['h']))
    for day in (1, 2):
        same = sorted((int(a, 16), n, dx) for n, p in enumerate(POSES) for d, a, dx, _ in p['same'] if d == day)
        out.append('\n#define SAME_%d %d\n/* address, pose, how far to the right */\n#define SAME_LIST_%d \\\n' % (day, len(same), day))
        out += ['    { 0x%04X, %d, %d }, \\\n' % s for s in same]
    return ''.join(out).replace(', \\\n\n', '\n\n').rstrip(', \\\n') + '\n'


def main():
    do = sys.argv[1] if len(sys.argv) > 1 else ''
    if do == 'png':
        png('--force' in sys.argv)
    elif do == 'make':
        poses, layer2 = masks_of_pngs()
        os.makedirs(os.path.join(ROOT, 'src', 'view'), exist_ok=True)
        for path, data in (('gfx/poses.msk', poses), ('gfx/layer2.msk', layer2), ('src/view/poses.h', header().encode())):
            with open(os.path.join(ROOT, path), 'wb') as f:
                f.write(data)
        print(len(poses), 'and', len(layer2), 'bytes of masks')
    elif do == 'check':
        if masks_of_pngs() != read_masks():
            sys.exit('a PNG and its mask differ: run poses.py make')
        print(len(POSES) + len(LAYER2), 'pictures and their masks agree')
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
