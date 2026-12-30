#!/usr/bin/env python3
"""Write a Windows CE icon resource using the Palm launcher artwork."""
import struct
import sys
from pathlib import Path

from mkicon import COLOURS, SMALL, charmap, hires


def bitmap(grid):
    """4-bit colour pixels and a 1-bit transparency mask, both bottom up."""
    size = len(grid)
    keys = 'HABCDdRrPpWws'
    palette = b''.join(bytes((*reversed(COLOURS[16][k]), 0)) for k in keys)
    pixels = bytearray()
    mask = bytearray()
    for row in reversed(grid):
        bits = 0
        for x, k in enumerate(row):
            if x % 2 == 0:
                pixels.append(0)
            if k == '.':
                bits |= 1 << (31 - x)
            else:
                pixels[-1] |= keys.index(k) << (4 if x % 2 == 0 else 0)
        mask += bits.to_bytes(4, 'big')
    header = struct.pack('<IiiHHIIiiII', 40, size, size * 2, 1, 4, 0,
                         len(pixels) + len(mask), 0, 0, 0, 0)
    return header + palette.ljust(64, b'\0') + pixels + mask


def resource(kind, number, data, flags=0):
    # Numeric type and name, neutral language, DWORD alignment.
    header = struct.pack('<IIHHHHIHHII', len(data), 32, 0xffff, kind,
                         0xffff, number, 0, flags, 0, 0, 0)
    return header + data + bytes(-len(data) % 4)


def icon():
    small = charmap([''] * 3 + SMALL, 16, 16)
    large = hires(32, 32, cx=16, cy=23, rx=15, ry=8, pole=15, top=1,
                  flag_len=12, flag_h=11, ball=(9, 22), br=3, stripe_w=4)
    res = resource(0, 0, b'')
    group = struct.pack('<HHH', 0, 1, 2)
    for number, grid in enumerate((large, small), 1):
        data = bitmap(grid)
        res += resource(3, number, data, 0x1010)  # RT_ICON
        group += struct.pack('<BBBBHHIH', len(grid), len(grid), 16, 0,
                             1, 4, len(data), number)
    return res + resource(14, 1, group, 0x1030)  # RT_GROUP_ICON


if __name__ == '__main__':
    Path(sys.argv[1]).write_bytes(icon())
