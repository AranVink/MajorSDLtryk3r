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
SPRITES AND TILES

Drawing actor, backdrop and sprite tiles, the curtain effects, and on-screen
tests.

Included by unit1.c (module 1135); see there.
*/

/* 05260 */
void SetDrawPage(int16 page)
{
    drawPageNumber = page;
    SelectDrawPage(page);
    drawPageOffset = page << 13;
}

/* 0527F: 16x16 masked tile from the actors.drN set */
void DrawActorTile(int16 tile, int16 x, int16 y)
{
    DrawMaskedTile(introTiles + tile * 160, x, y);
}

/* 052A5: 16x16 masked tile from the actors2.drN set */
void DrawActor2Tile(int16 tile, int16 x, int16 y)
{
    DrawMaskedTile(actors2Tiles + tile * 160, x, y);
}

/* 052CB */
void DrawActorTileIntensity(int16 tile, int16 x, int16 y)
{
    if (IsOnScreen(x, y)) {
        DrawMaskedTileIntensityOnly(introTiles + tile * 160, x, y);
    }
}

/* 05302 */
void DrawBackdropTile(int16 tile, int16 x, int16 y)
{
    if (IsOnScreen(x, y)) {
        DrawMaskedTile(maskedTiles + tile * 160, x, y);
    }
}

#ifdef PLATFORM_SDL
/* Not in the DOS game: the wide screen may show what is beside the playfield. */
void RecordHiddenSprite(int16 tile, int16 x, int16 y)
{
    if (tile < 400) SceneHiddenSprite(introTiles + tile * 160, x, y);
    else if (tile < 800) SceneHiddenSprite(actors2Tiles + (tile - 400) * 160, x, y);
    else SceneHiddenSprite(actors3Tiles + (tile - 800) * 160, x, y);
}
#endif

/* 05339: tile number across the three actor sets (0..399, 400..799, 800..) */
void DrawSprite(register int16 tile, register int16 x, int16 y)
{
    if (IsOnScreen(x, y)) {
        if (tile < 400) {
            DrawMaskedTile(introTiles + tile * 160, x, y);
        } else if (tile < 800) {
            DrawMaskedTile(actors2Tiles + (tile - 400) * 160, x, y);
        } else {
            DrawMaskedTile(actors3Tiles + (tile - 800) * 160, x, y);
        }
    }
    SDL_ONLY(else RecordHiddenSprite(tile, x, y);)
}

/* 053CB: identical to DrawSprite */
void DrawSprite2(register int16 tile, register int16 x, int16 y)
{
    if (IsOnScreen(x, y)) {
        if (tile < 400) {
            DrawMaskedTile(introTiles + tile * 160, x, y);
        } else if (tile < 800) {
            DrawMaskedTile(actors2Tiles + (tile - 400) * 160, x, y);
        } else {
            DrawMaskedTile(actors3Tiles + (tile - 800) * 160, x, y);
        }
    }
    SDL_ONLY(else RecordHiddenSprite(tile, x, y);)
}

/* 0545D: DrawSprite, clipped to the 40x185 play area instead of IsOnScreen */
void DrawSpriteClipped(register int16 tile, register int16 x, int16 y)
{
    if (x >= 0 && x < 40 && y >= 0 && y < 185) {
        if (tile < 400) {
            DrawMaskedTile(introTiles + tile * 160, x, y);
        } else if (tile < 800) {
            DrawMaskedTile(actors2Tiles + (tile - 400) * 160, x, y);
        } else {
            DrawMaskedTile(actors3Tiles + (tile - 800) * 160, x, y);
        }
    }
}

