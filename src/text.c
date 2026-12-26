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
TEXT AND NUMBERS

Drawing text and numbers in the 8x8 and 16x16 fonts, plain or over a tile-
screen background.

Included by unit1.c (module 1135); see there.
*/

/* 0207E: draw `value` right-aligned so that its last digit is at column x */
void pascal DrawNumberFlushRight(dword value, int16 x, int16 y, int16 color, int16 mode)
{
    byte text[16];
    register int16 i;
    register int16 len;

    outport(0x3ce, 5);
    ultoa(value, text, 10);
    len = strlen(text);

    if (mode == 0) {
        for (i = len - 1; i >= 0; i--) {
            DrawGlyph(fontTiles + (text[len - i - 1] - '0') * 8 + 128, x - i, y, color);
        }
    } else {
        for (i = len - 1; i >= 0; i--) {
            DrawGlyphInverse(fontTiles + (text[len - i - 1] - '0') * 8 + 128, x - i, y, color);
        }
    }
}

/* 02156: draw `value` bottom-aligned in column x, last digit at pixel row y */
void pascal DrawNumberVertical(dword value, int16 x, int16 y, int16 color, int16 mode)
{
    byte text[16];
    register int16 i;
    register int16 len;

    outport(0x3ce, 5);
    ultoa(value, text, 10);
    len = strlen(text);

    if (mode == 0) {
        for (i = len - 1; i >= 0; i--) {
            DrawGlyph(fontTiles + (text[len - i - 1] - '0') * 8 + 128, x, y - i * 8, color);
        }
    } else {
        for (i = len - 1; i >= 0; i--) {
            DrawGlyphInverse(fontTiles + (text[len - i - 1] - '0') * 8 + 128, x, y - i * 8, color);
        }
    }
}

/* 0223E */
void pascal DrawTextLine(byte *text, register int16 x, int16 y, int16 color, int16 mode)
{
    register int16 i = 0;

    outport(0x3ce, 5);

    if (mode == 0) {
        while (text[i] != '\0') {
            if (text[i] >= 'a') {
                DrawGlyph(fontTiles + (text[i] - 'a') * 8 + 472, x + i, y, color);
            } else {
                DrawGlyph(fontTiles + (text[i] - ' ') * 8, x + i, y, color);
            }
            i++;
        }
    } else {
        while (text[i] != '\0') {
            if (text[i] >= 'a') {
                DrawGlyphInverse(fontTiles + (text[i] - 'a') * 8 + 472, x + i, y, color);
            } else {
                DrawGlyphInverse(fontTiles + (text[i] - ' ') * 8, x + i, y, color);
            }
            i++;
        }
    }
}

/* 02357: draw text downwards from pixel row y in column x */
void pascal DrawTextVertical(byte *text, register int16 x, int16 y, int16 color, int16 mode)
{
    register int16 i = 0;

    outport(0x3ce, 5);

    if (mode == 0) {
        while (text[i] != '\0') {
            if (text[i] >= 'a') {
                DrawGlyph(fontTiles + (text[i] - 'a') * 8 + 472, x, y + i * 8, color);
            } else {
                DrawGlyph(fontTiles + (text[i] - ' ') * 8, x, y + i * 8, color);
            }
            i++;
        }
    } else {
        while (text[i] != '\0') {
            if (text[i] >= 'a') {
                DrawGlyphInverse(fontTiles + (text[i] - 'a') * 8 + 472, x, y + i * 8, color);
            } else {
                DrawGlyphInverse(fontTiles + (text[i] - ' ') * 8, x, y + i * 8, color);
            }
            i++;
        }
    }
}

/* 0248B [sub_0248b, high]: draw text over a background taken from the fontBackground
   tile screen */
void pascal DrawBackedTextLine(byte *text, register int16 x, int16 y, int16 color, int16 row, int16 col)
{
    register int16 i = 0;

    outport(0x3ce, 5);
    row = row % 25;

    while (text[i] != '\0') {
        if (text[i] != ' ') {
            DrawSpriteTile(fontBackground + col * 40 + (i % 10) * 40 + row * 1600, x + i, y);
        }
        if (text[i] >= 'a') {
            DrawGlyphInverse(fontTiles + (text[i] - 'a') * 8 + 472, x + i, y, color);
        } else {
            DrawGlyphInverse(fontTiles + (text[i] - ' ') * 8, x + i, y, color);
        }
        i++;
    }
}

/* 0257F [sub_0257f, high]: centred DrawBackedTextLine */
void pascal DrawBackedTextLineCentered(byte *text, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    register int16 len;

    len = strlen(text);
    x = 20 - len / 2;
    DrawBackedTextLine(text, x, y, color, row, col);
}

/* 025BF */
void pascal DrawTextLineCentered(byte *text, int16 x, int16 y, int16 color, int16 mode)
{
    register int16 len;

    len = strlen(text);
    x = 20 - len / 2;
    DrawTextLine(text, x, y, color, mode);
}

/* 025FC [sub_025fc, high]: draw a number over a background taken from the
   fontBackground tile screen */
void pascal DrawBackedNumberFlushRight(dword value, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    int16 len;
    byte text[16];
    register int16 i;
    register int16 j;

    j = i = 0;
    outport(0x3ce, 5);
    ultoa(value, text, 10);
    len = strlen(text);
    row = row % 25;

    for (i = len - 1; i >= 0; i--) {
        DrawSpriteTile(fontBackground + col * 40 + (i % 10) * 40 + row * 1600, x + j, y);
        DrawGlyphInverse(fontTiles + (text[i] - '0') * 8 + 128, x + j, y, color);
        j--;
    }
}

