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
MAP

Drawing the scrolling map, map attribute tests, and the playfield border.

Included by unit1.c (module 1135); see there.
*/

/* 09D90 [sub_09d90, low]: draw backdrop tiles (0x2300 + backdropTileOffset) where both map
   layers are transparent; no callers */
void DrawBackdropBehindMap(void)
{
    register int16 dst = backdropFineScroll + 2;
    register int16 col = 0;
    word far *a = (word far *)mapData + (backLayerColumn >> 1) + backLayerRow;
    word far *b = (word far *)mapData + (frontLayerColumn >> 1) + frontLayerRow;
    word src = 0x2300;

    outport(0x3ce, 0x105);
    do {
        if ((*b < 0xef || *(b - mapWidth) < 0xef || *(b + mapWidth) < 0xef) &&
            (*a < 0xf0 || *(a - mapWidth) < 0xf0 || *(a + mapWidth) < 0xf0)) {
            DrawSolidTile(src + backdropTileOffset, dst);
        }
        a++;
        b++;
        dst += 2;
        src += 0x20;
        if (++col == 16) {
            dst += 0x260;
            a += 16;
            b += 16;
            col = 0;
        }
    } while (dst < 0x1ba2);
    outport(0x3ce, 5);
}

/* 09E8F [sub_09e8f, low]: same for the partial top row, drawing only the
   visible tile rows */
void DrawBackdropTopRow(void)
{
    register int16 dst = 0x282;
    register int16 col = 0;
    word far *a = (word far *)mapData + (backLayerColumn >> 1) + backLayerRow + mapWidth;
    word far *b = (word far *)mapData + (frontLayerColumn >> 1) + frontLayerRow + mapWidth;
    word src = 0x2300;
    int16 flags = col;
    int16 rows = frontFineScroll / 40;

    outport(0x3ce, 0x105);
    do {
        flags = 0;
        if (*b < 0xef) flags++;
        if (*(b - mapWidth) < 0xef) flags += 2;
        if (*b < 0xef || *(b - mapWidth) < 0xef) {
            if (*a > 0xef && *(a - mapWidth) > 0xef) flags = 0;
            if (flags == 2) DrawSolidTileRows(src, dst, 0, rows);
            if (flags == 1) DrawSolidTileRows(src, dst, rows, 15);
            if (flags == 3) DrawSolidTileRows(src, dst, 0, 15);
        }
        a++;
        b++;
        dst += 2;
        src += 0x20;
        if (++col == 16) {
            dst += 0x260;
            a += 16;
            b += 16;
            col = 0;
        }
    } while (dst < 0x1922);
    outport(0x3ce, 5);
}

/* 09FEB: draw the map cells that the scroll left uncovered */
void DrawMapRegion(void)
{
    register int16 dst = 2 - (backLayerColumn & 1) + backFineScroll;
    register int16 col = 0;
    word far *a = (word far *)mapData + (backLayerColumn >> 1) + backLayerRow;
    word far *b = (word far *)mapData + (frontLayerColumn >> 1) + frontLayerRow;
    int16 x = 2;
    int16 y = col;

    outport(0x3ce, 0x105);
    do {
        if (*b < 0xf0 || *(b - mapWidth) < 0xf0 || *(b + mapWidth) < 0xf0) {
            if (*a > 0xef) {
                if (animTileAttrMask & tileAttributes[(*a - 0xf0) / 32 + 0xf0]) {
                    DrawSolidTile(*a + animTileOffset - 0xf0, dst);
                } else {
                    DrawSolidTile(*a - 0xf0, dst);
                }
            } else if (*a > 0) {
                outport(0x3ce, 5);
                DrawMaskedTile(maskedTiles + *a * 160, dst, 0);
                outport(0x3ce, 0x105);
            }
        }
        a++;
        b++;
        dst += 2;
        x += 2;
        if (++col == 16) {
            dst += 0x260;
            x = 2;
            y += 16;
            a += 16;
            b += 16;
            col = 0;
        }
    } while (dst < 0x1b9c);
    outport(0x3ce, 5);
}

/* 0A168 [sub_0a168, medium]: draw the front layer over the playfield; advances
   the animated tiles (animTileOffset) */
void DrawFrontLayer(void)
{
    register int16 dst = 2 - (frontLayerColumn & 1) + frontFineScroll;
    register int16 col = 0;
    word far *a = (word far *)mapData + (frontLayerColumn >> 1) + frontLayerRow;

    outport(0x3ce, 0x105);
    if (drawPageNumber != 0) {
        animTileOffset += 0x20;
        if (animTileOffset > 0x60) animTileOffset = 0;
    }
    do {
        if (*a > 0) {
            if (*a > 0xef) {
                if (animTileAttrMask & tileAttributes[(*a - 0xf0) / 32 + 0xf0]) {
                    DrawSolidTile(*a + animTileOffset - 0xf0, dst);
                } else {
                    DrawSolidTile(*a - 0xf0, dst);
                }
            } else {
                outport(0x3ce, 5);
                DrawMaskedTile(maskedTiles + *a * 160, dst, 0);
                outport(0x3ce, 0x105);
            }
        }
        a++;
        dst += 2;
        if (++col == 16) {
            dst += 0x260;
            a += 16;
            col = 0;
        }
    } while (dst < 0x1b9c);
    outport(0x3ce, 5);
}

