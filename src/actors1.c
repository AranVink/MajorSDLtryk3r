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
ACTORS, PART 1

Scenery objects, bonuses, aiming at the player, turrets and the mini-boss.

Included by unit1.c (module 1135); see there.
*/

/* 06223 [sub_06223, high]: put a new entry into the first free of 20 slots */
void NewSceneryObject(int16 a, int16 b, int16 c, int16 d, int16 e, int16 f)
{
    register int16 i;

    for (i = 0; i < 20; i++) {
        if (sceneryKind[i] == 0) {
            sceneryX[i] = a;
            sceneryY[i] = b + d;
            sceneryKind[i] = c;
            scenerySpeed[i] = d;
            sceneryUnused[i] = 0;
            sceneryTile1[i] = e;
            sceneryTile2[i] = f;
            SDL_ONLY(SceneNewObject(SCENE_SCENERY, i);)
            i = 20;
        }
    }
}

/* 06292: draw the 20 scenery objects from NewSceneryObject, scrolling them down by g_018E */
void DrawSceneryObjects(void)
{
    register int16 i;

    for (i = 0; i < 20; i++) {
        if (sceneryKind[i] != 0) {
            SDL_ONLY(SceneObject(SCENE_SCENERY, i, sceneryX[i], sceneryY[i]);)
            switch (sceneryKind[i]) {
            case 1:
                if (IsOnScreen(sceneryX[i], sceneryY[i])) {
                    if (drawPageNumber) {
                        DrawActorTile(sceneryTile1[i], sceneryX[i], sceneryY[i]);
                    } else {
                        DrawActorTile(sceneryTile2[i], sceneryX[i], sceneryY[i]);
                    }
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 2:
                if (IsAreaOnScreen(sceneryX[i], sceneryY[i] - 16, 3, 32)) {
                    DrawSprite2x2(sceneryTile1[i], sceneryX[i], sceneryY[i] - 16);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 3:
                if (IsOnScreen(sceneryX[i], sceneryY[i])) {
                    DrawSprite2(sceneryTile1[i], sceneryX[i], sceneryY[i]);
                    DrawSprite2(400, sceneryX[i], sceneryY[i]);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 4:
                if (IsAreaOnScreen(sceneryX[i], sceneryY[i], 3, 16)) {
                    DrawSprite2(sceneryTile1[i], sceneryX[i], sceneryY[i]);
                    DrawSprite2(sceneryTile1[i] + 1, sceneryX[i] + 2, sceneryY[i]);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 5:
                if (IsAreaOnScreen(sceneryX[i], sceneryY[i], 3, 32)) {
                    DrawSprite2x2(sceneryTile1[i], sceneryX[i], sceneryY[i] - 16);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 6:
                if (IsOnScreen(sceneryX[i], sceneryY[i])) {
                    if (drawPageNumber) {
                        DrawSprite(sceneryTile1[i], sceneryX[i], sceneryY[i]);
                    } else {
                        DrawSprite(sceneryTile2[i], sceneryX[i], sceneryY[i]);
                    }
                    DrawSprite(400, sceneryX[i], sceneryY[i]);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 7:
                if (IsAreaOnScreen(sceneryX[i], sceneryY[i] - 16, 3, 32)) {
                    if (drawPageNumber) {
                        DrawSprite2x2(sceneryTile1[i], sceneryX[i], sceneryY[i] - 16);
                    } else {
                        DrawSprite2x2(sceneryTile2[i], sceneryX[i], sceneryY[i] - 16);
                    }
                    DrawSprite2x2(402, sceneryX[i], sceneryY[i] - 16);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 8:
                if (IsAreaOnScreen(sceneryX[i], sceneryY[i], 5, 16)) {
                    DrawSpriteBlock(sceneryTile1[i], sceneryX[i], sceneryY[i], 3, 1);
                    DrawSpriteBlock(400, sceneryX[i], sceneryY[i], 3, 1);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 9:
                if (IsAreaOnScreen(sceneryX[i], sceneryY[i], 5, 16)) {
                    DrawSpriteBlock(sceneryTile1[i], sceneryX[i], sceneryY[i], 3, 1);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            case 10:
                if (IsAreaOnScreen(sceneryX[i], sceneryY[i] - 32, 3, 48)) {
                    DrawSpriteBlock(sceneryTile1[i], sceneryX[i], sceneryY[i] - 32, 2, 3);
                    sceneryY[i] += frontScrollSpeed;
                } else {
                    sceneryKind[i] = 0;
                }
                break;
            }
        }
    }
}

/* 066C6: award points for a bonus (kind 1..4, scaled by g_00C1) and show it */
void AwardBonus(int16 x, int16 y, register int16 kind)
{
    if (kind == 1) bonusPoints += difficulty * 250;
    if (kind == 2) bonusPoints += difficulty * 500;
    if (kind == 3) bonusPoints += difficulty * 1000;
    if (kind == 4) bonusPoints += difficulty * 5000;

    NewActor(x - 2, y, 5, kind, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0);
}

/* 06758 [sub_06758, low]: a falling two-frame actor; frames by
   g_5A72[actor] */
void UpdateFallingObject(register int16 actor)
{
    register int16 tile1;
    int16 tile2;

    switch (actorVariant[actor]) {
    case 1:
        tile1 = 40;
        tile2 = 41;
        break;
    case 2:
        tile1 = 42;
        tile2 = 43;
        break;
    case 3:
        tile1 = 44;
        tile2 = 45;
        break;
    case 4:
        tile1 = 46;
        tile2 = 47;
        break;
    }

    if (IsOnScreen(actorX[actor], actorY[actor])) {
        if (drawPageNumber) {
            DrawActorTile(tile1, actorX[actor], actorY[actor]);
        } else {
            DrawActorTile(tile2, actorX[actor], actorY[actor]);
        }
        actorY[actor] += 3;
    } else {
        actorClass[actor] = 0;
    }
}

/* 06812: 8-way direction from (x, y) toward the player (1 = up .. 8, 5 = down) */
int16 DirectionToPlayer(register int16 x, int16 y)
{
    if (y + 32 < playerY) {
        if (x + 4 < playerX) return 4;
        if (x - 4 > playerX) return 6;
        return 5;
    }

    if (y - 16 > playerY) {
        if (x + 4 < playerX) return 2;
        if (x - 4 > playerX) return 8;
        return 1;
    }

    if (playerX >= x) return 3;
    return 7;
}

/* 0688D: 16-way direction from (x, y) toward the player, from the slope */
int16 DirectionToPlayer16(int16 x, int16 y)
{
    int16 x1 = 0, y1 = 0, x2 = 0, y2 = 0, slope = 0, tmp = 0;

    x1 = x;
    y1 = y;
    x2 = playerX + 1;
    y2 = playerY;

    if (x2 > x1) {
        tmp = x2;
        x2 = x1;
        x1 = tmp;
    }

    if (y2 < y1) {
        tmp = y2;
        y2 = y1;
        y1 = tmp;
    }

    x1 = x1 - x2;
    y1 = y2 - y1;

    if (x1 == 0) x1 = 1;

    if (y1 == 0) {
        slope = 0;
    } else {
        slope = y1 / x1;
    }

    if (slope < 2) {
        slope = 4;
    } else if (slope >= 2 && slope < 4) {
        slope = 3;
    } else if (slope >= 4 && slope < 8) {
        slope = 2;
    } else if (slope >= 8 && slope < 32) {
        slope = 1;
    } else if (slope >= 32) {
        slope = 0;
    }

    if (y >= playerY) {
        if (x <= playerX) return slope;
        if (x > playerX) return 16 - slope;
    }

    if (y < playerY) {
        if (x <= playerX) return 8 - slope;
        if (x > playerX) return slope + 8;
    }
}

/* 0699B: the 10 turrets at 4A5A: 1 = waiting, 2 = active, 3 = destroyed */
void UpdateTurrets(void)
{
    register int16 i;
    register int16 dir;

    for (i = 0; i < 10; i++) {
        if (turrets[i].active != 0) {
            SDL_ONLY(SceneObject(SCENE_TURRET, i, turrets[i].x, turrets[i].y);)
            switch (turrets[i].active) {
            case 1:
                if (IsFrontLayerRow(turrets[i].x, turrets[i].y)) {
                    turrets[i].active = 2;
                    SDL_ONLY(SceneNewObject(SCENE_TURRET, i);)
                    turrets[i].x = abs(frontLayerColumn - turrets[i].x) + 2;
                    turrets[i].y = frontScrollSpeed;
                }
                break;
            case 2:
                if (IsOnScreen(turrets[i].x, turrets[i].y)) {
                    dir = DirectionToPlayer(turrets[i].x, turrets[i].y);
                    DrawActorTile(dir + 59, turrets[i].x, turrets[i].y);

                    if (turrets[i].timer >= 40) {
                        dir = DirectionToPlayer16(turrets[i].x, turrets[i].y);
                        FireEnemyBullet(turrets[i].x, turrets[i].y + 4, dir);
                        turrets[i].timer = 0;
                    }

                    if (IsHitByPlayerShot(turrets[i].x, turrets[i].y, 1, 16)) {
                        turrets[i].active = 3;
                        turrets[i].timer = 0;
                        AddScore(200);
                        NewExplosion(turrets[i].x, turrets[i].y, 12);
                        NewExplosion(turrets[i].x, turrets[i].y, 3);
                        NewExplosion(turrets[i].x, turrets[i].y, 4);
                        NewExplosion(turrets[i].x, turrets[i].y, 5);
                        NewExplosion(turrets[i].x, turrets[i].y, 6);
                    }

                    turrets[i].y += frontScrollSpeed;
                    turrets[i].timer++;
                } else {
                    turrets[i].active = 0;
                }
                break;
            case 3:
                if (IsOnScreen(turrets[i].x, turrets[i].y)) {
                    if (turrets[i].timer == 0) {
                        DrawActorTile(68, turrets[i].x, turrets[i].y);
                    } else {
                        DrawActorTile(69, turrets[i].x, turrets[i].y);
                    }

                    turrets[i].timer++;
                    if (turrets[i].timer > 1) turrets[i].timer = 0;

                    turrets[i].y += frontScrollSpeed;
                } else {
                    turrets[i].active = 0;
                }
                break;
            }
        }
    }
}

/*
06E81: the mini-boss at (g_50B2, g_50B8). State g_06AD: 1 = waiting to enter,
2 = flying the path at g_06AE (directions 1..8, 0 = repeat from 8), 3 = shot
down, dropping pickup g_670F. Returns g_0C2E when it touches the player.
*/
int16 UpdateMiniBoss(void)
{
    register int16 dir;

    miniBossFrame++;
    if (miniBossFrame > 15) miniBossFrame = 0;

    if (miniBossState == 0) return 0;
    SDL_ONLY(SceneObject(SCENE_MINI_BOSS, 0, miniBossX, miniBossY);)

    switch (miniBossState) {
    case 1:
        if (IsFrontLayerRow(miniBossX, miniBossY)) {
            miniBossState = 2;
            SDL_ONLY(SceneNewObject(SCENE_MINI_BOSS, 0);)
            miniBossX = 31;
            miniBossY = 32;
            miniBossPathPos = 0;
            miniBossFrame = 0;
        }
        break;

    case 2:
        if (miniBossFrame == 7) {
            dir = DirectionToPlayer16(miniBossX + 2, miniBossY - 16);
            if (dir > 6 && dir < 10) {
                dir = 10;
                if (playerX > miniBossX) dir = 6;
            }
            if (IsOnScreen(miniBossX + 3, miniBossY - 16)) {
                FireEnemyBullet(miniBossX + 1, miniBossY - 16, dir);
            }
        }

        if (miniBossPath[miniBossPathPos] == 0) miniBossPathPos = 8;

        switch (miniBossPath[miniBossPathPos]) {
        case 1:
            miniBossY -= 4;
            break;
        case 2:
            miniBossX++;
            miniBossY -= 4;
            break;
        case 3:
            miniBossX++;
            break;
        case 4:
            miniBossX++;
            miniBossY += 4;
            break;
        case 5:
            miniBossY += 4;
            break;
        case 6:
            miniBossX--;
            miniBossY += 4;
            break;
        case 7:
            miniBossX--;
            break;
        case 8:
            miniBossX--;
            miniBossY -= 4;
            break;
        }

        if (miniBossFrame % 2 == 0) miniBossPathPos++;

        if (miniBossY <= 176) {
            if (!SB_IsVocPlaying()) StartSound(24);

            DrawSprite(miniBossFrame % 2 + 98, miniBossX, miniBossY + 12);
            DrawSprite(miniBossFrame % 2 + 98, miniBossX + 2, miniBossY + 12);
            DrawSprite(200, miniBossX, miniBossY - 16);
            DrawSprite(201, miniBossX + 2, miniBossY - 16);
            DrawSprite(220, miniBossX, miniBossY);
            DrawSprite(221, miniBossX + 2, miniBossY);

            if (IsHitByPlayerShot(miniBossX, miniBossY - 16, 3, 32)) {
                miniBossHP--;
                NewExplosion(miniBossX, miniBossY + 8, 7);
                NewExplosion(miniBossX + 4, miniBossY + 8, 7);
                NewExplosion(miniBossX + 2, miniBossY + 4, 7);

                if (miniBossHP == 0) {
                    miniBossState = 3;
                    StartSound(2);
                    NewExplosion(miniBossX + 1, miniBossY, 97);
                } else {
                    StartSound(7);
                }
            }
        } else {
            miniBossState = 0;
        }

        /* damage: smoke from the left engine below 8 hp, the right below 5 */
        if (miniBossHP <= 7) {
            DrawSprite2(drawPageNumber + 538, miniBossX, miniBossY + 8);
            DrawSprite2(drawPageNumber + 558, miniBossX, miniBossY + 16);
        }
        if (miniBossHP <= 4) {
            DrawSprite2(539 - drawPageNumber, miniBossX + 2, miniBossY + 8);
            DrawSprite2(559 - drawPageNumber, miniBossX + 2, miniBossY + 16);
        }
        if (miniBossFrame % 2 != 0) {
            if (miniBossHP <= 7) NewExplosion(miniBossX, miniBossY + 20, 7);
            if (miniBossHP <= 4) NewExplosion(miniBossX + 2, miniBossY + 20, 7);
        }

        if (IsTouchingPlayer(miniBossX, miniBossY - 16, 3, 32)) return isPlayerHit;
        break;

    case 3:
        miniBossY += 2;

        if (IsOnScreen(miniBossX + 1, miniBossY)) {
            if (miniBossFrame % 2 != 0) {
                DrawActorTile(miniBossPickupKind + 11, miniBossX + 1, miniBossY);
            } else {
                DrawActorTileIntensity(miniBossPickupKind + 11, miniBossX + 1, miniBossY);
            }
        } else {
            miniBossState = 0;
        }

        if (IsTouching(miniBossX + 1, miniBossY, 1, 16, playerX, playerY, playerWidth, playerHeight, 1)) {
            miniBossState = 0;
            StartSound(11);

            switch (miniBossPickupKind) {
            case 1:
                bombs++;
                SetDrawPage(!drawPageNumber);
                DrawTextLine("  ", 35, 128, 0, 1);
                DrawNumberFlushRight(bombs, 36, 128, 15, 0);
                SetDrawPage(!drawPageNumber);
                DrawTextLine("  ", 35, 128, 0, 1);
                DrawNumberFlushRight(bombs, 36, 128, 15, 0);
                break;
            case 2:
                SetOption(1);
                break;
            case 3:
                SetOption(2);
                break;
            case 4:
                SetOption(3);
                break;
            }
        }
        break;
    }
}
