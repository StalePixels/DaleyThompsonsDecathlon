#!/usr/bin/env python3
"""The colours of the pictures. Run it to write gfx/palettes/sprites.nxp and layer2.nxp.

A colour is three digits, 0 to 7: red, green, blue.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CLEAR = 3
HIDDEN = '706'      # 0xE3: the picture below shows

# The athlete.
BLACK, HAIR0, HAIR1, _, SKIN0, SKIN1, SKIN2, SKIN3, SKIN4, VEST2, VEST1, VEST0, RED, SHORT0, BLUE, SHORT2 = range(16)
ATHLETE = '000 111 321 706 210 310 421 532 643 777 556 334 710 013 026 247'
# The board: letters, panel, frame.
BOARD = '000 003 015 706 137 777 667 556 760 640 430 777 777 777 777 777'
# The officials: line, jacket, trousers, hat, skin, hair, pistol.
OFFICIAL = '000 112 223 706 335 432 653 775 777 665 421 643 764 322 667 710'
# Things. The program draws lines with 1, 2, 4, 5, 6, 7 and 8.
THINGS = '223 777 556 706 334 420 641 710 000 531 752 310 020 763 642 776'

SPRITES = [ATHLETE, BOARD, OFFICIAL, THINGS]

LAYER2 = {}


def put(first, colours):
    for i, c in enumerate(colours.split()):
        LAYER2[first + i] = c


put(0, '000 777 600 710 760 077 555 222 050 026 717 300 002 020 740 420')
put(16, '777 776 775 774 763 762 751 740')
put(24, '777 677 577 467 457 347 237 137')
LOGO = 32
# red, white, cyan: eight rows each; then the lines across the word, between and in the letters
put(LOGO, '753 742 731 720 710 700 600 500 777 777 777 667 667 557 556 446 477 377 277 177 067 056 046 035 420 334 024 300 223 013 200 012')
CROWD = 64
# Two or three of each: light first.
CROWD_AT = {}
for _name, _colours in (('back', '001 000'), ('skinA', '754 643'), ('skinB', '643 532'), ('skinC', '421 310'), ('black', '322 111'), ('brown', '531 310'),
                        ('blond', '761 640'), ('ginger', '620 410'), ('red', '710 400'), ('green', '162 031'), ('yellow', '772 650'),
                        ('cyan', '277 045'), ('pink', '746 524'), ('white', '777 445'), ('blue', '247 015'), ('cloth', '600 400')):
    CROWD_AT[_name] = CROWD + 2 * len(CROWD_AT)
    put(CROWD_AT[_name], _colours)


def value(colour):
    r, g, b = map(int, colour)
    return bytes([r << 5 | g << 2 | b >> 1, b & 1])


def rgb(colour):
    return tuple(round(int(v) * 255 / 7) for v in colour)


def sprites():
    out = []
    for group in SPRITES:
        out += group.split()
    return out + (['000'] * 3 + [HIDDEN] + ['000'] * 12) * (16 - len(SPRITES))


def layer2():
    return [HIDDEN if i == 227 else LAYER2.get(i, '000') for i in range(256)]


def flat(colours):
    """For a PNG."""
    return [v for c in colours for v in rgb(c)]


def nxp(colours):
    out = b''
    for c in colours:
        out += b'\xE3\x01' if c == HIDDEN else value(c)
    return out


def main():
    folder = os.path.join(ROOT, 'gfx', 'palettes')
    os.makedirs(folder, exist_ok=True)
    for name, colours in (('sprites', sprites()), ('layer2', layer2())):
        assert len(colours) == 256
        if name == 'layer2':
            assert all(value(c)[0] != 0xE3 for i, c in enumerate(colours) if i != 227), 'an index of its own has the hidden colour'
        with open(os.path.join(folder, name + '.nxp'), 'wb') as f:
            f.write(nxp(colours))


if __name__ == '__main__':
    sys.exit(main())
