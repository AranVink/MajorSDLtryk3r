#!/usr/bin/env python3
"""Do two BMP files show the same picture? Colours may differ by 2 of 255, from rounding.

usage: same-picture.py A B [LEFT TOP WIDTH HEIGHT]     only compare this box
"""
import struct
import sys


def read(name):
    data = open(name, 'rb').read()
    offset, = struct.unpack_from('<I', data, 10)
    size = struct.unpack_from('<iiHH', data, 18)
    return size, data[offset:]


(size1, a), (size2, b) = read(sys.argv[1]), read(sys.argv[2])
if size1 != size2 or len(a) != len(b):
    sys.exit('not the same size')
if len(sys.argv) > 3:
    left, top, width, height = map(int, sys.argv[3:7])
    bytes_, stride = size1[3] // 8, (size1[0] * size1[3] // 8 + 3) & ~3
    rows = range(top, top + height) if size1[1] < 0 else range(size1[1] - top - height, size1[1] - top)
    a, b = (b''.join(p[y * stride + left * bytes_:y * stride + (left + width) * bytes_] for y in rows) for p in (a, b))
worst = max(abs(x - y) for x, y in zip(a, b))
if worst > 2:
    sys.exit('%s and %s differ by up to %d' % (sys.argv[1], sys.argv[2], worst))
