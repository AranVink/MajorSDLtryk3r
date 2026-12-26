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
ACTORS, PART 2

Enemy and turret behaviors.

Included by unit2.c (module 1D47); see there.
*/

/* 102FC [sub_102fc, high]: fire enemy bullets from (x, y) in directions start,
   start + step, ... below 16 */
void FireBulletFan(register int16 x, int16 y, int16 start, int16 step)
{
    register int16 dir;

    for (dir = start; dir < 16; dir += step) FireEnemyBullet(x, y, dir);
}

/* 10322 [sub_10322, medium]: w x h block of 8x8 tiles from fontBackground */
void DrawFontBackgroundBlock(int16 col, int16 row, int16 w, int16 h, int16 x, int16 y)
{
    int16 yy, off2;
    register int16 xx, off;

    off = 0;
    off2 = off;
    col *= 40;
    row *= 1600;
    outport(0x3ce, 5);
    for (yy = y; yy < h * 8 + y; yy += 8) {
        for (xx = x; xx < x + w; xx++) {
            DrawSpriteTile(fontBackground + col + row + off + off2, xx, yy);
            off += 40;
        }
        off2 += 1600;
        off = 0;
    }
}

/* 103B2 [sub_103b2, high]: draw a w x h block of sprite tiles (clipped) from
   tile base; same as DrawSpriteBlockClipped with other argument order */
void DrawSpriteBlockClipped2(int16 base, int16 w, int16 h, int16 x, int16 y)
{
    register int16 i, j;

    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            DrawSpriteClipped(base + i + j * 20, i * 2 + x, j * 16 + y);
        }
    }
}

/* 103F8 [sub_103f8, medium]: draw a w x h block of solid tiles from tile (sx,
   sy) of the tile sheet at 0x4B00 */
void DrawSolidTileBlock(int16 sx, int16 sy, int16 w, int16 h, int16 dx, int16 dy)
{
    register int16 i, j;

    outport(0x3ce, 0x105);
    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            DrawSolidTile((i + sx) * 32 + (j + sy) * 640 + 0x4b00, i * 2 + dx + j * 640 + dy * 320);
        }
    }
    outport(0x3ce, 5);
}

/* 10478 [sub_10478, medium]: like DrawSolidTileBlock but from page 0. "+
   0x4b00 - 0x4b00" is the only zero term found that TC keeps (as "add dx,0");
   +0, casts etc. fold away */
void DrawSolidTileBlock0(int16 sx, int16 sy, int16 w, int16 h, int16 dx, int16 dy)
{
    register int16 i, j;

    outport(0x3ce, 0x105);
    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            DrawSolidTile((i + sx) * 32 + (j + sy) * 640 + 0x4b00 - 0x4b00, i * 2 + dx + j * 640 + dy * 320);
        }
    }
    outport(0x3ce, 5);
}

/* 104F7 [sub_104f7, high]: 2x2 sprite block */
void DrawSprite2x2(register int16 tile, register int16 x, int16 y)
{
    DrawSprite(tile, x, y);
    DrawSprite(tile + 1, x + 2, y);
    DrawSprite(tile + 20, x, y + 16);
    DrawSprite(tile + 21, x + 2, y + 16);
}

/* 10557 [sub_10557, high]: draw a w x h block of sprite tiles from tile base
   (the sheet is 20 tiles wide) */
void DrawSpriteBlock(int16 base, int16 x, int16 y, int16 w, int16 h)
{
    register int16 i, j;

    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            DrawSprite(base + i + j * 20, i * 2 + x, j * 16 + y);
        }
    }
}

/* 1059D [sub_1059d, high]: as DrawSpriteBlock, clipped */
void DrawSpriteBlockClipped(int16 base, int16 x, int16 y, int16 w, int16 h)
{
    register int16 i, j;

    for (j = 0; j < h; j++) {
        for (i = 0; i < w; i++) {
            DrawSpriteClipped(base + i + j * 20, i * 2 + x, j * 16 + y);
        }
    }
}

/* 105E3 [sub_105e3, medium]: are both columns of a 2-wide actor at (x, y) on
   track (front layer)? */
int16 IsVerticalTrackAt(int16 x, int16 y)
{
    if ((trackAttrMask & GetFrontTileAttributes(x, y)) && (trackAttrMask & GetFrontTileAttributes(x + 2, y))) return 1;
    return 0;
}

/* 10620 [sub_10620, medium]: are both rows of a tall actor at (x, y) on track
   (front layer)? */
int16 IsHorizontalTrackAt(int16 x, int16 y)
{
    if ((trackAttrMask & GetFrontTileAttributes(x, y + 4)) && (trackAttrMask & GetFrontTileAttributes(x, y + 20))) return 1;
    return 0;
}

/* 10662 [sub_10662, medium]: tank at a track end: turn left or right if
   possible, else down or up */
void PickTankTurnSideways(register int16 i)
{
    if (IsHorizontalTrackAt(actorX[i] - 1, actorY[i] - 16)) {
        actorHeight[i] = 3;
    } else if (IsHorizontalTrackAt(actorX[i] + 4, actorY[i] - 16)) {
        actorHeight[i] = 4;
    } else if (IsVerticalTrackAt(actorX[i], actorY[i] + actorRate[i] + 16)) {
        actorHeight[i] = 2;
    } else {
        IsVerticalTrackAt(actorX[i], actorY[i] + -actorRate[i] - 16);
        actorHeight[i] = 1;
    }
}

/* 10717 [sub_10717, medium]: tank at a track end: turn up or down if possible,
   else right or left */
void PickTankTurnVertical(register int16 i)
{
    if (IsVerticalTrackAt(actorX[i], actorY[i] + -actorRate[i] - 16)) {
        actorHeight[i] = 1;
    } else if (IsVerticalTrackAt(actorX[i], actorY[i] + actorRate[i] + 16)) {
        actorHeight[i] = 2;
    } else if (IsHorizontalTrackAt(actorX[i] + 4, actorY[i] - 16)) {
        actorHeight[i] = 4;
    } else if (IsHorizontalTrackAt(actorX[i] - 1, actorY[i] - 16)) {
        actorHeight[i] = 3;
    } else {
        actorHeight[i] = 1;
    }
}

/* 107D2 [sub_107d2, medium]: small vehicle at a track end (front layer): turn
   right or left, else down or up */
void PickVehicleTurnSideways(register int16 i)
{
    if (IsFrontTrackTile(actorX[i] + 2, actorY[i] + frontScrollSpeed)) {
        actorHeight[i] = 4;
    } else if (IsFrontTrackTile(actorX[i] - 1, actorY[i] + frontScrollSpeed)) {
        actorHeight[i] = 3;
    } else if (IsFrontTrackTile(actorX[i], actorY[i] + frontScrollSpeed + actorRate[i] + 16)) {
        actorHeight[i] = 2;
    } else if (IsFrontTrackTile(actorX[i], actorY[i] + frontScrollSpeed - actorRate[i])) {
        actorHeight[i] = 1;
    }
}

/* 10893 [sub_10893, medium]: small vehicle at a track end (front layer): turn
   up or down, else right or left */
void PickVehicleTurnVertical(register int16 i)
{
    if (IsFrontTrackTile(actorX[i], actorY[i] - 8 - actorRate[i])) {
        actorHeight[i] = 1;
    } else if (IsFrontTrackTile(actorX[i], actorY[i] + actorRate[i] + 24)) {
        actorHeight[i] = 2;
    } else if (IsFrontTrackTile(actorX[i] + 2, actorY[i] + frontScrollSpeed)) {
        actorHeight[i] = 4;
    } else if (IsFrontTrackTile(actorX[i] - 1, actorY[i] + frontScrollSpeed)) {
        actorHeight[i] = 3;
    }
}

/* 1094F [sub_1094f, medium]: tank waiting off screen: scrolls with the front
   layer, then enters from the bottom as type 39 */
void UpdatePendingTank(register int16 i)
{
    actorY[i] += frontScrollSpeed;
    if (actorY[i] >= 170) {
        actorType[i] = 39;
        actorY[i] = 185;
    }
}

/* 1097F [sub_1097f, medium]: tank on a track: 2x2 body, a turret that turns to
   the player and fires; turret then body destroyed */
