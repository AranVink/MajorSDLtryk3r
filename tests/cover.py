#!/usr/bin/env python3
"""Print where the test's magenta cover is in a 24 or 32-bit BMP: WIDTHxHEIGHT+X+Y, or "none"."""
import struct
import sys

data = open(sys.argv[1], "rb").read()
offset, = struct.unpack_from("<I", data, 10)
width, height = struct.unpack_from("<ii", data, 18)
size = struct.unpack_from("<H", data, 28)[0] // 8
stride = (width * size + 3) & ~3
xs, ys = [], []
for row in range(abs(height)):
    y = row if height < 0 else height - 1 - row
    for x in range(width):
        start = offset + row * stride + x * size
        b, g, r = data[start:start + 3]
        if r > 225 and g < 30 and b > 225:
            xs.append(x)
            ys.append(y)
print(f"{max(xs) - min(xs) + 1}x{max(ys) - min(ys) + 1}+{min(xs)}+{min(ys)}" if xs else "none")