/* 054FE: close a curtain around column g_0C1A (diagonal edge glyphs) */
void CloseCurtain(int16 planes, int16 unused)
{
    int16 top;
    register int16 y;
    register int16 x;

    top = playerY - 16;
    for (x = playerX - 2; x >= 1; x -= 2) {
        if (top > 0) DrawLargeGlyphColors(fontTiles + 3400, x, top, planes, 0xff);
        top -= 16;
        for (y = top; y > 0; y -= 16) {
            FillLargeCell(0xff, x, y, planes);
        }
    }

    top = playerY - 16;
    for (x = playerX + 3; x <= 33; x += 2) {
        if (top > 0) DrawLargeGlyphColors(fontTiles + 3432, x, top, planes, 0xff);
        top -= 16;
        for (y = top; y > 0; y -= 16) {
            FillLargeCell(0xff, x, y, planes);
        }
    }

    x = playerX;
    for (y = playerY - 16; y > 0; y -= 16) {
        FillLargeCell(0xff, x, y, planes);
        FillLargeCell(0xff, x + 1, y, planes);
    }
}

/* 05603: the opposite of CloseCurtain, clearing to 0 */
void OpenCurtain(int16 planes, int16 unused)
{
    int16 top;
    register int16 y;
    register int16 x;

    top = playerY - 16;
    for (x = playerX - 2; x >= 1; x -= 2) {
        if (top > 0) DrawLargeGlyphColors(fontTiles + 3464, x, top, planes, 0);
        top += 16;
        if (top < 0) top = 0;
        for (y = top; y < 176; y += 16) {
            FillLargeCell(0, x, y, planes);
        }
        top -= 32;
    }

    top = playerY - 16;
    for (x = playerX + 3; x <= 33; x += 2) {
        if (top > 0) DrawLargeGlyphColors(fontTiles + 3496, x, top, planes, 0);
        top += 16;
        if (top < 0) top = 0;
        for (y = top; y < 176; y += 16) {
            FillLargeCell(0, x, y, planes);
        }
        top -= 32;
    }

    x = playerX;
    for (y = playerY; y < 176; y += 16) {
        FillLargeCell(0, x, y, planes);
        FillLargeCell(0, x + 2, y, planes);
    }
}

/* 05724: fill the screen with one actor tile, 17 per row */
void FillScreenWithActorTile(int16 tile)
{
    register int16 pos = 640, col = 0;

    do {
        pos += 2;
        if (++col == 17) {
            pos += 606;
            col = 0;
        }
        DrawActorTile(tile, pos, 0);
    } while (pos < 7068);
}

/* 05756: same idea, intensity plane only, 14 per row */
void FillScreenWithActorTileIntensity(int16 tile)
{
    register int16 pos = 640, col = 0;

    do {
        pos += 2;
        if (++col == 14) {
            pos += 612;
            col = 0;
        }
        DrawMaskedTileIntensityOnly(introTiles + tile * 160, pos, 0);
    } while (pos < 6428);
}

/* 0579A: tile the play area with one actor tile */
void TilePlayAreaWithActorTile(int16 tile)
{
    register int16 x, y;

    y = x = 0;

    for (y = 0; y < 192; y += 16) {
        for (x = 1; x < 40; x += 2) {
            DrawActorTile(tile, x, y);
        }
    }
}

/* 057CC */
int16 IsOnScreen(int16 x, int16 y)
{
    return y >= 0 && y <= 176 && x >= 1 && x <= 33;
}

/* 057F1: any part of a w x h area on screen (checks the two corners only) */
int16 IsAreaOnScreen(register int16 x, register int16 y, byte w, byte h)
{
    return ((y >= 0 && y <= 176) || (y + h >= 0 && y + h <= 176)) &&
        ((x >= 1 && x <= 33) || (x + w >= 1 && x + w <= 33));
}

/* 05848 [sub_05848, medium]: is map row y the front layer's current scroll row
   (frontLayerRow)? x unused */
int16 IsFrontLayerRow(int16 x, int16 y)
{
    return (word)y == frontLayerRow;
}

/* 0585D [sub_0585d, medium]: is map row y the back layer's current scroll row
   (backLayerRow)? x unused */
int16 IsBackLayerRow(int16 x, int16 y)
{
    return y == backLayerRow;
}