void UpdateTank(register int16 i)
{
    int16 hits;
    byte fire, drawMode, frame;
    register int16 dir;

    fire = 0;
    drawMode = 0;
    frame = 0;
    switch (actorWidth[i]) {
    case 1:
    case 2:
        fire = 2;
        drawMode = 2;
    }
    if (actorHeight[i] > 2) frame = drawPageNumber;
    DrawSprite2x2(actorTile[i] + frame * 2, actorX[i], actorY[i] - 16);
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        dir = DirectionToPlayer16(actorX[i] + 1, actorY[i] - 8);
        if (actorVariant[i] * 5 <= actorTimer[i] && !actorStep[i]) {
            if (fire == 1) FireEnemyBullet(actorX[i] + 1, actorY[i] - 8, dir);
            if (fire == 2) {
                StartSound(5);
                FireEnemyBullet(actorX[i] + 1, actorY[i] - 8, dir);
                FireEnemyBullet(actorX[i] + 2, actorY[i] - 8, dir);
            }
            actorTimer[i] = 0;
        }
        dir = dir / 2 + 1;
        if (actorDir[i] != dir) {
            if (actorDir[i] < 5) {
                if (actorDir[i] < dir && actorDir[i] + 4 > dir) actorDir[i]++;
                else actorDir[i]--;
            } else {
                if (actorDir[i] > dir && actorDir[i] - 4 < dir) actorDir[i]--;
                else actorDir[i]++;
            }
            if (actorDir[i] == 9) actorDir[i] = 1;
            if (actorDir[i] < 1) actorDir[i] = 8;
        }
        if (!actorStep[i]) {
            if (drawMode == 1)
                DrawSprite(actorTile2[i] + actorDir[i] - 1, actorX[i] + 1, actorY[i] - 8);
            if (drawMode == 2)
                DrawSprite(actorTile2[i] + actorDeathState[i] + frame * 20, actorX[i] + 1, actorY[i] - 8);
        }
        if ((hits = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 3, 32)) != 0) {
            actorHP[i] = actorHP[i] - hits;
            if (!actorStep[i] && actorHP[i] <= 2) {
                actorStep[i] = 1;
                actorHP[i] = 2;
                NewExplosion(actorX[i] + 1, actorY[i] - 8, 0x62);
                AddScore(actorScore[i]);
            } else if (actorHP[i] <= 0) {
                actorDeathState[i] = 1;
                actorClass[i] = 0;
                NewSceneryObject(actorX[i], actorY[i], 7, frontScrollSpeed, actorTile[i], actorTile[i]);
                NewExplosion(actorX[i] + 1, actorY[i] - 8, 0x63);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
        switch (actorHeight[i]) {
        case 1:
            if (IsVerticalTrackAt(actorX[i], actorY[i] - 16 - actorRate[i])) actorY[i] += 0 - actorRate[i];
            else PickTankTurnSideways(i);
            break;
        case 2:
            if (IsVerticalTrackAt(actorX[i], actorY[i] + actorRate[i] + 16)) actorY[i] += actorRate[i];
            else PickTankTurnSideways(i);
            break;
        case 3:
            if (IsHorizontalTrackAt(actorX[i] - 1, actorY[i] - 16)) {
                if (drawPageNumber == 0) actorX[i]--;
            } else {
                PickTankTurnVertical(i);
            }
            break;
        case 4:
            if (IsHorizontalTrackAt(actorX[i] + 4, actorY[i] - 16)) {
                if (drawPageNumber) actorX[i]++;
            } else {
                PickTankTurnVertical(i);
            }
            break;
        }
        actorY[i] += frontScrollSpeed;
        actorTimer[i]++;
        actorDeathState[i]++;
        if (actorDeathState[i] > 3) actorDeathState[i] = 0;
    } else {
        actorClass[i] = 0;
    }
}

/* 10E03 [sub_10e03, medium]: small vehicle waiting off screen: scrolls with
   the front layer, then becomes type 41 */
void UpdatePendingVehicle(register int16 i)
{
    actorY[i] += frontScrollSpeed;
    if (actorY[i] >= 170) actorType[i] = 41;
}

/* 10E29 [sub_10e29, medium]: small vehicle on a front-layer track; may fire at
   the player */
void UpdateTrackVehicle(register int16 i)
{
    int16 hits;
    register int16 dir;

    if (actorHeight[i] < 3) {
        DrawSprite(actorTile[i] + actorStep[i] + 1, actorX[i], actorY[i]);
    } else if (actorHeight[i] == 4) {
        dir = !actorStep[i];
        DrawSprite(actorTile[i] + dir, actorX[i], actorY[i]);
    } else {
        DrawSprite(actorTile[i] + actorStep[i], actorX[i], actorY[i]);
    }
    if (IsAreaOnScreen(actorX[i], actorY[i], 1, 16)) {
        dir = DirectionToPlayer(actorX[i], actorY[i]);
        if (actorVariant[i] * 5 <= actorTimer[i]) {
            if (actorWidth[i] == 1) FireEnemyBullet(actorX[i], actorY[i], (dir - 1) * 2);
            actorTimer[i] = 0;
        }
        if ((hits = CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16)) != 0) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0) {
                actorDeathState[i] = 1;
                actorClass[i] = 0;
                NewSceneryObject(actorX[i], actorY[i], 6, frontScrollSpeed, actorTile[i] + 1, actorTile[i] + 1);
                NewExplosion(actorX[i], actorY[i], 0x62);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
        actorY[i] += frontScrollSpeed;
        switch (actorHeight[i]) {
        case 1:
            if (IsFrontTrackTile(actorX[i], actorY[i] + -actorRate[i])) actorY[i] -= actorRate[i];
            else PickVehicleTurnSideways(i);
            break;
        case 2:
            if (IsFrontTrackTile(actorX[i], actorY[i] + actorRate[i] + 16)) actorY[i] += actorRate[i];
            else PickVehicleTurnSideways(i);
            break;
        case 3:
            if (actorStep[i]) {
                if (IsFrontTrackTile(actorX[i] - 1, actorY[i])) actorX[i]--;
                else PickVehicleTurnVertical(i);
            }
            break;
        case 4:
            if (actorStep[i]) {
                if (IsFrontTrackTile(actorX[i] + 2, actorY[i])) actorX[i]++;
                else PickVehicleTurnVertical(i);
            }
            break;
        }
        actorStep[i] = !actorStep[i];
        actorTimer[i]++;
    } else {
        actorClass[i] = 0;
    }
}

/* 11132 [sub_11132, medium]: back-layer vehicle at a track end: turn right or
   left, else down or up */
void PickBackVehicleTurnSideways(register int16 i)
{
    if (IsBackTrackTile(actorX[i] + 2, actorY[i] + backScrollSpeed)) {
        actorHeight[i] = 4;
    } else if (IsBackTrackTile(actorX[i] - 1, actorY[i] + backScrollSpeed)) {
        actorHeight[i] = 3;
    } else if (IsBackTrackTile(actorX[i], actorY[i] + backScrollSpeed + actorRate[i] + 16)) {
        actorHeight[i] = 2;
    } else if (IsBackTrackTile(actorX[i], actorY[i] + backScrollSpeed - actorRate[i])) {
        actorHeight[i] = 1;
    }
}

/* 111F3 [sub_111f3, medium]: back-layer vehicle at a track end: turn up or
   down, else right or left */
void PickBackVehicleTurnVertical(register int16 i)
{
    if (IsBackTrackTile(actorX[i], actorY[i] - 8 - actorRate[i])) {
        actorHeight[i] = 1;
    } else if (IsBackTrackTile(actorX[i], actorY[i] + actorRate[i] + 24)) {
        actorHeight[i] = 2;
    } else if (IsBackTrackTile(actorX[i] + 2, actorY[i] + backScrollSpeed)) {
        actorHeight[i] = 4;
    } else if (IsBackTrackTile(actorX[i] - 1, actorY[i] + backScrollSpeed)) {
        actorHeight[i] = 3;
    }
}

/* 112AF [sub_112af, medium]: back-layer vehicle waiting off screen: scrolls
   with the back layer, then becomes type 2 */
void UpdatePendingBackVehicle(register int16 i)
{
    actorY[i] += backScrollSpeed;
    if (actorY[i] >= 170) actorType[i] = 2;
}

/* 112D5 [sub_112d5, medium]: small vehicle on a back-layer track (cannot be
   shot) */
void UpdateBackTrackVehicle(register int16 i)
{
    register int16 t;

    if (actorHeight[i] < 3) {
        DrawSprite(actorTile[i] + actorStep[i] + 1, actorX[i], actorY[i]);
    } else if (actorHeight[i] == 4) {
        t = !actorStep[i];
        DrawSprite(actorTile[i] + t, actorX[i], actorY[i]);
    } else {
        DrawSprite(actorTile[i] + actorStep[i], actorX[i], actorY[i]);
    }
    if (IsAreaOnScreen(actorX[i], actorY[i], 1, 16)) {
        actorY[i] += backScrollSpeed;
        switch (actorHeight[i]) {
        case 1:
            if (IsBackTrackTile(actorX[i], actorY[i] - 1 - actorRate[i])) actorY[i] -= actorRate[i];
            else PickBackVehicleTurnSideways(i);
            break;
        case 2:
            if (IsBackTrackTile(actorX[i], actorY[i] + actorRate[i] + 14)) actorY[i] += actorRate[i];
            else PickBackVehicleTurnSideways(i);
            break;
        case 3:
            if (actorStep[i]) {
                if (IsBackTrackTile(actorX[i] - 1, actorY[i])) actorX[i]--;
                else PickBackVehicleTurnVertical(i);
            }
            break;
        case 4:
            if (actorStep[i]) {
                if (IsBackTrackTile(actorX[i] + 2, actorY[i])) actorX[i]++;
                else PickBackVehicleTurnVertical(i);
            }
            break;
        }
        actorStep[i] = !actorStep[i];
        actorTimer[i]++;
    } else {
        actorClass[i] = 0;
    }
}

/* 114C1 [sub_114c1, medium]: animated object (4 frames) drifting down actorRate
   pixels per frame; it cannot be destroyed, shots just explode on it. The
   original keeps i in DI and saves SI without using it: TC 2.0 gives the
   explicit register variables SI first, then puts a plain int param or local
   in DI, hence plain "int i" and an unused "register int". Same in
   UpdateOverlayObject, UpdateRocket, UpdateDriftingSprite,
   UpdateDriftingSprite2 and UpdateArmoredBlock; with n in SI in
   UpdateGunBattery, UpdateWallTurret, UpdateHomingDrone and
   UpdateDivingDrone. */
