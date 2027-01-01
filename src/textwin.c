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
TEXT WINDOWS

Palette fades, text file pages and text frames.

Included by unit2.c (module 1D47); see there.
*/

/* 1AD19 */
void FadeOutCustom(int16 color)
{
    int16 reg;

    for (reg = 0; reg < 16; reg++) {
        SetPaletteRegister(reg, color);
        WaitHard(3);
    }
}

/* 1AD44 */
void FadeInCustom(void)
{
    register int16 reg;

    for (reg = 0; reg < 8; reg++) {
        SetPaletteRegister(reg, reg);
        WaitHard(3);
    }
    for (reg = 8; reg < 16; reg++) {
        if (reg != 13) SetPaletteRegister(reg, reg + 8);
        WaitHard(3);
    }
}

/* 1AD90 [sub_1ad90, medium]: draw centered text lines from section "section"
   of a text file (each section: count, then "color .text" lines; '@' ends a
   line early) */
void DrawTextFileSection(char *name, byte section)
{
    int16 color = 1, count = 5;
    char line[44];
    FILE *fp;
    register int16 s, j;

    fp = OpenGroupEntry(name, "r");
    if (fp != NULL) {
        for (s = 0; s < section; s++) {
            fscanf(fp, FMT_SCAN_INT16, &count);
            for (j = 0; j < count; j++) {
                fscanf(fp, FMT_SCAN_COLOR, &color);
                fscanf(fp, FMT_SCAN_TEXT, line);
            }
        }
        fscanf(fp, FMT_SCAN_INT16, &count);
        for (j = 0; j < count; j++) {
            fscanf(fp, FMT_SCAN_COLOR, &color);
            fscanf(fp, FMT_SCAN_TEXT, line);
            for (s = 0; s < 40; s++) {
                if (line[s] == '@') line[s] = 0;
            }
            DrawTextLineCentered(line, 2, (j + 18) * 8, color, 0);
        }
        fclose(fp);
    }
}

/* 1AEBD [sub_1aebd, high]: show page "section" of a text file in the help
   frame */
void ShowTextFilePage(char *name, byte section)
{
    int16 color = 1, count = 5;
    char line[44];
    FILE *fp;
    register int16 s, j;

    fp = OpenGroupEntry(name, "r");
    if (fp != NULL) {
        if (isPageSkip) {
            fclose(fp);
        } else {
            FadeOutCustom(0);
            FillGlyphBox(0x14, 0, 0x13, 0xb8, 0);
            for (s = 0; s < section; s++) {
                fscanf(fp, FMT_SCAN_INT16, &count);
                for (j = 0; j < count; j++) {
                    fscanf(fp, FMT_SCAN_COLOR, &color);
                    fscanf(fp, FMT_SCAN_TEXT, line);
                }
            }
            fscanf(fp, FMT_SCAN_INT16, &count);
            fscanf(fp, FMT_SCAN_COLOR, &color);
            fscanf(fp, FMT_SCAN_TEXT, line);
            for (s = 0; s < 40; s++) {
                if (line[s] == '@') line[s] = 0;
            }
            DrawLargeBackedTextLine(line, 2, 8, 0, 0, color);
            for (j = 1; j < count; j++) {
                fscanf(fp, FMT_SCAN_COLOR, &color);
                fscanf(fp, FMT_SCAN_TEXT, line);
                for (s = 0; s < 40; s++) {
                    if (line[s] == '@') line[s] = 0;
                }
                DrawTextLineCentered(line, 2, (j + 2) * 8, color, 0);
            }
            fclose(fp);
            DrawTextLineCentered("Press any key (or PgUp PgDn ESC). ", 2, 0xb0, 2, 0);
        }
    }
}

/* 1B09B [sub_1b09b, medium]: frame with a title line and count - 1 text
   lines */
