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
WEAPONS

Special weapons, enemy bullets and player shots.

Included by unit1.c (module 1135); see there.
*/

/* 08A4B: start one of the 2 special weapons (kind < g_0C44) at (x, y) */
void FireSpecialWeapon(int16 x, int16 y, int16 kind)
{
    register int16 i = 0;

    if (kind < maxPowerLevel) {
        if (statusIconKind == 20) {
            outport(0x3ce, 0x105);
            DrawStatusIcon(1, 3, 3, 3);
            outport(0x3ce, 5);
        }

        SetDrawPage(!drawPageNumber);
        DrawActorTile(powerLevel + 6, 36, 168);
        SetDrawPage(!drawPageNumber);
        DrawActorTile(powerLevel + 6, 36, 168);

        for (; i < 2; i++) {
            if (specialWeaponKind[i] == 0) {
                specialWeaponX[i] = x;
                specialWeaponY[i] = y;
                specialWeaponState[i] = 1;
                specialWeaponPathPos[i] = 0;
                specialWeaponSubStep[i] = 0;
                specialWeaponKind[i] = kind;
                SDL_ONLY(SceneNewObject(SCENE_CARRIER, i);)
                i = 2;
            }
        }
    }
}

/* 08B37: the 2 special weapon carriers: 1 = flying the path at 06E8 (shoot it), 2 = falling pickup */
void UpdateSpecialWeapons(void)
{
    int16 alive = 1;
    register int16 i = 0;
    register int16 frame = 0;
    int16 unused = 0;

    for (; i < 2; i++) {
        if (specialWeaponKind[i] != 0) {
            SDL_ONLY(SceneObject(SCENE_CARRIER, i, specialWeaponX[i], specialWeaponY[i]);)
            if (specialWeaponState[i] == 1) {
                if (specialWeaponSubStep[i] == 0 && specialWeaponPath[specialWeaponPathPos[i]] == 0) {
                    specialWeaponPathPos[i]--;
                    if (!IsOnScreen(specialWeaponX[i], specialWeaponY[i])) specialWeaponKind[i] = 0;
                }

                switch (specialWeaponPath[specialWeaponPathPos[i]]) {
                case 1:
                    frame = 0;
                    specialWeaponY[i] -= 4;
                    break;
                case 2:
                    frame = 160;
                    specialWeaponY[i] -= 4;
                    specialWeaponX[i]++;
                    break;
                case 3:
                    frame = 320;
                    specialWeaponX[i]++;
                    break;
                case 4:
                    frame = 480;
                    specialWeaponY[i] += 4;
                    specialWeaponX[i]++;
                    break;
                case 5:
                    frame = 640;
                    specialWeaponY[i] += 4;
                    break;
                case 6:
                    frame = 800;
                    specialWeaponY[i] += 4;
                    specialWeaponX[i]--;
                    break;
                case 7:
                    frame = 960;
                    specialWeaponX[i]--;
                    break;
                case 8:
                    frame = 1120;
                    specialWeaponY[i] -= 4;
                    specialWeaponX[i]--;
                    break;
                }

                if (IsHitByPlayerShot(specialWeaponX[i] - 1, specialWeaponY[i], 3, 16)) {
                    alive = 0;
                    specialWeaponState[i] = 2;
                    specialWeaponPathPos[i] = 0;
                    specialWeaponSubStep[i] = 0;
                    NewExplosion(specialWeaponX[i], specialWeaponY[i], 9);
                    StartSound(2);
                }

                specialWeaponSubStep[i]++;
                if (specialWeaponSubStep[i] > 3) specialWeaponSubStep[i] = 0;
                if (specialWeaponSubStep[i] == 0) specialWeaponPathPos[i]++;

                if (IsOnScreen(specialWeaponX[i], specialWeaponY[i])) {
                    if (specialWeaponPathPos[i] % 2 != 0) {
                        DrawActorTile(28, specialWeaponX[i] - 1, specialWeaponY[i]);
                        DrawActorTile(29, specialWeaponX[i] + 1, specialWeaponY[i]);
                    }
                    if (specialWeaponPathPos[i] % 2 == 0) {
                        DrawActorTile(30, specialWeaponX[i] - 1, specialWeaponY[i]);
                        DrawActorTile(31, specialWeaponX[i] + 1, specialWeaponY[i]);
                    }
                    DrawNumberFlushRight(0, specialWeaponX[i], specialWeaponY[i] + 4, blinkColors[specialWeaponTimer % 7], 0);
                    DrawNumberFlushRight(powerLevel, specialWeaponX[i] + 1, specialWeaponY[i] + 4, blinkColors[specialWeaponTimer % 7], 0);
                }
            }

            if (specialWeaponState[i] == 2) {
                alive = 0;
                specialWeaponY[i] += 2;
                specialWeaponSubStep[i]++;
                if (specialWeaponSubStep[i] > 1) specialWeaponSubStep[i] = 0;
                if (specialWeaponSubStep[i] == 0) {
                    specialWeaponPathPos[i]++;
                    if (specialWeaponPathPos[i] >= 8) specialWeaponPathPos[i] = 0;
                }

                if (IsOnScreen(specialWeaponX[i], specialWeaponY[i]) && powerLevel <= maxPowerLevel) {
                    if (specialWeaponSubStep[i] == 0) DrawActorTile(powerLevel + 6, specialWeaponX[i], specialWeaponY[i]);
                    if (specialWeaponSubStep[i] == 1) DrawActorTileIntensity(powerLevel + 6, specialWeaponX[i], specialWeaponY[i]);
                } else if (alive == 0) {
                    specialWeaponKind[i] = 0;
                }

                if (IsTouching(specialWeaponX[i], specialWeaponY[i] - 8, 1, 16, playerX, playerY, playerWidth, playerHeight, 1)) {
                    specialWeaponKind[i] = 0;
                    powerLevel++;
                    if (powerLevel > maxPowerLevel) powerLevel = maxPowerLevel;
                    StartSound(9);
                    SetPowerLevel(powerLevel);
                }
            }

            if (specialWeaponKind[i] == 0 && statusIconKind == 20) DrawStatusIcon(9, 1, 11, 1);
        }
    }
}