void UpdateInvulnerableObject(int16 i)
{
    register int16 unused;

    if (actorDeathState[i]) return;
    if (actorTimer[i] == 3) {
        actorTimer[i] = 0;
        actorAnimFrame[i]++;
        if (actorAnimFrame[i] >= 4) actorAnimFrame[i] = 0;
    }
    if (IsOnScreen(actorX[i], actorY[i])) {
        DrawSprite(actorTile[i] + actorAnimFrame[i], actorX[i], actorY[i]);
        if (CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16)) {
            NewExplosion(actorX[i], actorY[i], 7);
            StartSound(7);
        }
        if (IsTouchingPlayer(actorX[i], actorY[i], 1, 16)) LOAD_AX(isPlayerHit);  /* a bare load of isPlayerHit */
        actorY[i] += actorRate[i];
        actorTimer[i]++;
    } else {
        actorClass[i] = 0;
    }
}

/* 115C6 [sub_115c6, medium]: ground target moving up/down or across the screen
   (wrapping), leaving a wreck */
void UpdateMovingGroundTarget(int16 i)
{
    int16 hits, step;
    register int16 unused1, unused2;

    hits = 0;
    step = 0;
    if (actorDeathState[i] == 2) return;
    if (actorTimer[i] == actorVariant[i]) {
        actorTimer[i] = 0;
        actorDir[i] = !actorDir[i];
        step = actorDir[i] + 1;
    }
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorRate[i]) {
        case 1:
            actorY[i] += frontScrollSpeed - 1;
        case 2:
            if (actorRate[i] == 2) actorY[i] += frontScrollSpeed + 1;
            DrawSprite(actorTile[i], actorX[i], actorY[i]);
            if (actorHP[i] > 0) hits = CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16);
            break;
        case 3:
        case 4:
            if (actorRate[i] == 3) {
                if (step == 1) {
                    actorX[i]--;
                    if (actorX[i] < 1) actorX[i] = 33;
                }
            } else if (step == 1) {
                actorX[i]++;
                if (actorX[i] > 33) actorX[i] = 1;
            }
            if (actorHP[i] > 0) hits = CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16);
            DrawSprite(actorTile[i] + actorDir[i], actorX[i], actorY[i]);
            actorY[i] += frontScrollSpeed;
            break;
        case 5:
            actorY[i] += frontScrollSpeed - 1;
        case 6:
            if (actorRate[i] == 2) actorY[i] += frontScrollSpeed + 1;
            DrawSprite2(actorTile[i], actorX[i], actorY[i] - 16);
            DrawSprite2(actorTile[i] + 20, actorX[i], actorY[i]);
            if (actorHP[i] > 0) hits = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 1, 32);
            break;
        case 7:
        case 8:
            if (actorRate[i] == 3) {
                if (step == 1) {
                    actorX[i]--;
                    if (actorX[i] < 1) actorX[i] = 33;
                }
            } else if (step == 1) {
                actorX[i]++;
                if (actorX[i] > 33) actorX[i] = 1;
            }
            if (actorHP[i] > 0) hits = CountHitsByPlayerShots(actorX[i], actorY[i], 3, 16);
            DrawSprite2(actorTile[i] + actorDir[i] * 20, actorX[i], actorY[i]);
            DrawSprite2(actorTile[i] + actorDir[i] * 20 + 1, actorX[i] + 2, actorY[i]);
            actorY[i] += frontScrollSpeed;
            break;
        }
        if (hits) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0) {
                actorDeathState[i] = 0;
                actorClass[i] = 0;
                NewExplosion(actorX[i], actorY[i], 15);
                NewSceneryObject(actorX[i], actorY[i], 1, frontScrollSpeed, actorTile2[i], actorTile2[i] + 1);
                AddScore(actorScore[i]);
            }
        }
    } else {
        actorClass[i] = 0;
    }
    actorTimer[i]++;
}

/* 119F7 [sub_119f7, medium]: scenery drawn over the player (sprite blocks of
   several sizes), drifting down at its own speed. i in DI, SI unused (see
   UpdateInvulnerableObject). */
void UpdateOverlayObject(int16 i)
{
    register int16 unused;

    if (actorDeathState[i]) return;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, actorWidth[i], actorHeight[i])) {
        switch (actorRate[i]) {
        case 1:
            DrawSprite2(actorTile[i], actorX[i], actorY[i]);
            break;
        case 2:
            DrawSpriteBlock(actorTile[i], actorX[i], actorY[i] - 16, 2, 2);
            break;
        case 3:
            DrawSpriteBlock(actorTile[i], actorX[i], actorY[i] - 16, 4, 2);
            break;
        }
        actorY[i] += actorVariant[i] + frontScrollSpeed;
    } else {
        actorClass[i] = 0;
    }
}

/* 11AE5 [sub_11ae5, medium]: rocket waiting until the player is in line with
   it, then launched as type 37 */
void UpdateWaitingRocket(int16 i)
{
    int16 hits;
    register int16 unused1, unused2;

    hits = 0;
    if (actorDeathState[i] == 2) return;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorRate[i]) {
        case 1:
        case 2:
            DrawSprite(actorTile[i] + drawPageNumber, actorX[i], actorY[i] - 16);
            DrawSprite(actorTile[i] + drawPageNumber + 20, actorX[i], actorY[i]);
            hits = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 1, 30);
            if (IsTouchingPlayer(actorX[i], actorY[i] - 16, 1, 32)) LOAD_AX(isPlayerHit);
            if (((actorRate[i] == 1 && actorY[i] > playerY) || (actorRate[i] == 2 && actorY[i] < playerY)) &&
                actorX[i] >= playerX - 1 && actorX[i] < playerX + 3) {
                actorClass[i] = 0;
                actorStep[i] = 1;
            }
            break;
        case 3:
        case 4:
            DrawSprite(actorTile[i] + drawPageNumber * 20, actorX[i], actorY[i]);
            DrawSprite(actorTile[i] + drawPageNumber * 20 + 1, actorX[i] + 2, actorY[i]);
            hits = CountHitsByPlayerShots(actorX[i], actorY[i], 3, 16);
            if (IsTouchingPlayer(actorX[i], actorY[i], 3, 16)) LOAD_AX(isPlayerHit);
            if (((actorRate[i] == 3 && actorX[i] > playerX) || (actorRate[i] == 4 && actorX[i] < playerX)) &&
                actorY[i] > playerY - 8 && actorY[i] < playerY + 24) {
                actorClass[i] = 0;
                actorStep[i] = 1;
            }
            break;
        }
        if (actorStep[i] == 1) {
            switch (actorRate[i]) {
            case 1:
            case 2:
            case 3:
            case 4:
                NewActor(actorX[i] - 2, actorY[i], 0x25, 0, actorRate[i], 0, actorTile[i], actorTile2[i], 0, 7, 0, 1, 0, 0);
            }
        }
        actorY[i] += frontScrollSpeed;
    } else {
        actorClass[i] = 0;
    }
}

/* 11E04 [sub_11e04, medium]: indestructible rocket that starts moving after a
   delay. i in DI, SI unused (see UpdateInvulnerableObject). */
void UpdateRocket(int16 i)
{
    register int16 unused;
    byte w, h, dy;

    if (actorDeathState[i]) return;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorRate[i]) {
        case 1:
        case 2:
            DrawSprite(actorTile[i] + drawPageNumber, actorX[i], actorY[i] - 16);
            DrawSprite(actorTile[i] + drawPageNumber + 20, actorX[i], actorY[i]);
            w = 1;
            h = 32;
            dy = 16;
            break;
        case 3:
        case 4:
            DrawSprite(actorTile[i] + drawPageNumber * 20, actorX[i], actorY[i]);
            DrawSprite(actorTile[i] + drawPageNumber * 20 + 1, actorX[i] + 2, actorY[i]);
            w = 3;
            h = 16;
            dy = 0;
            break;
        }
        if (CountHitsByPlayerShots(actorX[i], actorY[i] - dy, w, h)) {
            NewExplosion(actorX[i], actorY[i], 7);
            StartSound(7);
        }
        if (IsTouchingPlayer(actorX[i], actorY[i] - dy, w, h)) LOAD_AX(isPlayerHit);
        if (actorVariant[i] * 8 <= actorTimer[i]) {
            if (!SB_IsVocPlaying()) StartSound(24);
            switch (actorRate[i]) {
            case 1:
                actorY[i] -= 6;
                break;
            case 2:
                actorY[i] += 4;
                break;
            case 3:
                actorX[i]--;
                break;
            case 4:
                actorX[i]++;
                break;
            }
        }
        actorY[i] += frontScrollSpeed;
        actorTimer[i]++;
    } else {
        actorClass[i] = 0;
    }
}

/* 12042 [sub_12042, medium]: falling mine: bursts into a bullet fan when shot
   or touched */
void UpdateBurstMine(register int16 i)
{
    int16 touch;
    register int16 hits;

    if (actorDeathState[i]) return;
    if (IsOnScreen(actorX[i], actorY[i])) {
        DrawSprite(actorTile[i] + drawPageNumber * 20, actorX[i], actorY[i]);
        hits = CountHitsByPlayerShots(actorX[i], actorY[i], 0, 16);
        touch = IsTouchingPlayer(actorX[i], actorY[i], 0, 16);
        if (hits || touch) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0 || touch) {
                actorDeathState[i] = 1;
                actorClass[i] = 0;
                NewExplosion(actorX[i] - 1, actorY[i], 0x62);
                if (actorRate[i] == 1) FireBulletFan(actorX[i], actorY[i], 1, 2);
                if (actorRate[i] == 2) FireBulletFan(actorX[i], actorY[i], 0, 2);
                if (actorRate[i] == 3) FireBulletFan(actorX[i], actorY[i], 0, 1);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
        if (actorVariant[i] * 2 >= actorTimer[i]) actorY[i] += 4;
        actorY[i] += frontScrollSpeed + 1;
        actorTimer[i]++;
    } else {
        actorClass[i] = 0;
    }
}

