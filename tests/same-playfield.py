#!/usr/bin/env python3
"""Tell whether two screenshots of the game (320x200, BMP) have the same playfield."""
import struct
import sys


def playfield(name):
    data = open(name, 'rb').read()
    offset, = struct.unpack_from('<I', data, 10)
    width, height = struct.unpack_from('<ii', data, 18)
    size = struct.unpack_from('<H', data, 28)[0] // 8
    stride = (width * size + 3) & ~3
    rows = range(16, 176) if height < 0 else range(height - 176, height - 16)
    return [data[offset + y * stride + 16 * size:offset + y * stride + 272 * size] for y in rows]


sys.exit(playfield(sys.argv[1]) != playfield(sys.argv[2]))