/* 08F92: fire an enemy bullet from (x, y) in direction dir (0..16) */
void FireEnemyBullet(int16 x, int16 y, int16 dir)
{
    register int16 i;

    for (i = 0; i < 20; i++) {
        if (enemyBullets[i].active == 0) {
            StartSound(4);
            enemyBullets[i].x = x;
            enemyBullets[i].y = y;
            enemyBullets[i].active = dir + 1;
            enemyBullets[i].timer = 0;
            SDL_ONLY(SceneNewObject(SCENE_BULLET, i);)
            i = 20;
        }
    }
}

/* 0902D: move and draw the enemy bullets; 16 directions, x moves on some frames */
/* TODO not yet byte-exact: same size, but TC keeps a dead "jmp" (the else
   stub) after case 7 where the original has it after case 8.
   Case 2 cross-jumps into case 8's "if (timer == 3 ..." code, and the stub is
   the unreachable "jmp" to the shared DrawSprite(frame + 138) in case 13.
   Tried 2026-12-13: case 7 as "y += 3; goto label-in-case-5" drops the stub
   after case 7 (function 3 bytes short), but case 8 (if/else-if or ||) then
   still keeps no dead "jmp L0947a" after "L092ae: jmp L092fa".
   Tried 2026-12-14 (~80 variants, none exact): case 8 as ||, else-if, nested
   if, "!= 0" or "!= 3" tests, "break" inside branches, a label or a goto
   into case 13 for the else; case 2 as || or else-if; case 7 with "!= 1",
   inner breaks or goto; cases 3/4/5 with "step != 1". || in case 8 (without
   goto in case 7) or breaks in its branches make case 8 jump into case 2
   instead. Only "goto" in case 7 plus || or else-if in case 8 gives the
   original case 2/7/8 code, minus the stub. This is the only difference
   left in the whole linked and LZEXE-packed executable. */