/* 12203 [sub_12203, medium]: beam between two posts (x = actorX, end =
   actorWidth) */
void UpdatePostBeam(int16 i)
{
    int16 hits1, hits2, touch;
    register int16 frame, x;

    DrawSprite(actorTile[i], actorX[i], actorY[i]);
    DrawSprite(actorTile[i] + 5, actorWidth[i], actorY[i]);
    if (IsOnScreen(actorX[i], actorY[i])) {
        if (!actorDeathState[i]) {
            frame = actorTimer[i];
            actorTimer[i]++;
            if (actorTimer[i] > 3) actorTimer[i] = 0;
            if (frame == 0 || frame == 2) StartSound(22);
            for (x = actorX[i] + 2; x < actorWidth[i] - 1; x += 2) {
                DrawSprite(actorTile2[i] + frame, x, actorY[i]);
                frame++;
                if (frame > 3) frame = 0;
            }
            if ((hits1 = CountHitsByPlayerShots(actorX[i] + 2, actorY[i], actorWidth[i] - actorX[i] - 3, 16)) != 0)
                StartSound(7);
            if ((hits1 = CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16)) != 0)
                actorRate[i] = actorRate[i] - hits1;
            if ((hits2 = CountHitsByPlayerShots(actorWidth[i], actorY[i], 1, 16)) != 0)
                actorHP[i] = actorHP[i] - hits2;
            touch = IsTouchingPlayer(actorX[i] + 2, actorY[i], actorWidth[i] - actorX[i] - 3, 16);
            if (hits1 || hits2) {
                if (actorRate[i] <= 0 || actorHP[i] <= 0) {
                    actorDeathState[i] = 1;
                    NewExplosion(actorX[i], actorY[i], 0x63);
                    NewExplosion(actorWidth[i], actorY[i], 0x63);
                    AddScore(actorScore[i]);
                } else {
                    StartSound(7);
                }
            }
        }
        if (actorDeathState[i] == 1) {
            DrawSprite2(400, actorX[i], actorY[i]);
            DrawSprite2(400, actorWidth[i], actorY[i]);
        }
        actorY[i] += frontScrollSpeed;
    } else {
        actorClass[i] = 0;
    }
}

/* 124CC [sub_124cc, low]: missile launched when the player crosses its path */
void UpdateAmbushMissile(int16 i)
{
    int16 hits, touch, wall;
    register int16 unused1, unused2;

    hits = 0;
    touch = 0;
    wall = 0;
    if (actorDeathState[i] == 2) return;
    if (actorTile2[i] == 1) actorStep[i] = 1;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorRate[i]) {
        case 1:
            DrawSprite(actorTile[i], actorX[i], actorY[i] - 16);
            DrawSprite(actorTile[i] + 20, actorX[i], actorY[i]);
            hits = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 0, 32);
            wall = IsMapBlockingShot(actorX[i], actorY[i] - 12);
            if (!actorStep[i] && actorY[i] > playerY && actorX[i] >= playerX && actorX[i] < playerX + 3) {
                actorStep[i] = 1;
                StartSound(6);
            }
            if (actorStep[i]) {
                actorTimer[i]++;
                DrawSprite(0x1c0, actorX[i], actorY[i] + 16);
            }
            break;
        case 2:
            DrawSprite(actorTile[i], actorX[i], actorY[i] - 16);
            DrawSprite(actorTile[i] + 20, actorX[i], actorY[i]);
            hits = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 0, 32);
            wall = IsMapBlockingShot(actorX[i], actorY[i] + 16);
            if (!actorStep[i] && actorY[i] < playerY && actorX[i] >= playerX && actorX[i] < playerX + 3) {
                actorStep[i] = 1;
                StartSound(6);
            }
            if (actorStep[i]) {
                actorTimer[i]++;
                DrawSprite(0x1c1, actorX[i], actorY[i] - 32);
            }
            break;
        case 3:
            DrawSprite(actorTile[i], actorX[i], actorY[i]);
            DrawSprite(actorTile[i] + 1, actorX[i] + 2, actorY[i]);
            hits = CountHitsByPlayerShots(actorX[i] + 1, actorY[i], 2, 8);
            wall = IsMapBlockingShot(actorX[i], actorY[i] + 2);
            if (!actorStep[i] && actorX[i] > playerX && actorY[i] > playerY - 4 && actorY[i] < playerY + 24) {
                actorStep[i] = 1;
                StartSound(6);
            }
            if (actorStep[i]) {
                actorTimer[i]++;
                DrawSprite(0x1d4, actorX[i] + 4, actorY[i]);
            }
            break;
        case 4:
            DrawSprite(actorTile[i], actorX[i], actorY[i]);
            DrawSprite(actorTile[i] + 1, actorX[i] + 2, actorY[i]);
            hits = CountHitsByPlayerShots(actorX[i], actorY[i], 2, 8);
            wall = IsMapBlockingShot(actorX[i] + 2, actorY[i] + 2);
            if (!actorStep[i] && actorX[i] < playerX && actorY[i] > playerY - 4 && actorY[i] < playerY + 24) {
                actorStep[i] = 1;
                StartSound(6);
            }
            if (actorStep[i]) {
                actorTimer[i]++;
                DrawSprite(0x1d5, actorX[i] - 2, actorY[i]);
            }
            break;
        }
        if (actorTimer[i] > 3) {
            switch (actorRate[i]) {
            case 1:
                touch = IsTouchingPlayer(actorX[i], actorY[i] - 12, 0, 28);
                actorY[i] -= 6;
                break;
            case 2:
                touch = IsTouchingPlayer(actorX[i], actorY[i] - 16, 0, 28);
                actorY[i] += 4;
                break;
            case 3:
                touch = IsTouchingPlayer(actorX[i] + 1, actorY[i], 2, 8);
                actorX[i]--;
                break;
            case 4:
                touch = IsTouchingPlayer(actorX[i], actorY[i], 2, 8);
                actorX[i]++;
                break;
            }
        }
        if (hits || touch || wall) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0 || touch || wall) {
                actorDeathState[i] = 1;
                actorClass[i] = 0;
                NewExplosion(actorX[i], actorY[i], 0x62);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
        actorY[i] += frontScrollSpeed;
    } else {
        actorClass[i] = 0;
    }
}

/* 12B3A [sub_12b3a, medium]: what a turret fires, by turretWeaponKind */
void FireTurretWeapon(register int16 i, int16 dir)
{
    switch (turretWeaponKind) {
    case 1:
        NewActor(actorX[i] - 1, actorY[i], 0xe, 1, 0, 0, 0x4c, 0, 0, 0, 0, 0xb, 0, 0);
        StartSound(20);
        break;
    case 2:
        NewActor(actorX[i] - 1, actorY[i], 0xe, 1, 0, 0, 0x9e, 0, 0, 0, 0, 0xb, 0, 0);
        StartSound(20);
        break;
    case 3:
        NewActor(actorX[i] - 2, actorY[i] + 8, 0xb, 1, 2, 2, 0x1bd, 1, 1, 9, 200, 0xb, 0, 0);
        NewActor(actorX[i] + 1, actorY[i] + 8, 0xb, 1, 2, 2, 0x1bd, 1, 1, 9, 200, 0xb, 0, 0);
        StartSound(6);
        break;
    case 4:
        NewActor(actorX[i] - 1, actorY[i] - 16, 6, 0, 2, 0, 0x9a, 0, 0xb, 7, 0, 0xb, 0, 0);
        break;
    case 5:
        NewActor(actorX[i] - 1, actorY[i], 0xc, 0x32, 2, 2, 0x213, 0, 0, 0, 500, 0xb, 0, 0);
        break;
    case 6:
        NewActor(actorX[i] - 1, actorY[i] + 8, 0x12, dir + 1, 1, 0, 0x32e, 0, 0, 0, 0, 0xb, 0, 0);
        break;
    case 7:
        FireEnemyBullet(actorX[i] + 1, actorY[i] - 8, dir);
        break;
    }
}

/* 12D6B [sub_12d6b, medium]: turret */
void UpdateTurret(int16 i)
{
    byte fire, touched;
    register int16 hits, dir;

    hits = 0;
    fire = 0;
    touched = 0;
    if (!actorStep[i]) actorStep[i] = 10;
    if (actorVariant[i] && actorVariant[i] * 7 <= actorStep[i]) {
        actorStep[i] = 1;
        fire = 1;
    }
    actorStep[i]++;
    if (actorDeathState[i]) return;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorWidth[i]) {
        case 1:
            DrawSprite(actorTile[i], actorX[i], actorY[i]);
            hits = IsTouchingPlayer(actorX[i], actorY[i], 1, 16);
            if (hits) {
                LOAD_AX(isPlayerHit);
                touched = 1;
            }
            hits += CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16);
            if (fire == 1) {
                dir = DirectionToPlayer16(actorX[i] + 1, actorY[i] - 8);
                FireTurretWeapon(i, dir);
            }
            break;
        case 2:
            DrawSpriteBlock(actorTile[i], actorX[i], actorY[i] - 16, 2, 2);
            hits = IsTouchingPlayer(actorX[i], actorY[i] - 16, 3, 32);
            if (hits) {
                LOAD_AX(isPlayerHit);
                touched = 1;
            }
            hits += CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 3, 32);
            if (fire == 1) {
                dir = DirectionToPlayer16(actorX[i] + 2, actorY[i] - 16);
                FireTurretWeapon(i, dir);
            }
            break;
        }
        if (hits || touched) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0) {
                actorDeathState[i] = 0;
                actorClass[i] = 0;
                if (actorWidth[i] == 1) NewExplosion(actorX[i], actorY[i], 0xb);
                if (actorWidth[i] == 2) NewExplosion(actorX[i], actorY[i], 0x11);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
        if (actorHeight[i] == 1) actorY[i] += actorRate[i] + frontScrollSpeed;
        else actorY[i] += frontScrollSpeed - actorRate[i];
    } else {
        actorClass[i] = 0;
    }
}