/* 026D6: 16x16 digits, right-aligned at column x */
void pascal DrawLargeNumberFlushRight(dword value, int16 x, int16 y, int16 color, int16 mode)
{
    int16 len;
    byte text[16];
    register int16 i;
    register int16 j = 0;

    outport(0x3ce, 5);
    ultoa(value, text, 10);
    len = strlen(text);

    if (mode == 0) {
        for (i = len - 1; i >= 0; i--) {
            DrawLargeGlyph(fontTiles + (text[i] - '0') * 32 + 1192, x + j, y, color);
            j -= 2;
        }
    } else {
        for (i = len - 1; i >= 0; i--) {
            DrawLargeGlyphInverse(fontTiles + (text[i] - '0') * 32 + 1192, x + j, y, color);
            j -= 2;
        }
    }
}

/* 027A2: 16x16 text. Note the inverse branch draws lowercase normally. */
void pascal DrawLargeTextLine(byte *text, int16 x, int16 y, int16 color, int16 mode)
{
    register int16 i;
    register int16 j;

    j = i = 0;
    outport(0x3ce, 5);

    if (mode == 0) {
        while (text[i] != '\0') {
            if (text[i] >= 'a') {
                DrawLargeGlyph(fontTiles + (text[i] - 'a') * 32 + 2568, x + j, y, color);
            } else {
                DrawLargeGlyph(fontTiles + (text[i] - ' ') * 32 + 680, x + j, y, color);
            }
            i++;
            j += 2;
        }
    } else {
        while (text[i] != '\0') {
            if (text[i] >= 'a') {
                DrawLargeGlyph(fontTiles + (text[i] - 'a') * 32 + 2568, x + j, y, color);
            } else {
                DrawLargeGlyphInverse(fontTiles + (text[i] - ' ') * 32 + 680, x + j, y, color);
            }
            i++;
            j += 2;
        }
    }
}

/* 028C3: 16x16 digits downwards, `spacing` pixels apart per 16 */
void pascal DrawLargeNumberVertical(dword value, int16 x, int16 y, int16 color, int16 spacing)
{
    int16 len;
    byte text[16];
    register int16 i;
    register int16 j = 0;

    outport(0x3ce, 5);
    ultoa(value, text, 10);
    len = strlen(text);

    for (i = 0; i < len; i++) {
        DrawLargeGlyph(fontTiles + (text[len - i - 1] - '0') * 32 + 1192, x, y + spacing * j, color);
        j += 16;
    }
}

/* 02956 [sub_02956, high]: 16x16 text over a background from the fontBackground tile
   screen */
void pascal DrawLargeBackedTextLine(byte *text, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    int16 row2;
    register int16 i;
    register int16 j;

    j = i = 0;
    outport(0x3ce, 5);
    row2 = (row + 1) % 25;
    row = row % 25;

    while (text[i] != '\0') {
        if (text[i] != ' ') {
            DrawSpriteTile(fontBackground + col * 40 + (i % 10) * 40 + row * 1600, x + j, y);
            DrawSpriteTile(fontBackground + col * 40 + ((i + 1) % 10) * 40 + row * 1600, x + j + 1, y);
            DrawSpriteTile(fontBackground + col * 40 + (i % 10) * 40 + row2 * 1600, x + j, y + 8);
            DrawSpriteTile(fontBackground + col * 40 + ((i + 1) % 10) * 40 + row2 * 1600, x + j + 1, y + 8);
        }
        if (text[i] >= 'a') {
            DrawLargeGlyphInverse(fontTiles + (text[i] - 'a') * 32 + 2568, x + j, y, color);
        } else {
            DrawLargeGlyphInverse(fontTiles + (text[i] - ' ') * 32 + 680, x + j, y, color);
        }
        i++;
        j += 2;
    }
}

/* 02B38 [sub_02b38, high]: centred 16x16 text over the tile-screen
   background */
void pascal DrawLargeBackedTextCentered(byte *text, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    register int16 len;

    len = strlen(text);
    x = 20 - len;
    DrawLargeBackedTextLine(text, x, y, color, row, col);
}

/* 02B70 [sub_02b70, high]: 16x16 number over the tile-screen background */
void pascal DrawLargeBackedNumberFlushRight(dword value, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    int16 row2;
    int16 len;
    byte text[16];
    register int16 i;
    register int16 j;

    j = i = 0;
    outport(0x3ce, 5);
    ultoa(value, text, 10);
    len = strlen(text);
    row2 = (row + 1) % 25;
    row = row % 25;

    for (i = len - 1; i >= 0; i--) {
        DrawSpriteTile(fontBackground + col * 40 + (i % 10) * 40 + row * 1600, x + j, y);
        DrawSpriteTile(fontBackground + col * 40 + ((i + 1) % 10) * 40 + row * 1600, x + j + 1, y);
        DrawSpriteTile(fontBackground + col * 40 + (i % 10) * 40 + row2 * 1600, x + j, y + 8);
        DrawSpriteTile(fontBackground + col * 40 + ((i + 1) % 10) * 40 + row2 * 1600, x + j + 1, y + 8);
        DrawLargeGlyphInverse(fontTiles + (text[i] - '0') * 32 + 1192, x + j, y, color);
        j -= 2;
    }
}
