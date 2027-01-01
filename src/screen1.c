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
FULL-SCREEN IMAGES, PART 1

Loading and showing full-screen images, 40x25 tile screens, and page fills and
copies.

Included by unit1.c (module 1135); see there.
*/

/* 01354 */
int16 LoadFullscreenImage(char *name)
{
    FILE *fp = OpenGroupEntry(name, "rb");
    SDL_ONLY(ScenePlain();)

    fread(fullscreenImage, 32000, 1, fp);
    fclose(fp);

    return 1;
}

/* 013A2: copy the planar image (4 x 8000 bytes) to the draw page */
void pascal CopyFullscreenImageToEGA(void)
{
    EGA_PTR dest = EGA_ADDRESS(0);
    register int16 i;

    outport(0x3ce, 5);

    outport(0x3c4, 0x0102);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, fullscreenImage[i]);

    outport(0x3c4, 0x0202);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, *(fullscreenImage + i + 8000));

    outport(0x3c4, 0x0402);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, *(fullscreenImage + i + 16000));

    outport(0x3c4, 0x0802);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, *(fullscreenImage + i + 24000));

    outport(0x3c4, 0x0f02);
    outport(0x3ce, 0x0105);
}

/* 014AC [sub_014ac, high]: reveal the image from the middle outwards, `step`
   rows at a time */
void pascal RevealFullscreenImage(int16 step)
{
    EGA_PTR dest = EGA_ADDRESS(0);
    register int16 x;
    register int16 y;

    outport(0x3ce, 5);

    outport(0x3c4, 0x0102);
    for (y = 0; y < 100; y += step) {
        for (x = 0; x < 40; x++) {
            EGA_WRITE(dest + 3999 - x - y * 40 + drawPageOffset, *(fullscreenImage + 3999 - x - y * 40));
            EGA_WRITE(dest + x + y * 40 + drawPageOffset + 4000, *(fullscreenImage + x + y * 40 + 4000));
        }
    }
    WaitHard(4);

    outport(0x3c4, 0x0202);
    for (y = 0; y < 100; y += step) {
        for (x = 0; x < 40; x++) {
            EGA_WRITE(dest + 3999 - x - y * 40 + drawPageOffset, *(fullscreenImage + 3999 - x - y * 40 + 8000));
            EGA_WRITE(dest + x + y * 40 + drawPageOffset + 4000, *(fullscreenImage + x + y * 40 + 12000));
        }
    }
    WaitHard(4);

    outport(0x3c4, 0x0402);
    for (y = 0; y < 100; y += step) {
        for (x = 0; x < 40; x++) {
            EGA_WRITE(dest + 3999 - x - y * 40 + drawPageOffset, *(fullscreenImage + 3999 - x - y * 40 + 16000));
            EGA_WRITE(dest + x + y * 40 + drawPageOffset + 4000, *(fullscreenImage + x + y * 40 + 20000));
        }
    }
    WaitHard(4);

    outport(0x3c4, 0x0802);
    for (y = 0; y < 100; y += step) {
        for (x = 0; x < 40; x++) {
            EGA_WRITE(dest + 3999 - x - y * 40 + drawPageOffset, *(fullscreenImage + 3999 - x - y * 40 + 24000));
            EGA_WRITE(dest + x + y * 40 + drawPageOffset + 4000, *(fullscreenImage + x + y * 40 + 28000));
        }
    }
    WaitHard(4);

    outport(0x3c4, 0x0f02);
    outport(0x3ce, 0x0105);
}

/* 01738 [sub_01738, medium]: like RevealFullscreenImage, but the image rows
   advance one at a time while the screen rows advance `step` at a time */