/* 13048 [sub_13048, low]: 2x2 craft drifting sideways that keeps launching
   type 18 projectiles at the player */
void UpdateLauncherShip(int16 i)
{
    byte unused, touched;
    register int16 hits, dir;

    hits = 0;
    unused = 0;
    touched = 0;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        DrawSprite2x2(actorTile[i] + drawPageNumber * 2, actorX[i], actorY[i] - 16);
        if (IsTouchingPlayer(actorX[i], actorY[i] - 16, 3, 32)) {
            LOAD_AX(isPlayerHit);
            touched = 1;
            hits++;
        }
        hits = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 3, 32);
        if (actorTimer[i] <= 1) {
            dir = DirectionToPlayer16(actorX[i] + 2, actorY[i] - 16);
            NewActor(actorX[i] - 1, actorY[i] - 8, 0x12, dir + 1, 1, 0, 0x32e, 0, 0, 0, 0, 2, 0, 0);
            actorTimer[i] = actorRate[i];
        } else {
            actorTimer[i]--;
        }
        if (hits || touched) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0) {
                actorDeathState[i] = 0;
                actorClass[i] = 0;
                NewExplosion(actorX[i], actorY[i], 0x11);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
        if (drawPageNumber) {
            if (actorVariant[i] == 1) actorX[i]--;
            else actorX[i]++;
        }
        actorY[i] += frontScrollSpeed;
    } else {
        actorClass[i] = 0;
    }
}

/* 1323C [sub_1323c, low]: animated sprite drifting sideways and down for
   actorTile3 cycles; no callers. i in DI, SI unused (see
   UpdateInvulnerableObject). */
void UpdateDriftingSprite(int16 i)
{
    register int16 unused;

    if (actorDeathState[i]) return;
    if (actorTimer[i] == actorRate[i]) {
        actorStep[i]++;
        actorTimer[i] = 0;
    }
    if (actorHP[i] == actorStep[i]) {
        actorTile3[i]--;
        if (actorTile3[i] == 0) actorClass[i] = 0;
        else actorStep[i] = 0;
    }
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorVariant[i]) {
        case 1:
            DrawSprite2(actorTile[i] + actorStep[i], actorX[i], actorY[i]);
            actorX[i] += actorWidth[i];
            break;
        case 2:
            DrawSprite2(actorTile[i], actorX[i], actorY[i]);
            if (actorStep[i] % 2) actorX[i] += actorWidth[i];
            break;
        }
        actorY[i] += actorHeight[i] + frontScrollSpeed;
        actorTimer[i]++;
    } else {
        actorClass[i] = 0;
    }
}

/* 13359 [sub_13359, low]: sprite drifting down (and sideways on every other
   frame); no callers. i in DI, SI unused (see UpdateInvulnerableObject). */
void UpdateDriftingSprite2(int16 i)
{
    byte w, h;
    register int16 unused;

    w = 0;
    h = 0;
    if (actorDeathState[i]) return;
    if (actorTimer[i] == actorRate[i]) {
        actorStep[i]++;
        actorTimer[i] = 0;
    }
    if (actorTile3[i] == actorStep[i]) actorStep[i] = 0;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorVariant[i]) {
        case 1:
            DrawSprite2(actorTile[i] + actorStep[i], actorX[i], actorY[i]);
            w = 1;
            h = 16;
            break;
        case 2:
            if (drawPageNumber) {
                DrawSprite2(actorTile[i], actorX[i], actorY[i]);
            } else {
                DrawSprite2(actorTile[i], actorX[i], actorY[i]);
                actorX[i] += actorWidth[i];
            }
            w = 1;
            h = 16;
            break;
        }
        actorY[i] += actorHeight[i] + frontScrollSpeed;
        actorTimer[i]++;
    } else {
        actorClass[i] = 0;
    }
}

/* 1348B [sub_1348b, low]: indestructible 2-tile object that flashes when hit.
   i in DI, SI unused (see UpdateInvulnerableObject). */
void UpdateArmoredBlock(int16 i)
{
    register int16 unused;

    if (actorDeathState[i]) return;
    if (IsOnScreen(actorX[i], actorY[i])) {
        if (CountHitsByPlayerShots(actorX[i], actorY[i], 3, 13)) {
            DrawSprite(actorTile[i] + 20, actorX[i], actorY[i]);
            DrawSprite(actorTile[i] + 21, actorX[i] + 2, actorY[i]);
            StartSound(7);
        } else {
            DrawSprite(actorTile[i], actorX[i], actorY[i]);
            DrawSprite(actorTile[i] + 1, actorX[i] + 2, actorY[i]);
        }
        actorY[i] += frontScrollSpeed;
    } else {
        actorClass[i] = 0;
    }
}

/* 13593 [sub_13593, medium]: 2x2 ground gun: aimed shots or a straight double
   shot; leaves a wreck */
void UpdateGunEmplacement(int16 i)
{
    register int16 frame, n;

    frame = 0;
    if (!actorDeathState[i]) {
        if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
            if (actorTimer[i] % actorRate[i] == 0) {
                switch (actorVariant[i]) {
                case 1:
                    frame = 0;
                case 2:
                    frame = 2;
                }
                n = DirectionToPlayer16(actorX[i] + 1, actorY[i] - 8);
                if (actorTile3[i] == 1) FireEnemyBullet(actorX[i] + 1, actorY[i] - 8, n);
                if (actorTile3[i] == 2) {
                    StartSound(5);
                    FireEnemyBullet(actorX[i] + 1, actorY[i] + 8, 8);
                    FireEnemyBullet(actorX[i] + 2, actorY[i] + 8, 8);
                }
            }
            if (actorDeathState[i] == 1 && actorTile3[i] == 2) frame = 0;
            DrawSprite(actorTile[i] + frame, actorX[i], actorY[i] - 16);
            DrawSprite(actorTile[i] + frame + 1, actorX[i] + 2, actorY[i] - 16);
            DrawSprite(actorTile[i] + frame + 20, actorX[i], actorY[i]);
            DrawSprite(actorTile[i] + frame + 21, actorX[i] + 2, actorY[i]);
            n = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, actorWidth[i], actorHeight[i]);
            if (n) {
                DrawSprite(0x39, actorX[i], actorY[i]);
                DrawSprite(0x3a, actorX[i] + 2, actorY[i]);
                actorHP[i] = actorHP[i] - n;
                if (actorHP[i] <= 0) {
                    actorDeathState[i] = 2;
                    actorClass[i] = 0;
                    NewExplosion(actorX[i] + 1, actorY[i] - 8, 0x63);
                    if (actorTile3[i] == 1) NewSceneryObject(actorX[i], actorY[i], 7, frontScrollSpeed, actorTile2[i], actorTile2[i]);
                    if (actorTile3[i] == 2) NewSceneryObject(actorX[i], actorY[i], 7, frontScrollSpeed, actorTile[i], actorTile[i]);
                    AddScore(actorScore[i]);
                } else {
                    StartSound(7);
                }
            }
        } else {
            actorClass[i] = 0;
        }
        actorTimer[i]++;
    }
    actorY[i] += frontScrollSpeed;
}

/* 138FA [sub_138fa, medium]: ground target 2-4 tiles wide firing 1-3 aimed
   bullets; leaves a wreck. i in DI, n in SI (see UpdateInvulnerableObject). */
