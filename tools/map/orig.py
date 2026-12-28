#!/usr/bin/env python3
"""Memory as each day of the original has it after loading, from original/DECATHLN.TAP.

day(n) gives (MEM, SRC) for day 1 or 2. MEM is 64K. SRC has the file offset of
each byte, or -1 for a byte that the file does not have.
"""
import os
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build', 'map')
TAP = open(os.path.join(ROOT, 'original', 'DECATHLN.TAP'), 'rb').read()

# The file offset of each day's block. Both are for 0x4000, with the loading screen first.
BLOCKS = {1: 265, 2: 0xBFB8 + 3}
FIRST, LENGTH = 0x4000, 48616


def day(n):
    mem, src = bytearray(65536), [-1] * 65536
    mem[FIRST:FIRST + LENGTH] = TAP[BLOCKS[n]:BLOCKS[n] + LENGTH]
    src[FIRST:FIRST + LENGTH] = range(BLOCKS[n], BLOCKS[n] + LENGTH)
    return mem, src


def png(path, rows, scale=1):
    """Writes rows of (r, g, b) pixels."""
    raw = b''
    for row in rows:
        raw += (b'\0' + b''.join(bytes(p) * scale for p in row)) * scale

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))
    head = struct.pack('>IIBBBBB', len(rows[0]) * scale, len(rows) * scale, 8, 2, 0, 0, 0)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', head) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def colour(attr, ink):
    c = attr & 7 if ink else attr >> 3 & 7
    level = 255 if attr & 64 else 205
    return tuple(level if c & bit else 0 for bit in (2, 4, 1))


def screen_rows(screen):
    return [[colour(screen[6144 + (y >> 3) * 32 + (x >> 3)],
                    screen[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1)
             for x in range(256)] for y in range(192)]
