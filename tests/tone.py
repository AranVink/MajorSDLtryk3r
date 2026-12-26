#!/usr/bin/env python3
"""Is the last second of a STRYKORE_AUDIO file a sine of the given frequency?

usage: tests/tone.py FILE.raw FREQUENCY
"""
import array
import math
import sys

RATE = 49716
samples = array.array('h', open(sys.argv[1], 'rb').read())[::2][-RATE:]
step = 2 * math.pi * float(sys.argv[2]) / RATE
power = sum(s * s for s in samples)
real = sum(s * math.cos(i * step) for i, s in enumerate(samples))
imaginary = sum(s * math.sin(i * step) for i, s in enumerate(samples))
share = 2 * (real ** 2 + imaginary ** 2) / (len(samples) * power) if power else 0
print('%s: %.0f%% of the sound is at %s Hz' % (sys.argv[1], share * 100, sys.argv[2]))
sys.exit(share < 0.95)