void UpdateGunBattery(int16 i)
{
    register int16 n;

    switch (actorWidth[i]) {
    case 3:
        DrawSpriteBlock(actorTile[i], actorX[i], actorY[i] - 16, 2, 2);
        break;
    case 5:
        DrawSpriteBlock(actorTile[i], actorX[i], actorY[i] - 16, 3, 2);
        break;
    case 7:
        DrawSpriteBlock(actorTile[i], actorX[i], actorY[i] - 16, 4, 2);
        break;
    }
    if (actorDeathState[i]) return;
    if (IsOnScreen(actorX[i], actorY[i]) || IsOnScreen(actorX[i], actorY[i] - 16)) {
        if (actorTimer[i] == actorRate[i]) {
            actorTimer[i] = 0xff;
            n = DirectionToPlayer16(actorX[i] + 1, actorY[i] - 8);
            switch (actorTile3[i]) {
            case 1:
                FireEnemyBullet(actorX[i] + 1, actorY[i] - 8, n);
                break;
            case 2:
                FireEnemyBullet(actorX[i] + 1, actorY[i] - 8, n);
                FireEnemyBullet(actorX[i] + 4, actorY[i] - 8, n);
                break;
            case 3:
                FireEnemyBullet(actorX[i] + 1, actorY[i] - 8, n);
                FireEnemyBullet(actorX[i] + 3, actorY[i] - 8, n);
                FireEnemyBullet(actorX[i] + 5, actorY[i] - 8, n);
                break;
            }
        }
        n = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, actorWidth[i], actorHeight[i]);
        if (n) {
            DrawSprite(0x39, actorX[i], actorY[i]);
            DrawSprite(0x3a, actorX[i] + 2, actorY[i]);
            actorHP[i] = actorHP[i] - n;
            if (actorHP[i] <= 0) {
                actorDeathState[i] = 1;
                actorClass[i] = 0;
                NewExplosion(actorX[i] + 1, actorY[i] - 8, 9);
                NewSceneryObject(actorX[i], actorY[i] - 16, 2, frontScrollSpeed, actorTile2[i], 0);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
        actorY[i] += frontScrollSpeed;
    } else {
        actorClass[i] = 0;
    }
    actorTimer[i]++;
}

/* 13C12 [sub_13c12, medium]: wall turret, cols x rows of 16x16 tiles. i in DI,
   n in SI (see UpdateInvulnerableObject). */
void UpdateWallTurret(int16 i)
{
    byte unused, rows, cols, c, r;
    register int16 n;

    unused = 0;
    rows = actorHeight[i] / 16;
    cols = (actorWidth[i] + 1) / 2;
    r = 0;
    if (actorTile[i]) {
        if (actorTimer[i] != 16) {
            for (r = 0; r < rows; r++) {
                for (c = 0; c < cols; c++) {
                    DrawSprite2(actorTile[i] + c - r * 20, actorX[i] + c + c, actorY[i] - r * 16);
                }
            }
        }
        if (actorTimer[i] == 16) {
            for (r = 0; r < rows; r++) {
                for (c = 0; c < cols; c++) {
                    DrawSprite2(actorTile2[i] + c - r * 20, actorX[i] + c + c, actorY[i] - r * 16);
                }
            }
        }
    }
    if (!actorDeathState[i]) {
        if (IsOnScreen(actorX[i], actorY[i]) || IsOnScreen(actorX[i], actorY[i] - actorHeight[i] + 16)) {
            if (actorTimer[i] == 16) {
                n = DirectionToPlayer16(actorX[i] + cols, actorY[i] - 8);
                switch (actorVariant[i]) {
                case 1:
                    FireEnemyBullet(actorX[i] + cols, actorY[i] - actorHeight[i] / 2 + 8, n);
                    break;
                case 2:
                    StartSound(5);
                    FireEnemyBullet(actorX[i] + cols - 1, actorY[i] - actorHeight[i] / 2 + 8, n);
                    FireEnemyBullet(actorX[i] + cols + 1, actorY[i] - actorHeight[i] / 2 + 8, n);
                    break;
                case 3:
                    StartSound(5);
                    FireEnemyBullet(actorX[i] + cols - 2, actorY[i] - actorHeight[i] / 2 + 8, n);
                    FireEnemyBullet(actorX[i] + cols, actorY[i] - actorHeight[i] / 2 + 8, n);
                    FireEnemyBullet(actorX[i] + cols + 2, actorY[i] - actorHeight[i] / 2 + 8, n);
                    break;
                case 4:
                    NewActor(actorX[i], actorY[i], 4, 1, 4, 1, 0xc0, 0, 0xb, 7, 400, 2, 20, 0);
                    break;
                case 5:
                    StartSound(5);
                    FireEnemyBullet(actorX[i] + cols - 1, actorY[i] - actorHeight[i] / 2 + 16, 8);
                    FireEnemyBullet(actorX[i] + cols + 1, actorY[i] - actorHeight[i] / 2 + 16, 8);
                    break;
                }
            }
            n = CountHitsByPlayerShots(actorX[i], actorY[i] - actorHeight[i] + 16, actorWidth[i], actorHeight[i]);
            if (n) {
                actorHP[i] = actorHP[i] - n;
                if (actorHP[i] <= 0) {
                    actorDeathState[i] = 1;
                    AddScore(actorScore[i]);
                    switch (actorWidth[i]) {
                    case 1:
                        NewExplosion(actorX[i], actorY[i], 0x62);
                        break;
                    case 3:
                        if (actorHeight[i] == 16) NewExplosion(actorX[i] + 1, actorY[i], 0x63);
                        else NewExplosion(actorX[i] + 1, actorY[i] - 8, 0x63);
                        break;
                    case 5:
                        NewExplosion(actorX[i], actorY[i] - 8, 0x73);
                        NewExplosion(actorX[i] + 2, actorY[i] - 8, 0xf);
                        NewExplosion(actorX[i] + 4, actorY[i] - 8, 0x73);
                        break;
                    case 7:
                        NewExplosion(actorX[i], actorY[i] - 8, 0x73);
                        NewExplosion(actorX[i] + 2, actorY[i] - 8, 0xf);
                        NewExplosion(actorX[i] + 4, actorY[i] - 8, 0xf);
                        NewExplosion(actorX[i] + 6, actorY[i] - 8, 0x73);
                        break;
                    }
                } else {
                    StartSound(7);
                }
            }
        } else {
            actorClass[i] = 0;
        }
        actorTimer[i]++;
    }
    if (actorDeathState[i] == 1) {
        if (!IsOnScreen(actorX[i], actorY[i] + 16) && !IsOnScreen(actorX[i], actorY[i] - actorHeight[i] + 16))
            actorClass[i] = 0;
        switch (actorWidth[i]) {
        case 1:
            DrawSprite2(actorTile3[i], actorX[i], actorY[i]);
            if (actorHeight[i] == 32) DrawSprite2(actorTile3[i], actorX[i], actorY[i] - 16);
            break;
        case 3:
            if (actorHeight[i] == 16) {
                DrawSprite2(actorTile3[i], actorX[i], actorY[i]);
                DrawSprite2(actorTile3[i] + 1, actorX[i] + 2, actorY[i]);
            }
            if (actorHeight[i] == 32) {
                DrawSprite2(actorTile3[i], actorX[i], actorY[i] - 16);
                DrawSprite2(actorTile3[i] + 1, actorX[i] + 2, actorY[i] - 16);
                DrawSprite2(actorTile3[i] + 20, actorX[i], actorY[i]);
                DrawSprite2(actorTile3[i] + 21, actorX[i] + 2, actorY[i]);
            }
            break;
        case 5:
            DrawSprite2(actorTile3[i], actorX[i], actorY[i] - 16);
            DrawSprite2(actorTile3[i] + 1, actorX[i] + 2, actorY[i] - 16);
            DrawSprite2(actorTile3[i], actorX[i] + 4, actorY[i] - 16);
            DrawSprite2(actorTile3[i] + 20, actorX[i], actorY[i]);
            DrawSprite2(actorTile3[i] + 21, actorX[i] + 2, actorY[i]);
            DrawSprite2(actorTile3[i] + 20, actorX[i] + 4, actorY[i]);
            break;
        case 7:
            DrawSprite2(actorTile3[i], actorX[i], actorY[i] - 16);
            DrawSprite2(actorTile3[i] + 1, actorX[i] + 2, actorY[i] - 16);
            DrawSprite2(actorTile3[i] + 20, actorX[i], actorY[i]);
            DrawSprite2(actorTile3[i] + 21, actorX[i] + 2, actorY[i]);
            DrawSprite2(actorTile3[i], actorX[i] + 4, actorY[i] - 16);
            DrawSprite2(actorTile3[i] + 1, actorX[i] + 6, actorY[i] - 16);
            DrawSprite2(actorTile3[i] + 20, actorX[i] + 4, actorY[i]);
            DrawSprite2(actorTile3[i] + 21, actorX[i] + 6, actorY[i]);
            break;
        }
    }
    if (actorTimer[i] == actorRate[i]) actorTimer[i] = 0;
    actorY[i] += frontScrollSpeed;
}

/* 14639 [sub_14639, medium]: homing drone. i in DI, n in SI (see
   UpdateInvulnerableObject). */
int16 UpdateHomingDrone(int16 i)
{
    byte unused1, unused2;
    register int16 n;

    unused1 = 0;
    unused2 = 0;
    if (actorTimer[i] == actorRate[i] && actorStep[i] < actorWidth[i]) {
        if (actorWidth[i] > 1) actorStep[i]++;
        actorTimer[i] = 0;
        n = DirectionToPlayer(actorX[i], actorY[i]);
        if (actorDir[i] != n) {
            if (actorDir[i] < 5) {
                if (actorDir[i] < n && actorDir[i] + 4 > n) actorDir[i]++;
                else actorDir[i]--;
            } else {
                if (actorDir[i] > n && actorDir[i] - 4 < n) actorDir[i]--;
                else actorDir[i]++;
            }
            if (actorDir[i] == 9) actorDir[i] = 1;
            if (actorDir[i] == 0) actorDir[i] = 8;
        }
    }
    switch (actorDir[i]) {
    case 0:
        actorDir[i] = 5;
        actorY[i] += 4;
        break;
    case 2:
        actorX[i]++;
        actorY[i] -= 4;
        break;
    case 3:
        actorX[i]++;
        break;
    case 4:
        actorX[i]++;
        actorY[i] += 4;
        break;
    case 6:
        actorX[i]--;
    case 5:
        actorY[i] += 4;
        break;
    case 7:
        actorX[i]--;
        break;
    case 8:
        actorX[i]--;
    case 1:
        actorY[i] -= 4;
        break;
    }
    n = actorDir[i];
    n--;
    n <<= 1;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorVariant[i]) {
        case 1:
            DrawSprite(actorTile[i] + actorDir[i] - 1, actorX[i], actorY[i]);
            n = IsHitByPlayerShot(actorX[i], actorY[i], 1, 16);
            if (!n) {
                n = IsTouchingPlayer(actorX[i], actorY[i], 1, 16);
                if (n) actorHP[i] = 0;
            } else {
                DrawSprite(0x3b, actorX[i], actorY[i]);
            }
            break;
        case 2:
            DrawSprite2(actorTile[i] + n, actorX[i], actorY[i] - 16);
            DrawSprite2(actorTile[i] + n + 1, actorX[i] + 2, actorY[i] - 16);
            DrawSprite2(actorTile[i] + n + 20, actorX[i], actorY[i]);
            DrawSprite2(actorTile[i] + n + 21, actorX[i] + 2, actorY[i]);
            n = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 3, 32);
            if (!n) {
                n = IsTouchingPlayer(actorX[i], actorY[i] - 16, 3, 32);
                if (n) actorHP[i] = 0;
            } else {
                DrawSprite(0x39, actorX[i], actorY[i]);
                DrawSprite(0x3a, actorX[i] + 2, actorY[i]);
                StartSound(7);
            }
            break;
        }
    } else {
        n = 0;
        actorClass[i] = 0;
        return 0;
    }
    if (n) {
        actorHP[i] = actorHP[i] - n;
        if (actorHP[i] <= 0) {
            actorClass[i] = 0;
            AddScore(actorScore[i]);
            StartSound(3);
            NewExplosion(actorX[i], actorY[i], actorExplosion[i]);
        }
    }
    actorTimer[i]++;
}

