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
ENEMY WAVES

Generators, formation flying and group bonuses.

Included by unit2.c (module 1D47); see there.
*/

/* 18728 [sub_18728, high]: generator actor: every actorRate frames it spawns
   actorHP actors in one of 38 formations (actorVariant); actorAnimFrame steps through the
   formation */
void UpdateEnemyGenerator(int16 i)
{
    register int16 flag, unused;

    flag = 0;
    if (actorDeathState[i] == 0) {
        actorDeathState[i] = actorHP[i] + 1;
        actorDir[i] = actorHP[i];
    }
    if (actorDir[i] == 0) actorClass[i] = 0;
    if (actorTimer[i] == 0 && actorHP[i] > 0) {
        actorTimer[i] = 0;
        if (actorHeight[i] && difficulty != 1 && actorHP[i] % actorHeight[i] == 0) flag = 1;
        switch (actorVariant[i]) {
        case 1:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 0, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 2:
            actorHP[i]--;
            NewActor(actorX[i] + actorAnimFrame[i], actorY[i], 1, 1, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 6;
            if (actorAnimFrame[i] >= 12) actorAnimFrame[i] = 0;
            break;
        case 3:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 2, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 4:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 3, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 5:
            actorHP[i]--;
            if (actorAnimFrame[i]) NewActor(actorX[i], actorY[i], 1, 4, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (!actorAnimFrame[i]) NewActor(actorX[i], actorY[i], 1, 5, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        case 6:
            actorHP[i]--;
            NewActor(actorAnimFrame[i] + 1, actorY[i], 1, 6, i, 5, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 5;
            break;
        case 7:
            if (actorAnimFrame[i] < 5) {
                NewActor(0x10, actorY[i], 1, 0, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                actorHP[i]--;
            }
            if (actorAnimFrame[i] > 4 && actorAnimFrame[i] < 10) {
                NewActor(-2, actorY[i] + 90, 1, 7, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                actorHP[i]--;
            }
            if (actorAnimFrame[i] > 9 && actorAnimFrame[i] < 15) {
                NewActor(0x20, actorY[i] + 90, 1, 8, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                actorHP[i]--;
            }
            actorAnimFrame[i]++;
            break;
        case 8:
            actorHP[i] -= 2;
            NewActor(0x20, actorY[i] + 50, 1, 9, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(-2, actorY[i] + 50, 1, 0xa, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 9:
            actorHP[i]--;
            switch (actorAnimFrame[i]) {
            case 0:
                NewActor(actorX[i], actorY[i], 1, 4, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            case 1:
                NewActor(actorX[i], actorY[i], 1, 5, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            case 2:
                NewActor(actorX[i], actorY[i], 1, 0xb, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            case 3:
                NewActor(actorX[i], actorY[i], 1, 0xc, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            }
            actorAnimFrame[i]++;
            if (actorAnimFrame[i] >= 4) actorAnimFrame[i] = 0;
            break;
        case 10:
            actorHP[i] -= 4;
            NewActor(actorAnimFrame[i] + 8, actorY[i], 1, 4, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 8, actorY[i], 1, 5, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 8, actorY[i], 1, 0xb, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 8, actorY[i], 1, 0xc, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 7;
            break;
        case 11:
            actorHP[i] -= 4;
            NewActor(actorAnimFrame[i] + 8, actorY[i], 1, 0xd, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 8, actorY[i], 1, 0xe, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 8, actorY[i], 1, 0xf, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 8, actorY[i], 1, 0x10, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 7;
            break;
        case 12:
            actorHP[i]--;
            if (actorAnimFrame[i]) NewActor(-2, actorY[i] + 110, 1, 0x11, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (!actorAnimFrame[i]) NewActor(-2, actorY[i] + 110, 1, 0x12, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        case 13:
            actorHP[i]--;
            if (actorAnimFrame[i]) NewActor(0x20, actorY[i] + 110, 1, 0x13, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (!actorAnimFrame[i]) NewActor(0x20, actorY[i] + 110, 1, 0x14, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        case 14:
            switch (actorAnimFrame[i]) {
            case 0:
                NewActor(0x20, actorY[i] + 110, 1, 0x13, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            case 1:
                NewActor(0x20, actorY[i] + 110, 1, 0x14, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            case 2:
                NewActor(-2, actorY[i] + 80, 1, 0x11, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            case 3:
                NewActor(-2, actorY[i] + 80, 1, 0x12, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            case 4:
                NewActor(0x20, actorY[i] + 50, 1, 0x13, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            case 5:
                NewActor(0x20, actorY[i] + 50, 1, 0x14, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                break;
            }
            actorHP[i]--;
            actorAnimFrame[i]++;
            if (actorAnimFrame[i] > 5) actorAnimFrame[i] = 0;
            break;
        case 15:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i] + 170, 1, 0x15, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 16:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i] + 170, 1, 0x16, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 17:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 0x17, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 18:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 0x18, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 19:
            actorHP[i] -= 2;
            if (actorAnimFrame[i] < 5) {
                NewActor(-2, actorY[i], 1, 0x17, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                NewActor(0x20, actorY[i], 1, 0x18, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            }
            if (actorAnimFrame[i] > 4 && actorAnimFrame[i] < 10) {
                NewActor(-2, actorY[i] + 160, 1, 0x16, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                NewActor(0x20, actorY[i] + 160, 1, 0x15, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            }
            actorAnimFrame[i]++;
            break;
        case 20:
            actorHP[i]--;
            if (actorAnimFrame[i] < 3) NewActor(-2, actorY[i] + 90, 1, 0x11, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (actorAnimFrame[i] > 2 && actorAnimFrame[i] < 6) NewActor(0x20, actorY[i] + 110, 1, 0x13, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (actorAnimFrame[i] > 5 && actorAnimFrame[i] < 9) NewActor(-2, actorY[i] + 50, 1, 0x11, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (actorAnimFrame[i] > 8 && actorAnimFrame[i] < 12) NewActor(0x20, actorY[i] + 70, 1, 0x13, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i]++;
            break;
        case 21:
            actorHP[i]--;
            if (actorAnimFrame[i] == 0) NewActor(4, actorY[i], 1, 0x19, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (actorAnimFrame[i] == 1) NewActor(0x12, actorY[i], 1, 0x19, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        case 22:
            actorHP[i]--;
            if (actorAnimFrame[i] == 0) NewActor(actorX[i], actorY[i], 1, 0x19, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (actorAnimFrame[i] == 1) NewActor(actorX[i], actorY[i], 1, 0x1a, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        case 23:
            actorHP[i]--;
            if (actorAnimFrame[i] == 0) NewActor(actorX[i] - 8, actorY[i], 1, 0x19, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (actorAnimFrame[i] == 1) NewActor(actorX[i] + 8, actorY[i], 1, 0x1a, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        case 24:
            actorHP[i] -= 4;
            NewActor(actorX[i], actorY[i], 1, 0x10, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorX[i] + 4, actorY[i], 1, 0xf, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorX[i] + 10, actorY[i], 1, 0xe, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorX[i] + 14, actorY[i], 1, 0xd, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 25:
            actorHP[i] -= 4;
            NewActor(actorAnimFrame[i], actorY[i], 1, 0x10, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 4, actorY[i], 1, 0xf, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 10, actorY[i], 1, 0xe, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(actorAnimFrame[i] + 14, actorY[i], 1, 0xd, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 8;
            break;
        case 26:
            actorHP[i]--;
            if (actorAnimFrame[i] == 0) NewActor(0, actorY[i], 1, 5, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            if (actorAnimFrame[i] == 1) NewActor(0x1e, actorY[i], 1, 4, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        case 27:
            actorHP[i]--;
            NewActor(0x15 - actorAnimFrame[i], actorY[i], 1, 2, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 3;
            break;
        case 28:
            actorHP[i]--;
            NewActor(0x20, 0x8c - actorAnimFrame[i], 1, 8, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 13;
            break;
        case 29:
            actorHP[i]--;
            NewActor(-2, 0x8c - actorAnimFrame[i], 1, 0x1b, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 13;
            break;
        case 30:
            actorHP[i] -= 2;
            NewActor(-2, 0x8c - actorAnimFrame[i], 1, 0x1b, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            NewActor(0x20, 0x7f - actorAnimFrame[i], 1, 8, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 13;
            break;
        case 31:
            actorHP[i]--;
            NewActor(0x1a - actorAnimFrame[i], actorY[i], 1, 1, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 3;
            break;
        case 32:
            actorHP[i]--;
            NewActor(0x1e - actorAnimFrame[i], actorY[i], 1, 3, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            actorAnimFrame[i] += 3;
            break;
        case 33:
            actorHP[i] -= 2;
            if (actorAnimFrame[i] == 0) {
                NewActor(-2, actorY[i] + 50, 1, 0xa, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                NewActor(0x20, actorY[i] + 90, 1, 0x1c, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            }
            if (actorAnimFrame[i] == 1) {
                NewActor(0x20, actorY[i] + 50, 1, 9, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
                NewActor(-2, actorY[i] + 90, 1, 7, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            }
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        case 34:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 4, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 35:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 0xb, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 36:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 0xc, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 37:
            actorHP[i]--;
            NewActor(actorX[i], actorY[i], 1, 5, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, actorWidth[i], flag);
            break;
        case 38:
            actorHP[i]--;
            if (actorAnimFrame[i] == 0) NewActor(0, 0, 1, 0x1d, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, 1, 0);
            if (actorAnimFrame[i] == 1) NewActor(0x1e, 0, 1, 0x1e, i, 1, actorTile[i], 0, 0xb, 7, actorExplosion[i], 2, 1, 0);
            actorAnimFrame[i] = !actorAnimFrame[i];
            break;
        }
    }
    actorTimer[i]++;
    if (actorTimer[i] == actorRate[i]) actorTimer[i] = 0;
}

/* 1A4B1 [sub_1a4b1, medium]: enemy that follows path actorVariant in enemyPaths (one of
   a group led by actor actorRate) */
int16 UpdatePathEnemy(int16 i)
{
    byte flag, frame;
    register int16 n;

    flag = 0;
    frame = 0;
    if (actorTile2[i] == 9 && actorHeight[i] == 1) {
        n = DirectionToPlayer16(actorX[i], actorY[i] - 8);
        FireEnemyBullet(actorX[i] + 1, actorY[i] - 8, n);
    }
    actorTile2[i]++;
    if ((int16)actorTile2[i] >= 12) actorTile2[i] = 0;
    n = enemyPaths[actorVariant[i]][actorTimer[i]];
    if (n == 40) {
        actorTimer[i]++;
        n = enemyPaths[actorVariant[i]][actorTimer[i]];
    }
    if (n == 0) {
        actorAnimFrame[i] = 1;
        flag = 1;
        actorTimer[i]--;
        n = enemyPaths[actorVariant[i]][actorTimer[i]];
    }
    if (n == 20) {
        actorAnimFrame[i] = 1;
        actorTimer[i] = 0;
        n = enemyPaths[actorVariant[i]][actorTimer[i]];
    }
    if (n == 30) {
        actorAnimFrame[i] = 1;
        actorTimer[i] -= enemyPaths[actorVariant[i]][actorTimer[i] + 1];
        n = enemyPaths[actorVariant[i]][actorTimer[i]];
    }
    switch (n) {
    case 1:
        frame = 0;
        actorY[i] -= 4;
        break;
    case 2:
        frame = 0;
        if (actorY[i] % 8) actorX[i]++;
        actorY[i] -= 4;
        break;
    case 3:
        frame = 1;
        actorX[i]++;
        actorY[i] -= 4;
        break;
    case 4:
        frame = 1;
        actorX[i]++;
        actorY[i] -= 2;
        break;
    case 5:
        frame = 2;
        actorX[i]++;
        break;
    case 6:
        frame = 3;
        actorX[i]++;
        actorY[i] += 2;
        break;
    case 7:
        frame = 3;
        actorX[i]++;
        actorY[i] += 4;
        break;
    case 8:
        frame = 4;
        if (actorY[i] % 8) actorX[i]++;
        actorY[i] += 4;
        break;
    case 9:
        frame = 4;
        actorY[i] += 4;
        break;
    case 10:
        frame = 4;
        if (actorY[i] % 8) actorX[i]--;
        actorY[i] += 4;
        break;
    case 11:
        frame = 5;
        actorX[i]--;
        actorY[i] += 4;
        break;
    case 12:
        frame = 5;
        actorX[i]--;
        actorY[i] += 2;
        break;
    case 13:
        frame = 6;
        actorX[i]--;
        break;
    case 14:
        frame = 7;
        actorX[i]--;
        actorY[i] -= 2;
        break;
    case 15:
        frame = 7;
        actorX[i]--;
        actorY[i] -= 4;
        break;
    case 16:
        frame = 0;
        if (actorY[i] % 8) actorX[i]--;
        actorY[i] -= 4;
        break;
    }
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 3, 32)) {
        switch (actorWidth[i]) {
        case 1:
            DrawSprite(actorTile[i] + frame, actorX[i], actorY[i]);
            n = IsHitByPlayerShot(actorX[i], actorY[i], 1, 16);
            if (!n) {
                n = IsTouchingPlayer(actorX[i], actorY[i], 1, 16);
                if (n) actorHP[i] = 0;
            }
            break;
        case 2:
            DrawSprite(actorTile[i], actorX[i], actorY[i] - 16);
            DrawSprite(actorTile[i] + 1, actorX[i] + 2, actorY[i] - 16);
            DrawSprite(actorTile[i] + 20, actorX[i], actorY[i]);
            DrawSprite(actorTile[i] + 21, actorX[i] + 2, actorY[i]);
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
            DrawSprite(actorTile[i] + actorStep[i], actorX[i], actorY[i]);
            actorStep[i]++;
            if (actorStep[i] > 7) actorStep[i] = 0;
            n = IsHitByPlayerShot(actorX[i], actorY[i], 1, 16);
            if (!n) {
                n = IsTouchingPlayer(actorX[i], actorY[i], 1, 16);
                if (n) actorHP[i] = 0;
            }
            break;
        }
    } else {
        n = 0;
        if (actorAnimFrame[i] == 1) {
            actorDir[actorRate[i]]--;
            actorClass[i] = 0;
            return n;
        }
    }
    if (n) {
        actorHP[i] = actorHP[i] - n;
        if (actorHP[i] <= 0) {
            actorClass[i] = 0;
            AddScore(actorScore[i]);
            actorDir[actorRate[i]]--;
            actorDeathState[actorRate[i]]--;
            NewExplosion(actorX[i], actorY[i], actorExplosion[i]);
            StartSound(3);
            if (actorDeathState[actorRate[i]] == 1) AwardGroupBonus(i);
        }
    }
    if (actorVariant[i] >= 29) {
        actorStep[i]++;
        if (actorStep[i] > 3) {
            actorStep[i] = 0;
            actorTimer[i]++;
        }
    } else {
        actorTimer[i]++;
    }
}

/* 1AAA3 [sub_1aaa3, high]: last enemy of a group killed: group bonus and a
   powerup */
void AwardGroupBonus(int16 i)
{
    StartSound(0x13);
    switch (actorScore[actorRate[i]]) {
    case 2:
        bonusPoints += difficulty * 500;
        break;
    case 3:
        bonusPoints += difficulty * 1000;
        break;
    case 4:
        bonusPoints += difficulty * 5000;
        break;
    default:
        bonusPoints += difficulty * 250;
        break;
    }
    switch (frameMod6) {
    case 0:
        if (maxShotLimit > shotLimit) {
            NewActor(actorX[i] - 2, actorY[i], 3, 1, 0x32, 4, 0x24c, 0x230, 0, 9, 0xc8, 2, 0, 0);
            break;
        }
    case 4:
        NewActor(actorX[i] - 2, actorY[i], 3, 5, invulnerableDuration * 3, 4, 0x258, 0x230, 0, 9, 0xc8, 2, 0, 0);
        break;
    case 2:
        if (bossLevelState == 0) {
            NewActor(actorX[i] - 2, actorY[i], 3, 3, invulnerableDuration, 4, 0x274, 0x230, 0, 9, 0xc8, 2, 0, 0);
            break;
        }
    case 1:
        NewActor(actorX[i] - 2, actorY[i], 3, 2, 100, 4, 0x260, 0x230, 0, 9, 0xc8, 2, 0, 0);
        break;
    case 3:
        NewActor(actorX[i] - 2, actorY[i], 3, 4, invulnerableDuration * 2, 4, 0x244, 0x230, 0, 9, 0xc8, 2, 0, 0);
        break;
    case 5:
        NewActor(actorX[i] - 2, actorY[i], 3, 6, 1, 4, 0x26c, 0x230, 0, 9, 0xc8, 2, 0, 0);
        break;
    }
}