void pascal RevealFullscreenImageStretched(int16 step)
{
    int16 row;
    EGA_PTR dest = EGA_ADDRESS(0);
    register int16 x;
    register int16 y;

    outport(0x3ce, 5);

    outport(0x3c4, 0x0102);
    row = 0;
    for (y = 0; y < 100; y += step) {
        for (x = 0; x < 40; x++) {
            EGA_WRITE(dest + 3999 - x - y * 40 + drawPageOffset, *(fullscreenImage + 3999 - x - row * 40));
            EGA_WRITE(dest + x + y * 40 + drawPageOffset + 4000, *(fullscreenImage + x + row * 40 + 4000));
        }
        row++;
    }
    WaitHard(4);

    outport(0x3c4, 0x0202);
    row = 0;
    for (y = 0; y < 100; y += step) {
        for (x = 0; x < 40; x++) {
            EGA_WRITE(dest + 3999 - x - y * 40 + drawPageOffset, *(fullscreenImage + 3999 - x - row * 40 + 8000));
            EGA_WRITE(dest + x + y * 40 + drawPageOffset + 4000, *(fullscreenImage + x + row * 40 + 12000));
        }
        row++;
    }
    WaitHard(4);

    outport(0x3c4, 0x0402);
    row = 0;
    for (y = 0; y < 100; y += step) {
        for (x = 0; x < 40; x++) {
            EGA_WRITE(dest + 3999 - x - y * 40 + drawPageOffset, *(fullscreenImage + 3999 - x - row * 40 + 16000));
            EGA_WRITE(dest + x + y * 40 + drawPageOffset + 4000, *(fullscreenImage + x + row * 40 + 20000));
        }
        row++;
    }
    WaitHard(4);

    outport(0x3c4, 0x0802);
    row = 0;
    for (y = 0; y < 100; y += step) {
        for (x = 0; x < 40; x++) {
            EGA_WRITE(dest + 3999 - x - y * 40 + drawPageOffset, *(fullscreenImage + 3999 - x - row * 40 + 24000));
            EGA_WRITE(dest + x + y * 40 + drawPageOffset + 4000, *(fullscreenImage + x + row * 40 + 28000));
        }
        row++;
    }
    WaitHard(4);

    outport(0x3c4, 0x0f02);
    outport(0x3ce, 0x0105);
}

/* 019EC */
void DrawFullscreenImage(char *name)
{
    LoadFullscreenImage(name);
    CopyFullscreenImageToEGA();
}

/* 01A01 [sub_01a01, high]: copy only the intensity plane of the image */
void CopyFullscreenImageIntensity(void)
{
    EGA_PTR dest = EGA_ADDRESS(0);
    register int16 i;

    outport(0x3ce, 5);
    outport(0x3c4, 0x0802);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, *(fullscreenImage + i + 24000));
    outport(0x3c4, 0x0f02);
    outport(0x3ce, 0x0105);
}

/* 01A79 [sub_01a79, medium]: load the 4000-byte tile background drawn behind
   text (fontback.dr1) into fontBackground */
int16 LoadFontBackground(char *name)
{
    FILE *fp = OpenGroupEntry(name, "rb");

    fread(fontBackground, 4000, 1, fp);
    fclose(fp);

    return 1;
}

/* 01AC7 [sub_01ac7, medium]: draw a 40x25 screen of 8x8 tiles from fontBackground */
void pascal DrawFontBackground(void)
{
    register int16 x;
    register int16 y;

    outport(0x3ce, 5);
    for (y = 0; y < 25; y++) {
        for (x = 0; x < 40; x++) {
            DrawSpriteTile(fontBackground + x * 40 + y * 1600, x, y * 8);
        }
    }
    outport(0x3ce, 0x0105);
}

/* 01B2E [sub_01b2e, medium]: load a tile background into fontBackground and draw it;
   no callers */
void ShowFontBackground(char *name)
{
    LoadFontBackground(name);
    DrawFontBackground();
}

/* 01B43 [sub_01b43, medium]: load a 40000-byte screen of 8x8 tiles into
   fullscreenImage */
int16 LoadTileScreen(char *name)
{
    FILE *fp = OpenGroupEntry(name, "rb");

    fread(fullscreenImage, 40000U, 1, fp);
    fclose(fp);

    return 1;
}