/* 14A09 [sub_14a09, low]: drone that turns toward the player within directions
   4..6 (downwards). i in DI, n in SI (see UpdateInvulnerableObject). */
int16 UpdateDivingDrone(int16 i)
{
    byte unused1, h, dx, unused2;
    register int16 n;

    unused1 = 0;
    if (actorTimer[i] == actorRate[i]) {
        actorTimer[i] = 0;
        n = DirectionToPlayer(actorX[i], actorY[i]);
        if (actorDir[i] < n) actorDir[i]++;
        if (actorDir[i] > n) actorDir[i]--;
        if (actorDir[i] > 6) actorDir[i] = 6;
        if (actorDir[i] < 4) actorDir[i] = 4;
    }
    actorWidth[i] = !actorWidth[i];
    switch (actorDir[i]) {
    case 0:
        actorDir[i] = 5;
        actorY[i] += 4;
        break;
    case 2:
        actorX[i]++;
        actorY[i] -= 4;
        break;
    case 3:
        actorX[i]++;
        break;
    case 4:
        if (actorWidth[i]) actorX[i]++;
        actorY[i] += 4;
        break;
    case 6:
        if (actorWidth[i]) actorX[i]--;
    case 5:
        actorY[i] += 4;
        break;
    case 7:
        actorX[i]--;
        break;
    case 8:
        actorX[i]--;
    case 1:
        actorY[i] -= 4;
        break;
    }
    n = actorDir[i];
    n--;
    n <<= 1;
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorVariant[i]) {
        case 1:
            DrawSprite(actorTile[i] + actorDir[i] - 1, actorX[i], actorY[i]);
            n = IsHitByPlayerShot(actorX[i], actorY[i], 1, 16);
            if (!n) {
                n = IsTouchingPlayer(actorX[i], actorY[i], 1, 16);
                if (n) actorHP[i] = 0;
            } else {
                DrawSprite(0x3b, actorX[i], actorY[i]);
            }
            break;
        case 2:
            DrawSprite2(actorTile[i] + n, actorX[i], actorY[i] - 16);
            DrawSprite2(actorTile[i] + n + 1, actorX[i] + 2, actorY[i] - 16);
            DrawSprite2(actorTile[i] + n + 20, actorX[i], actorY[i]);
            DrawSprite2(actorTile[i] + n + 21, actorX[i] + 2, actorY[i]);
            n = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 3, 32);
            if (!n) {
                n = IsTouchingPlayer(actorX[i], actorY[i] - 16, 3, 32);
                if (n) actorHP[i] = 0;
            } else {
                DrawSprite(0x39, actorX[i], actorY[i]);
                DrawSprite(0x3a, actorX[i] + 2, actorY[i]);
                StartSound(7);
            }
            break;
        case 3:
            if (actorDir[i] == 5) {
                DrawSprite2(actorTile[i] + 1, actorX[i], actorY[i] - 16);
                DrawSprite2(actorTile[i] + 2, actorX[i] + 2, actorY[i] - 16);
                DrawSprite2(actorTile[i] + 21, actorX[i], actorY[i]);
                DrawSprite2(actorTile[i] + 22, actorX[i] + 2, actorY[i]);
                h = 3;
                dx = 0;
            } else {
                h = 1;
                dx = 1;
                if (actorDir[i] == 6) {
                    DrawSprite2(actorTile[i], actorX[i] + 1, actorY[i] - 16);
                    DrawSprite2(actorTile[i] + 20, actorX[i] + 1, actorY[i]);
                } else {
                    DrawSprite2(actorTile[i] + 3, actorX[i] + 1, actorY[i] - 16);
                    DrawSprite2(actorTile[i] + 23, actorX[i] + 1, actorY[i]);
                }
            }
            n = CountHitsByPlayerShots(actorX[i] + dx, actorY[i] - 16, h, 32);
            if (!n) {
                n = IsTouchingPlayer(actorX[i] + dx, actorY[i] - 16, h, 32);
                if (n) actorHP[i] = 0;
            } else {
                DrawSprite(0x39, actorX[i], actorY[i]);
                DrawSprite(0x3a, actorX[i] + 2, actorY[i]);
                StartSound(7);
            }
            break;
        }
    } else {
        n = 0;
        actorClass[i] = 0;
        return 0;
    }
    if (n) {
        actorHP[i] = actorHP[i] - n;
        if (actorHP[i] <= 0) {
            actorClass[i] = 0;
            AddScore(actorScore[i]);
            StartSound(3);
            NewExplosion(actorX[i], actorY[i], actorExplosion[i]);
        }
    }
    actorTimer[i]++;
}

/* 14F7B [sub_14f7b, low]: turret that fires once per cycle */
void UpdateCyclingTurret(int16 i)
{
    int16 hits, off;
    register int16 f, t;

    hits = 0;
    off = 0;
    if (actorDeathState[i] == 0) {
        if (IsOnScreen(actorX[i], actorY[i])) {
            t = actorTile3[i];
            if (actorVariant[i] * 3 + t * 7 <= actorTimer[i]) actorTimer[i] = 0;
            if (t * 7 > actorTimer[i]) {
                f = actorTimer[i];
                if (f < t) {
                    off = 0;
                } else if (t * 2 > f) {
                    off = 1;
                } else if (t * 3 > f) {
                    off = 2;
                    hits = CountHitsByPlayerShots(actorX[i], actorY[i], actorWidth[i], actorHeight[i]);
                } else if (t * 4 > f) {
                    off = 3;
                    if (t * 4 - 1 == f) {
                        f = DirectionToPlayer16(actorX[i], actorY[i]);
                        FireEnemyBullet(actorX[i], actorY[i], f);
                    }
                    hits = CountHitsByPlayerShots(actorX[i], actorY[i], actorWidth[i], actorHeight[i]);
                } else if (t * 5 > f) {
                    off = 2;
                    hits = CountHitsByPlayerShots(actorX[i], actorY[i], actorWidth[i], actorHeight[i]);
                } else if (t * 6 > f) {
                    off = 1;
                } else if (t * 7 > f) {
                    off = 0;
                }
            }
            DrawSprite2(actorTile[i] + off, actorX[i], actorY[i]);
            if (hits) {
                actorHP[i] = actorHP[i] - hits;
                if (actorHP[i] <= 0) {
                    actorDeathState[i] = 1;
                    NewExplosion(actorX[i], actorY[i], 15);
                    AddScore(actorScore[i]);
                } else {
                    StartSound(7);
                }
            }
        } else {
            actorClass[i] = 0;
        }
        actorTimer[i]++;
    }
    if (actorDeathState[i] == 1) {
        if (IsOnScreen(actorX[i], actorY[i])) {
            DrawSprite2(actorTile2[i], actorX[i], actorY[i]);
            DrawSprite2(0x190, actorX[i], actorY[i]);
        } else {
            actorClass[i] = 0;
        }
    }
    actorY[i] += frontScrollSpeed;
}

/* 151F5 [sub_151f5, low]: gun moving along the ground (with exhaust flames)
   firing at the player */