void UpdateEnemyBullets(void)
{
    register int16 i = 0;
    int16 step = i;
    register int16 frame = i;

    for (; i < 20; i++) {
        if (enemyBullets[i].active != 0 && IsOnScreen(enemyBullets[i].x, enemyBullets[i].y)) {
            SDL_ONLY(SceneObject(SCENE_BULLET, i, enemyBullets[i].x, enemyBullets[i].y);)
            frame = enemyBullets[i].timer % 2;
            enemyBullets[i].timer++;
            if (enemyBullets[i].timer > 3) enemyBullets[i].timer = 0;
            step = enemyBullets[i].timer;
            if (enemyBullets[i].timer == 3) step = 1;

            if (IsTouchingPlayer(enemyBullets[i].x, enemyBullets[i].y, 0, 8)) enemyBullets[i].active = 0;

            switch (enemyBullets[i].active) {
            case 2:
                if (enemyBullets[i].timer == 3) enemyBullets[i].x++;
                enemyBullets[i].y -= 4;
                if (enemyBullets[i].timer == 3 || enemyBullets[i].timer == 0) {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 3:
                enemyBullets[i].y -= 3;
                if (step == 1) {
                    enemyBullets[i].x++;
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 4:
                enemyBullets[i].y--;
                if (step == 1) {
                    enemyBullets[i].x++;
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 9:
                enemyBullets[i].y += 4;
                DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                break;
            case 8:
                if (enemyBullets[i].timer == 3) enemyBullets[i].x++;
                enemyBullets[i].y += 4;
                if (enemyBullets[i].timer == 3) {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                } else if (enemyBullets[i].timer == 0) {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 7:
                enemyBullets[i].y += 3;
                if (step == 1) {
                    enemyBullets[i].x++;
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 6:
                enemyBullets[i].y++;
            case 5:
                if (step == 1) {
                    enemyBullets[i].x++;
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 10:
                if (enemyBullets[i].timer == 3) enemyBullets[i].x--;
                enemyBullets[i].y += 4;
                if (enemyBullets[i].timer == 3 || enemyBullets[i].timer == 0) {
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 11:
                enemyBullets[i].y += 3;
                if (step == 1) {
                    enemyBullets[i].x--;
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 12:
                enemyBullets[i].y++;
                if (step == 1) {
                    enemyBullets[i].x--;
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 1:
            case 17:
                enemyBullets[i].y -= 4;
                DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                break;
            case 16:
                if (enemyBullets[i].timer == 3) enemyBullets[i].x--;
                enemyBullets[i].y -= 4;
                if (enemyBullets[i].timer == 3 || enemyBullets[i].timer == 0) {
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 15:
                enemyBullets[i].y -= 3;
                if (step == 1) {
                    enemyBullets[i].x--;
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            case 14:
                enemyBullets[i].y--;
            case 13:
                if (step == 1) {
                    enemyBullets[i].x--;
                    DrawSprite(frame + 138, enemyBullets[i].x, enemyBullets[i].y);
                } else {
                    DrawSprite(frame + 118, enemyBullets[i].x, enemyBullets[i].y);
                }
                break;
            }
        } else {
            enemyBullets[i].active = 0;
        }
    }
}

/* 094D5: put a new player shot in the first free slot; kind picks its size */
void AddPlayerShot(int16 x, int16 y, int16 w, int16 h, int16 kind)
{
    register int16 i;

    for (i = 0; i < 35; i++) {
        if (playerShots[i].active == 0) {
            playerShots[i].x = x;
            playerShots[i].y = y;
            playerShots[i].active = 1;
            playerShots[i].w = w;
            playerShots[i].h = h;
            playerShots[i].unknown = kind;
            switch (playerShots[i].unknown) {
            case 1:
            case 5:
                playerShots[i].w = 0;
                playerShots[i].h = 16;
                break;
            case 3:
            case 7:
                playerShots[i].w = 1;
                playerShots[i].h = 8;
                break;
            case 2:
            case 4:
            case 6:
            case 8:
            case 10:
                playerShots[i].w = 1;
                playerShots[i].h = 16;
                break;
            }
            playerShotCount++;
            SDL_ONLY(SceneNewObject(SCENE_SHOT, i);)
            i = 35;
        }
    }
}

/* 09656: move, draw and retire the player shots */
void UpdatePlayerShots(void)
{
    register int16 i;

    for (i = 0; i < 35; i++) {
        if (playerShots[i].active != 0) {
            SDL_ONLY(SceneObject(SCENE_SHOT, i, playerShots[i].x, playerShots[i].y);)
            if (IsOnScreen(playerShots[i].x, playerShots[i].y)) {
                switch (playerShots[i].unknown) {
                case 1:
                    playerShots[i].y -= playerShotSpeedY;
                    DrawSprite(32, playerShots[i].x, playerShots[i].y);
                    if (IsMapHitByPlayerShot(playerShots[i].x, playerShots[i].y + 2) == 1) {
                        playerShots[i].active = 0;
                        playerShotCount--;
                    }
                    break;
                case 2:
                    playerShots[i].x += playerShotSpeedX;
                    playerShots[i].y -= playerShotSpeedY;
                    DrawSprite(33, playerShots[i].x, playerShots[i].y);
                    if (IsMapHitByPlayerShot(playerShots[i].x + 1, playerShots[i].y + 2) == 1) {
                        playerShots[i].active = 0;
                        playerShotCount--;
                    }
                    break;
                case 3:
                    playerShots[i].x += playerShotSpeedX;
                    DrawSprite(34, playerShots[i].x, playerShots[i].y);
                    if (IsMapHitByPlayerShot(playerShots[i].x + 1, playerShots[i].y + 2) == 1) {
                        playerShots[i].active = 0;
                        playerShotCount--;
                    }
                    break;
                case 4:
                    playerShots[i].x += playerShotSpeedX;
                    playerShots[i].y += playerShotSpeedY;
                    DrawSprite(35, playerShots[i].x, playerShots[i].y);
                    if (IsMapHitByPlayerShot(playerShots[i].x + 1, playerShots[i].y + 8) == 1) {
                        playerShots[i].active = 0;
                        playerShotCount--;
                    }
                    break;
                case 5:
                    playerShots[i].y += playerShotSpeedY;
                    DrawSprite(36, playerShots[i].x, playerShots[i].y);
                    if (IsMapHitByPlayerShot(playerShots[i].x, playerShots[i].y + 14) == 1) {
                        playerShots[i].active = 0;
                        playerShotCount--;
                    }
                    break;
                case 6:
                    playerShots[i].x -= playerShotSpeedX;
                    playerShots[i].y += playerShotSpeedY;
                    DrawSprite(37, playerShots[i].x, playerShots[i].y);
                    if (IsMapHitByPlayerShot(playerShots[i].x, playerShots[i].y + 8) == 1) {
                        playerShots[i].active = 0;
                        playerShotCount--;
                    }
                    break;
                case 7:
                    playerShots[i].x -= playerShotSpeedX;
                    DrawSprite(38, playerShots[i].x, playerShots[i].y);
                    if (IsMapHitByPlayerShot(playerShots[i].x, playerShots[i].y + 2) == 1) {
                        playerShots[i].active = 0;
                        playerShotCount--;
                    }
                    break;
                case 8:
                    playerShots[i].x -= playerShotSpeedX;
                    playerShots[i].y -= playerShotSpeedY;
                    DrawSprite(39, playerShots[i].x, playerShots[i].y);
                    if (IsMapHitByPlayerShot(playerShots[i].x, playerShots[i].y + 2) == 1) {
                        playerShots[i].active = 0;
                        playerShotCount--;
                    }
                    break;
                case 10:
                    switch (playerShots[i].active) {
                    case 1:
                        playerShots[i].x += playerShots[i].w * playerShotSpeedX;
                        playerShots[i].y += playerShots[i].h * playerShotSpeedY;
                        playerShots[i].active++;
                        DrawSprite(118, playerShots[i].x, playerShots[i].y);
                        break;
                    case 2:
                        playerShots[i].x += playerShots[i].w * playerShotSpeedX - 1;
                        playerShots[i].y += playerShots[i].h * playerShotSpeedY;
                        playerShots[i].active++;
                        DrawSprite(119, playerShots[i].x, playerShots[i].y);
                        break;
                    case 3:
                        playerShots[i].x += playerShots[i].w * playerShotSpeedX + 1;
                        playerShots[i].y += playerShots[i].h * playerShotSpeedY;
                        playerShots[i].active++;
                        DrawSprite(118, playerShots[i].x, playerShots[i].y);
                        break;
                    case 4:
                        playerShots[i].x += playerShots[i].w * playerShotSpeedX + 1;
                        playerShots[i].y += playerShots[i].h * playerShotSpeedY;
                        playerShots[i].active++;
                        DrawSprite(119, playerShots[i].x, playerShots[i].y);
                        break;
                    case 5:
                        playerShots[i].x += playerShots[i].w * playerShotSpeedX - 1;
                        playerShots[i].y += playerShots[i].h * playerShotSpeedY;
                        playerShots[i].active = 2;
                        DrawSprite(118, playerShots[i].x, playerShots[i].y);
                        break;
                    }
                    break;
                }
            } else {
                playerShots[i].active = 0;
                playerShotCount--;
            }
        }
    }
}