void ShowTextPage(int16 top, int16 bottom, int16 count, char *lines[], int16 color)
{
    register int16 j;

    if (isPageSkip) return;
    FadeOutCustom(0);
    FillGlyphBox(0x14, top * 8, 0x13, bottom * 8, color);
    DrawLargeBackedTextLine(lines[0], 2, (top + 1) * 8, color, 0, 0);
    for (j = 1; j < count; j++)
        DrawTextLineCentered(lines[j], 2, (top + j + 2) * 8, color, 0);
    DrawTextLineCentered("Press any key (or PgUp PgDn ESC). ", 2, (bottom - 1) * 8, color, 0);
}

/* 1B157 [sub_1b157, medium]: as ShowTextPage with a color per line */
void ShowTextPageColored(int16 top, int16 bottom, int16 count, char *lines[], int16 color, byte *colors)
{
    register int16 j;

    if (isPageSkip) return;
    FadeOutCustom(0);
    FillGlyphBox(0x14, top * 8, 0x13, bottom * 8, color);
    DrawLargeBackedTextLine(lines[0], 2, (top + 1) * 8, color, 0, 0);
    for (j = 1; j < count; j++)
        DrawTextLineCentered(lines[j], 2, (top + j + 2) * 8, colors[j], 0);
    DrawTextLineCentered("Press any key (or PgUp PgDn ESC). ", 2, (bottom - 1) * 8, color, 0);
}

/* 1B21E [sub_1b21e, medium]: fill a box of inverse glyphs (x is the centre
   column) */
void FillGlyphBox(int16 x, int16 y, int16 w, int16 h, int16 color)
{
    register int16 cx, cy;

    for (cy = y + 8; cy < y + h; cy += 8) {
        for (cx = x - w + 1; cx < x + w - 1; cx++)
            DrawGlyphInverse(fontTiles, cx, cy, color);
    }
}

/* 1B266: open a text frame from the centre outwards (tile set "set" of
   fontBackground), wait "delay" per step */
void DrawTextFrame(int16 x, int16 y, int16 w, int16 h, int16 set, int16 delay, int16 color)
{
    int16 row, count, half, wid;
    register int16 cx;

    SDL_ONLY(ScenePlain();)     /* the frame may be wider than the playfield */
    set = set * 1600 + 400;
    half = (abs)(w / 2);
    outport(0x3ce, 5);
    cx = x;
    wid = 0;
    for (count = w; count > 0; count--) {
        cx--;
        wid += 2;
        DrawSpriteTile(fontBackground + set, cx, y);
        DrawSpriteTile(fontBackground + set + 0xf0, cx, y + h - 8);
        DrawSpriteTile(fontBackground + set + 0x50, cx + wid - 1, y);
        DrawSpriteTile(fontBackground + set + 0xa0, cx + wid - 1, y + h - 8);
        DrawSpriteTile(fontBackground + set + 0x140, cx + wid - 1, y + h);
        DrawSpriteTile(fontBackground + set + 0x140, cx + wid, y + h - 8);
        DrawSpriteTile(fontBackground + set + 0x140, cx + wid, y + h);
        DrawSpriteTile(fontBackground + set + 0x28, cx + 1, y);
        DrawSpriteTile(fontBackground + set + 0xc8, cx + 1, y + h - 8);
        DrawSpriteTile(fontBackground + set + 0x140, cx + 1, y + h);
        DrawSpriteTile(fontBackground + set + 0x28, cx + wid - 2, y);
        DrawSpriteTile(fontBackground + set + 0xc8, cx + wid - 2, y + h - 8);
        DrawSpriteTile(fontBackground + set + 0x140, cx + wid - 2, y + h);
        for (row = y + 8; row < y + h - 8; row += 8) {
            DrawGlyphInverse(fontTiles, cx + 1, row, color);
            DrawGlyphInverse(fontTiles, cx + wid - 2, row, color);
            DrawSpriteTile(fontBackground + set + 0x118, cx, row);
            DrawSpriteTile(fontBackground + set + 0x78, cx + wid - 1, row);
            DrawSpriteTile(fontBackground + set + 0x140, cx + wid, row);
        }
        WaitHard(delay);
    }
}
