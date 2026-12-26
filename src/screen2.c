/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * Based on STRYKER.EXE distributed with "Major Stryker"
 * Copyright (c) 1993 Apogee Software, Ltd.
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
FULL-SCREEN IMAGES, PART 2

A fill of two 26-byte wide columns in one plane. Nothing in the game calls it.
It follows the second block of initialized data, which unit1.c keeps in place.

Included by unit1.c (module 1135); see there.
*/

/* 01F8F [sub_01f8f, low]: fill two 26-byte wide columns in one plane */
void pascal FillColumnPair(int16 plane, int16 left, int16 right)
{
    EGA_PTR dest = EGA_ADDRESS(0);
    register int16 x;
    register int16 row;

    outport(0x3ce, 5);
    switch (plane) {
    case 1:
        outport(0x3c4, 0x0102);
        break;
    case 2:
        outport(0x3c4, 0x0202);
        break;
    case 3:
        outport(0x3c4, 0x0402);
        break;
    case 4:
        outport(0x3c4, 0x0802);
        break;
    }
    for (row = 642; row < 7040; row += 80) {
        for (x = 0; x < 26; x++) EGA_WRITE(dest + x + row + drawPageOffset, left);
        for (x = 40; x < 66; x++) EGA_WRITE(dest + x + row + drawPageOffset, right);
    }
    outport(0x3c4, 0x0f02);
    outport(0x3ce, 0x0105);
}