/* 01B91 [sub_01b91, medium]: draw a 40x25 screen of 8x8 tiles from
   fullscreenImage */
void pascal DrawTileScreen(void)
{
    register int16 x;
    register int16 y;

    outport(0x3ce, 5);
    for (y = 0; y < 25; y++) {
        for (x = 0; x < 40; x++) {
            DrawSpriteTile(fullscreenImage + x * 40 + y * 1600, x, y * 8);
        }
    }
    outport(0x3ce, 0x0105);
}

/* 01BF8 [sub_01bf8, medium]: load a tile screen and draw it; no callers */
void ShowTileScreen(char *name)
{
    LoadTileScreen(name);
    DrawTileScreen();
}

/* 01C0D [sub_01c0d, medium]: draw a w x h block of tiles from
   fullscreenImage */
void DrawTileScreenBlock(int16 x, int16 y, int16 w, int16 h, int16 srcx, int16 srcy)
{
    word ofs = srcx * 40 + srcy * 1600;
    register int16 i;
    register int16 j;

    outport(0x3ce, 5);
    for (j = h; j > 0; j--) {
        for (i = w; i > 0; i--) {
            DrawSpriteTile(fullscreenImage + ofs - i * 40 - j * 1600, x - i, (y - j) * 8);
        }
    }
    outport(0x3ce, 0x0105);
}

/* 01CA2 [sub_01ca2, high]: fill the draw page with one colour, plane by
   plane */
void pascal FillDrawPage(int16 color, register int16 delay)
{
    EGA_PTR dest = EGA_ADDRESS(0);
    int16 blue = 0;
    int16 green = 0;
    int16 red = 0;
    int16 intensity = 0;
    register int16 i;

    SDL_ONLY(ScenePlain();)
    if (1 & color) blue = 0xff;
    if (2 & color) green = 0xff;
    if (4 & color) red = 0xff;
    if (8 & color) intensity = 0xff;

    outport(0x3ce, 5);

    outport(0x3c4, 0x0102);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, intensity);
    if (delay) WaitHard(delay);

    outport(0x3c4, 0x0202);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, red);
    if (delay) WaitHard(delay);

    outport(0x3c4, 0x0402);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, green);
    if (delay) WaitHard(delay);

    outport(0x3c4, 0x0802);
    for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + drawPageOffset, blue);

    outport(0x3c4, 0x0f02);
    outport(0x3ce, 0x0105);
}

/* 01E0B [sub_01e0b, high]: copy the other page to `page`, one plane at a
   time */
void pascal CopyPage(int16 page, int16 delay)
{
    EGA_PTR dest = EGA_ADDRESS(0);
    word src;
    int16 planes[4] = {0x0102, 0x0202, 0x0402, 0x0802};
    register int16 i;
    register int16 plane;

    page = page << 13;
    src = !page << 13;

    outport(0x3ce, 0x0105);
    for (plane = 0; plane < 4; plane++) {
        outport(0x3c4, planes[plane]);
        for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + page, EGA_READ(dest + i + src));
        WaitHard(delay);
    }
    outport(0x3c4, 0x0f02);
    outport(0x3ce, 0x0105);
}

/* 01ECA [sub_01eca, high]: like CopyPage, calling WaitUntilTick(a * plane + b)
   after each plane */
void pascal CopyPageTimed(int16 page, int16 b, int16 a)
{
    EGA_PTR dest = EGA_ADDRESS(0);
    word src;
    int16 planes[4] = {0x0102, 0x0202, 0x0402, 0x0802};
    register int16 i;
    register int16 plane;

    page = page << 13;
    src = !page << 13;

    outport(0x3ce, 0x0105);
    for (plane = 0; plane < 4; plane++) {
        outport(0x3c4, planes[plane]);
        for (i = 0; i < 8000; i++) EGA_WRITE(dest + i + page, EGA_READ(dest + i + src));
        WaitUntilTick(a * plane + b);
    }
    outport(0x3c4, 0x0f02);
    outport(0x3ce, 0x0105);
}
