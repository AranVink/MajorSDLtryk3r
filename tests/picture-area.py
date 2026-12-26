#!/usr/bin/env python3
"""Print the box of non-black pixels in a 24-bit BMP file, as WIDTHxHEIGHT+X+Y."""
import struct
import sys

data = open(sys.argv[1], 'rb').read()
offset, = struct.unpack_from('<I', data, 10)
width, height = struct.unpack_from('<ii', data, 18)
depth, = struct.unpack_from('<H', data, 28)
size, stride = depth // 8, (width * depth // 8 + 3) & ~3
height = abs(height)
rows = [y for y in range(height) if any(data[offset + y * stride:offset + y * stride + width * size])]
cols = [x for x in range(width)
        if any(any(data[offset + y * stride + x * size:offset + y * stride + x * size + 3]) for y in rows)]
print('%dx%d+%d+%d' % (cols[-1] - cols[0] + 1, rows[-1] - rows[0] + 1, cols[0], rows[0]))
