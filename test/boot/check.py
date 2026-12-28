#!/usr/bin/env python3
"""usage: check.py RUN_FOLDER. Layer 2 of a run of boot.scn against the loading screen.

Without a mask, each pixel has the Spectrum's colour. With one, it is the index in art/loading/screen.png."""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
run = sys.argv[1]
ram = open(run + '/dump-loading-ram.bin', 'rb').read()[:49152]
if os.path.exists(ROOT + '/gfx/masks/loading/screen.msk'):
    from PIL import Image
    want = Image.open(ROOT + '/art/loading/screen.png').tobytes()
    wrong = sum(a != b for a, b in zip(ram, want))
else:
    pal = open(run + '/dump-loading-pal.bin', 'rb').read()
    scr = open(ROOT + '/original/DECATHLN.TAP', 'rb').read()[265:265 + 6912]
    seen, wrong = {}, 0
    for y in range(192):
        for x in range(256):
            bit = scr[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - (x & 7)) & 1
            at = scr[6144 + (y >> 3) * 32 + (x >> 3)]
            colour = (at & 7 if bit else at >> 3 & 7) | (at >> 3 & 8)
            i = 2 * ram[256 * y + x]
            seen.setdefault(colour if colour & 7 else 0, set()).add(pal[i:i + 2])
    wrong = sum(len(v) != 1 for v in seen.values()) + len(seen) - len(set().union(*seen.values()))
    print({k: [x.hex() for x in v] for k, v in seen.items()})
print('equal' if not wrong else f'DIFFERENT: {wrong}')
sys.exit(bool(wrong))