void UpdateHoverGun(int16 i)
{
    int16 hits, dir, tog;
    register int16 unused1, unused2;

    hits = 0;
    dir = 0;
    tog = 0;
    if (actorDeathState[i] == 2) return;
    if (actorTimer[i] == actorRate[i]) {
        actorTimer[i] = 0;
        dir = DirectionToPlayer16(actorX[i], actorY[i]);
    }
    if (actorStep[i] == actorVariant[i]) {
        actorStep[i] = 0;
        actorDir[i] = !actorDir[i];
        tog = actorDir[i] + 1;
    }
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorTile3[i]) {
        case 1:
            if (actorDeathState[i] == 0) {
                actorY[i] += frontScrollSpeed;
                if (actorY[i] < 0xaa) break;
                actorDeathState[i] = 1;
            }
        case 2:
            hits = CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16);
            DrawSprite2(actorTile[i], actorX[i], actorY[i]);
            if (dir) FireEnemyBullet(actorX[i], actorY[i], dir);
            if (actorTile3[i] == 1) {
                DrawSprite2(actorTile2[i], actorX[i], actorY[i] + 16);
                actorY[i] += frontScrollSpeed - 4;
            } else {
                DrawSprite2(actorTile2[i], actorX[i], actorY[i] - 16);
                actorY[i] += actorVariant[i] + frontScrollSpeed;
            }
            break;
        case 3:
        case 4:
            if (actorTile3[i] == 3) {
                if (tog == 1) actorX[i]--;
                DrawSprite2(actorTile2[i] + actorDir[i], actorX[i] + 2 - actorDir[i], actorY[i]);
            } else {
                if (tog == 1) actorX[i]++;
                DrawSprite2(actorTile2[i] + actorDir[i], actorX[i] + actorDir[i] - 2, actorY[i]);
            }
            hits = CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16);
            DrawSprite2(actorTile[i] + actorDir[i], actorX[i], actorY[i]);
            if (dir) FireEnemyBullet(actorX[i], actorY[i], dir);
            actorY[i] += frontScrollSpeed;
            break;
        }
        if (hits) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0) {
                actorDeathState[i] = 2;
                actorClass[i] = 0;
                NewExplosion(actorX[i], actorY[i], 15);
                NewSceneryObject(actorX[i], actorY[i], 3, frontScrollSpeed, actorTile[i], 0);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
    } else {
        actorClass[i] = 0;
    }
    actorTimer[i]++;
    actorStep[i]++;
}

/* 155B1 [sub_155b1, low]: three-tile version of UpdateHoverGun */
void UpdateWideHoverGun(int16 i)
{
    int16 hits, dir, tog, flag;
    register int16 n, unused;

    n = 0;
    hits = 0;
    dir = 0;
    tog = 0;
    flag = 0;
    if (actorDeathState[i] != 0) return;
    if (actorTile3[i] == 1 && actorTimer[i] >= actorRate[i] - 10) {
        n = 20;
        flag = 1;
    }
    if (actorTimer[i] == actorRate[i]) {
        actorTimer[i] = 0;
        dir = DirectionToPlayer16(actorX[i], actorY[i]);
    }
    if (actorStep[i] == actorVariant[i]) {
        actorStep[i] = 0;
        actorDir[i] = !actorDir[i];
        tog = actorDir[i] + 1;
    }
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 5, 32)) {
        switch (actorTile3[i]) {
        case 3:
        case 4:
            flag = 1;
        case 1:
        case 2:
            if (actorTile3[i] == 3 || actorTile3[i] == 1) {
                if (tog == 1) actorX[i]--;
                DrawSprite2(actorTile2[i] + actorDir[i], actorX[i] + 6 - actorDir[i], actorY[i]);
            } else {
                if (tog == 1) actorX[i]++;
                DrawSprite2(actorTile2[i] + actorDir[i], actorX[i] + actorDir[i] - 2, actorY[i]);
            }
            if (flag) hits = CountHitsByPlayerShots(actorX[i], actorY[i], 5, 16);
            DrawSprite2(actorTile[i] + actorDir[i] * 3 + n, actorX[i], actorY[i]);
            DrawSprite2(actorTile[i] + actorDir[i] * 3 + n + 1, actorX[i] + 2, actorY[i]);
            DrawSprite2(actorTile[i] + actorDir[i] * 3 + n + 2, actorX[i] + 4, actorY[i]);
            if (dir) FireEnemyBullet(actorX[i] + drawPageNumber * 4, actorY[i], dir);
            actorY[i] += frontScrollSpeed;
            break;
        }
        if (hits) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0) {
                actorDeathState[i] = 0;
                actorClass[i] = 0;
                NewExplosion(actorX[i], actorY[i], 15);
                NewExplosion(actorX[i] + 2, actorY[i], 15);
                NewExplosion(actorX[i] + 4, actorY[i], 15);
                if (actorTile3[i] == 1)
                    NewSceneryObject(actorX[i], actorY[i], 9, frontScrollSpeed, actorTile[i], 0);
                else
                    NewSceneryObject(actorX[i], actorY[i], 8, frontScrollSpeed, actorTile[i], 0);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
    } else {
        actorClass[i] = 0;
    }
    actorTimer[i]++;
    actorStep[i]++;
}

/* 159AC [sub_159ac, medium]: carrier that opens and releases an actor */
void UpdateCarrier(int16 i)
{
    register int16 unused1, unused2;

    if (actorDeathState[i] == 2) return;
    if (actorVariant[i] * 10 <= actorTimer[i]) actorStep[i]++;
    if (actorStep[i] == 1) actorWidth[i] = 2;
    if (actorStep[i] == 3) actorWidth[i] = 3;
    if (actorStep[i] >= 5) {
        actorClass[i] = 0;
        switch (actorRate[i]) {
        case 1:
            NewActor(actorX[i] - 2, actorY[i], 5, 3, 4, actorHP[i], actorTile2[i], 0, 0xb, 7, 0x190, 2, 0, 0);
            break;
        case 2:
            NewActor(actorX[i] - 2, actorY[i], 10, 4, 1, actorHP[i], actorTile2[i], 0, 0xb, 7, 0x190, 2, 2, 1);
            break;
        case 3:
            NewActor(actorX[i] - 2, actorY[i], 10, 4, 4, actorHP[i], actorTile2[i], 0, 0xb, 7, 0x190, 2, 2, 0);
            break;
        }
        return;
    }
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorWidth[i]) {
        case 1:
            DrawSprite2(actorTile[i], actorX[i] + 1, actorY[i]);
            break;
        case 2:
            DrawSprite2x2(actorTile3[i], actorX[i], actorY[i] - 16);
            break;
        case 3:
            DrawSprite2x2(actorTile3[i] + 2, actorX[i], actorY[i] - 16);
            break;
        }
        if (actorHeight[i] == 1) actorY[i] -= 2;
        if (actorHeight[i] == 2) actorY[i] += 3;
    } else {
        actorClass[i] = 0;
    }
    actorTimer[i]++;
}

/* 15C18 [sub_15c18, medium]: tall turret (3x3 tiles) that opens and launches
   an actor */
void UpdateLauncherTurret(int16 i)
{
    int16 hits, dir, off;
    register int16 unused1, unused2;

    hits = 0;
    dir = 0;
    off = 0;
    if (actorDeathState[i] != 0) return;
    if (actorVariant[i] * 4 == actorTimer[i]) {
        actorTimer[i]++;
        actorStep[i] = 2;
        actorDir[i] = 0;
    } else {
        actorTimer[i]++;
    }
    if (actorStep[i]) {
        off = 2;
        actorStep[i]++;
        if (actorStep[i] < 10) {
            if (actorStep[i] % 2) actorDir[i]++;
        } else if (actorDir[i] != 1) {
            if (actorStep[i] % 2) actorDir[i]--;
        } else {
            actorStep[i] = 0;
            actorTimer[i] = 0;
        }
        if (actorStep[i] == 10) dir = DirectionToPlayer16(actorX[i], actorY[i]);
    }
    if (IsAreaOnScreen(actorX[i], actorY[i] - 32, 3, 48)) {
        switch (actorTile3[i]) {
        case 1:
        case 2:
            if (off == 2) hits = CountHitsByPlayerShots(actorX[i], actorY[i] - 32, 3, 48);
            DrawSprite2(actorTile[i] + off, actorX[i], actorY[i] - 32);
            DrawSprite2(actorTile[i] + off + 1, actorX[i] + 2, actorY[i] - 32);
            DrawSprite2(actorTile[i] + off + 20, actorX[i], actorY[i] - 16);
            DrawSprite2(actorTile[i] + off + 21, actorX[i] + 2, actorY[i] - 16);
            DrawSprite2(actorTile[i] + off + 40, actorX[i], actorY[i]);
            DrawSprite2(actorTile[i] + off + 41, actorX[i] + 2, actorY[i]);
            if (off == 2) DrawSprite2(actorDir[i] + 0x1df, actorX[i] + 1, actorY[i] - 10);
            if (dir) NewActor(actorX[i] - 1, actorY[i] - 6, 4, 1, 4, 1, 0xc0, 0, 0xb, 7, 0x190, 2, 0x14, 0);
            if (actorTile3[i] == 1) {
                DrawSprite2(actorTile2[i], actorX[i], actorY[i] + 16);
                DrawSprite2(actorTile2[i], actorX[i] + 2, actorY[i] + 16);
                actorY[i] += frontScrollSpeed;
            } else {
                DrawSprite2(actorTile2[i], actorX[i], actorY[i] - 48);
                DrawSprite2(actorTile2[i], actorX[i] + 2, actorY[i] - 48);
                actorY[i] += frontScrollSpeed + 1;
            }
            break;
        }
        if (hits) {
            actorHP[i] = actorHP[i] - hits;
            if (actorHP[i] <= 0) {
                actorDeathState[i] = 0;
                actorClass[i] = 0;
                NewExplosion(actorX[i] + 1, actorY[i] - 32, 15);
                NewExplosion(actorX[i] + 1, actorY[i] - 16, 15);
                NewExplosion(actorX[i] + 1, actorY[i], 15);
                NewSceneryObject(actorX[i], actorY[i], 10, frontScrollSpeed, actorTile[i], 0);
                AddScore(actorScore[i]);
            } else {
                StartSound(7);
            }
        }
    } else {
        actorClass[i] = 0;
    }
}