/* 0A29B [sub_0a29b, medium]: tile attribute byte of the front-layer map cell
   under pixel (x, y) */
byte GetFrontTileAttributes(int16 x, int16 y)
{
    word far *cell = (word far *)mapData + (frontLayerColumn >> 1) + (frontLayerRow - mapWidth);
    byte attr;

    y += 16;
    x = x / 2 - 1;
    y = (y - frontFineScroll / 40) / 16;
    cell += y * mapWidth + x;
    if (*cell < 0xf0) {
        attr = tileAttributes[*cell];
    } else {
        attr = tileAttributes[(*cell - 0xf0) / 32 + 0xf0];
    }
    return attr;
}

/* 0A334 [sub_0a334, medium]: same, back layer */
byte GetBackTileAttributes(int16 x, int16 y)
{
    word far *cell = (word far *)mapData + (backLayerColumn >> 1) + (backLayerRow - mapWidth);
    byte attr;

    y += 16;
    x = x / 2 - 1;
    y = (y - backFineScroll / 40) / 16;
    cell += y * mapWidth + x;
    if (*cell < 0xf0) {
        attr = tileAttributes[*cell];
    } else {
        attr = tileAttributes[(*cell - 0xf0) / 32 + 0xf0];
    }
    return attr;
}

/* 0A3CD [sub_0a3cd, medium]: does a player shot at (x, y) hit the map? may
   change the cell */
int16 IsMapHitByPlayerShot(int16 x, int16 y)
{
    word far *cell = (word far *)mapData + (frontLayerColumn >> 1) + frontLayerRow;
    byte attr;
    int16 sx = x;
    int16 sy = y;
    register int16 hit = 0;

    if (bossLevelState) return 0;
    x = x / 2 - 1;
    y = (y - frontFineScroll / 40) / 16;
    cell += y * mapWidth + x;
    if (*cell < 0xf0) {
        attr = tileAttributes[*cell];
    } else {
        attr = tileAttributes[(*cell - 0xf0) / 32 + 0xf0];
    }
    if (shotHitAttrMask & attr) {
        hit = 1;
        StartSound(7);
    }
    if (hit == 1 && (shotChangeAttrMask & attr)) {
        *cell += 0x20;
        StartSound(8);
    }
    if (hit) DrawSprite(59, sx, sy - 4);
    return hit;
}

/* 0A4C5 [sub_0a4c5, medium]: does the front layer at (x, y) block shots? */
int16 IsMapBlockingShot(int16 x, int16 y)
{
    if (!bossLevelState && (shotHitAttrMask & GetFrontTileAttributes(x, y))) return 1;
    return 0;
}

/* 0A4F0 [sub_0a4f0, medium]: is the front-layer cell at (x, y) part of a
   vehicle track (attribute bits trackAttrMask)? */
int16 IsFrontTrackTile(int16 x, int16 y)
{
    if (trackAttrMask & GetFrontTileAttributes(x, y)) return 1;
    return 0;
}

/* 0A514 [sub_0a514, medium]: is the back-layer cell at (x, y) part of a
   vehicle track (attribute bits trackAttrMask)? */
int16 IsBackTrackTile(int16 x, int16 y)
{
    if (trackAttrMask & GetBackTileAttributes(x, y)) return 1;
    return 0;
}

/* 0A538 [sub_0a538, medium]: does the player at (x, y) hit the map? */
int16 IsPlayerHittingMap(int16 x, int16 y)
{
    if ((isInvincible == 0 && isMapCollisionOff == 0) || bossLevelState) {
        if (shotHitAttrMask & GetFrontTileAttributes(x, y)) {
            if (deathState == 0) StartSound(18);
            return 1;
        }
    }
    return 0;
}

/* 0A583 [sub_0a583, medium]: clear the back layer's playfield area to solid
   tile 0; no callers */
void ClearBackLayer(void)
{
    register int16 dst = 2 - (backLayerColumn & 1) + backFineScroll;
    register int16 col = 0;

    outport(0x3ce, 0x105);
    do {
        DrawSolidTile(0, dst);
        dst += 2;
        if (++col == 16) {
            dst += 0x260;
            col = 0;
        }
    } while (dst < 0x1b9c);
    outport(0x3ce, 5);
}

/* 0A5DB [sub_0a5db, high]: draw the playfield border; animates the side
   tiles */
void DrawPlayfieldBorder(void)
{
    register int16 i = 0;

    outport(0x3ce, 0x105);
    do {
        DrawSolidTileLeftHalf(i + 0x4b01, i + 1);
        DrawSolidTileLeftHalf(i + 0x4d20, i + 0x22);
        i += 0x280;
    } while (i < 0x1e00);
    i = 2;
    do {
        DrawSolidTile((i << 4) + 0x4b00, i);
        DrawSolidTile((i << 4) + 0x6680, i + 0x1b80);
        i += 2;
    } while (i < 0x22);
    DrawSolidTile(borderAnimOffset + 0x4da0, 0xdc0);
    DrawSolidTile(borderAnimOffset + 0x5020, 0xde2);
    borderAnimOffset += 0x20;
    if (borderAnimOffset == 0x100) borderAnimOffset = 0;
}
