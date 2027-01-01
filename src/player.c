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
PLAYER

Game over, player death, player update, power level and options, drawing the
player, and power-up capsules.

Included by unit1.c (module 1135); see there.
*/

/* 07393: GAME OVER banner; g_0C26 counts frames since the player died */
void ShowGameOver(void)
{
    if (deathState >= 10) {
        powerLevel = 0;

        if (curtainKind < 2) {
            FillPlayfieldPattern(170, 85, 2, 16, 1);
        } else {
            FillPlayfieldPattern(0, 0, 2, 16, curtainColor);
        }

        DrawTextLine("                                ", 2, 80, 15, 1);
        DrawLargeTextLine("   GAME  OVER   ", 2, 88, 7, 13);
        DrawLargeTextLine("   GAME  OVER   ", 2, 88, 13, 0);
        DrawTextLine("                                ", 2, 104, 8, 1);

        if (!isGameOverSoundPlayed && !SB_IsVocPlaying()) {
            StartSound(13);
            isGameOverSoundPlayed = 1;
        }

        if (deathState > 40) {
            isGameOver = 1;
            isGameOverSoundPlayed = 0;
        } else {
            deathState++;
        }
    }
}

/*
0747B: player death. g_0C26: 2 = just hit (explode, lose a life), 3 = waiting
(g_00D0 counts down, then rewind the map to the checkpoint), 1 = respawned
(redraw the side panel, blink for 20 frames).
*/
void UpdatePlayerDeath(void)
{
    byte color = 0;

    if (deathState != 0) {
        if (deathState == 3) {
            deathCountdown--;
            if (deathCountdown == 28) StartSound(14);
            if (deathCountdown == 25) StartSound(14);
            if (deathCountdown == 20) StartSound(14);

            if (deathCountdown <= 1) {
                deathState = 1;
                ResetLevelForRestart();
                SetDrawPage(!drawPageNumber);
                DrawActorTile(6, 36, 80);
                SetDrawPage(!drawPageNumber);
                DrawActorTile(6, 36, 80);
                isLevelReloadPending = 1;

                frontLayerRow += mapWidth * 20;
                backLayerRow += mapWidth * 10;
                if (mapWidth * mapHeight - mapWidth * 12 < frontLayerRow) {
                    frontLayerRow = mapWidth * mapHeight - mapWidth * 12;
                    backLayerRow = mapWidth * mapHeight - mapWidth * 12;
                }

                switch (levelNum) {
                case 11:
                case 23:
                case 35:
                    bossLevelState = 1;
                    /* fall through */
                case 2:
                case 5:
                case 8:
                case 14:
                case 17:
                case 20:
                case 26:
                case 29:
                case 32:
                    frontLayerRow = mapWidth * mapHeight - mapWidth * 12;
                    backLayerRow = mapWidth * mapHeight - mapWidth * 12;
                }
            }
        }

        if (deathState == 2) {
            invulnerableTime = 1;
            isPlayerHit = 0;
            StartSound(14);
            NewExplosion(playerX + 1, playerY - 16, 98);
            NewExplosion(playerX + 1, playerY + 16, 98);
            NewExplosion(playerX - 1, playerY, 299);
            NewExplosion(playerX + 3, playerY, 299);
            playerX = 16;
            playerY = 169;
            deathState = 3;
            deathCountdown = 30;
            lives--;
            if (lives < 0) deathState = 10;
        }

        if (deathState == 1) {
            powerLevel = 0;
            SetOption(0);
            isPlayerHit = 0;
            invulnerableTime++;
            bombs = startBombs;
            shotLimit = startShotLimit;

            SetDrawPage(!drawPageNumber);
            DrawTextLine("  ", 35, 128, 0, 1);
            DrawNumberFlushRight(bombs, 36, 128, 15, 0);
            SetDrawPage(!drawPageNumber);
            DrawTextLine("  ", 35, 128, 0, 1);
            DrawNumberFlushRight(bombs, 36, 128, 15, 0);
            SetDrawPage(!drawPageNumber);
            DrawTextLine("  ", 35, 120, 0, 1);
            DrawNumberFlushRight(shotLimit + 1, 36, 120, 15, 0);
            SetDrawPage(!drawPageNumber);
            DrawTextLine("  ", 35, 120, 0, 1);
            DrawNumberFlushRight(shotLimit + 1, 36, 120, 15, 0);

            if (lives == 0) {
                color = 13;
            } else {
                color = 15;
            }

            SetDrawPage(!drawPageNumber);
            DrawTextLine("  ", 35, 136, 0, 1);
            DrawNumberFlushRight(lives, 36, 136, color, 0);
            SetDrawPage(!drawPageNumber);
            DrawTextLine("  ", 35, 136, 0, 1);
            DrawNumberFlushRight(lives, 36, 136, color, 0);

            if (invulnerableTime > 20) {
                deathState = 0;
                invulnerableTime = 1;
                playerX = 16;
                playerY = 169;
            }
        }
    }
}

/* 078B3: player update: death, screen transitions, bombs, steering, firing */
void UpdatePlayer(void)
{
    byte color = 0;
    register int16 i;

    UpdatePlayerDeath();

    if (deathState != 0 && deathState < 10 && curtainKind > 1) {
        FillPlayfieldPattern(0, 0, 2, 16, curtainColor);
    }

    if (deathState == 0) {
        if (curtainKind != 0) {
            if (curtainKind == 1) CloseCurtain(curtainColor, playerY);
            if (curtainKind == 2) OpenCurtain(curtainColor, playerY);
            if (curtainKind == 3) CloseCurtain(8, playerY);
            if (curtainKind == 4) OpenCurtain(15, playerY);
            if (curtainKind == 5) OpenCurtain(14, playerY);
            if (curtainKind == 6) OpenCurtain(13, playerY);
            if (curtainKind == 7) OpenCurtain(12, playerY);
            if (curtainKind == 8) OpenCurtain(11, playerY);
            if (curtainKind == 9) OpenCurtain(10, playerY);
            if (curtainKind == 10) OpenCurtain(9, playerY);
            if (curtainKind == 11) OpenCurtain(8, playerY);
        }

        /* bomb: clears the shots at 4F26 */
        if (isBombPressed == 0) canBomb = 1;

        if (isBombPressed == 1 && canBomb == 1) {
            isBombKeyHeld = 1;
            canBomb = 0;

            if (bombFlashState == 0 && bombs > 0) {
                bombFlashState = 2;
                bombs--;

                if (bombs == 0) {
                    color = 13;
                } else {
                    color = 15;
                }

                for (i = 0; i < 20; i++) {
                    enemyBullets[i].active = 0;
                }

                SetDrawPage(!drawPageNumber);
                DrawTextLine("  ", 35, 128, 0, 1);
                DrawNumberFlushRight(bombs, 36, 128, color, 0);
                SetDrawPage(!drawPageNumber);
                DrawTextLine("  ", 35, 128, 0, 1);
                DrawNumberFlushRight(bombs, 36, 128, color, 0);
            }
        } else if (lastScancode != SCANCODE_SPACE) {
            isBombKeyHeld = 0;
        }

        if (drawPageNumber != 0 && rapidFire >= 1 && isFirePressed == 1) canFire = 1;

        playerBankFrame = 0;
        if (isPlayerControlOn != 0 && (isWestKeyDown == 1 || cmdWest == 1)) playerBankFrame = 2;
        if (isPlayerControlOn != 0 && (isEastKeyDown == 1 || cmdEast == 1)) {
            if (playerBankFrame == 2) {
                playerBankFrame = 0;
            } else {
                playerBankFrame = 4;
            }
        }

        if (deathState == 0) {
            if (isFirePressed == 0) canFire = 1;

            if (isFirePressed == 1 && canFire == 1) {
                switch (powerLevel) {
                case 0:
                    if (playerShotCount <= shotLimit) {
                        AddPlayerShot(playerX + 1, playerY + 11, 0, -1, 1);
                        canFire = 0;
                        hasFired = 1;
                        StartSound(0);
                    }
                    break;
                case 1:
                    if (playerShotCount <= shotLimit) {
                        AddPlayerShot(playerX + 1, playerY + 3, 0, -1, 1);
                        canFire = 0;
                        hasFired = 1;
                        StartSound(0);
                    }
                    break;
                case 2:
                    if (shotLimit * 2 >= playerShotCount) {
                        AddPlayerShot(playerX, playerY + 7, 0, -1, 1);
                        AddPlayerShot(playerX + 2, playerY + 7, 0, -1, 1);
                        canFire = 0;
                        hasFired = 1;
                        StartSound(0);
                    }
                    break;
                case 3:
                    if (shotLimit * 3 >= playerShotCount) {
                        AddPlayerShot(playerX, playerY + 7, 0, -1, 1);
                        AddPlayerShot(playerX + 1, playerY + 3, 0, -1, 1);
                        AddPlayerShot(playerX + 2, playerY + 7, 0, -1, 1);
                        canFire = 0;
                        hasFired = 1;
                        StartSound(0);
                    }
                    break;
                case 4:
                    if (shotLimit * 3 >= playerShotCount) {
                        AddPlayerShot(playerX + 1, playerY + 14, 0, -1, 8);
                        AddPlayerShot(playerX + 1, playerY + 3, 0, -1, 1);
                        AddPlayerShot(playerX, playerY + 14, 0, -1, 2);
                        canFire = 0;
                        hasFired = 1;
                        StartSound(1);
                    }
                    break;
                case 5:
                    if (shotLimit * 4 >= playerShotCount) {
                        AddPlayerShot(playerX + 1, playerY + 14, 0, -1, 8);
                        AddPlayerShot(playerX + 1, playerY + 3, 0, -1, 1);
                        AddPlayerShot(playerX, playerY + 14, 0, -1, 2);
                        AddPlayerShot(playerX + 1, playerY + 1, 0, -1, 5);
                        canFire = 0;
                        hasFired = 1;
                        StartSound(1);
                    }
                    break;
                case 6:
                    if (shotLimit * 6 >= playerShotCount) {
                        AddPlayerShot(playerX + 1, playerY + 14, 0, -1, 8);
                        AddPlayerShot(playerX + 1, playerY + 3, 0, -1, 1);
                        AddPlayerShot(playerX, playerY + 14, 0, -1, 2);
                        AddPlayerShot(playerX + 1, playerY + 1, 0, -1, 5);
                        AddPlayerShot(playerX, playerY + 8, 0, -1, 7);
                        AddPlayerShot(playerX + 1, playerY + 8, 0, -1, 3);
                        canFire = 0;
                        hasFired = 1;
                        StartSound(1);
                    }
                    break;
                }
            }
        }
    }

    if (isFlyingIn == 1) {
        isMapCollisionOff = 1;
        if (playerY > 144) {
            playerY -= 2;
        } else {
            invulnerableTime = 1;
            if (powerLevel == 0) powerLevel = 1;
            isFlyingIn = 0;
        }
    }

    switch (powerLevel) {
    case 0:
        isPlayerControlOn = 1;
        if (deathState == 0) {
            isFlyingIn = 1;
            isMapCollisionOff = 1;
            invulnerableTime++;
        }
        break;
    case 1:
        if (invulnerableTime == 0 && isPlayerHit == 1) {
            deathState = 2;
            powerLevel--;
            SetPowerLevel(powerLevel);
        }
        if (invulnerableTime > 0) {
            isPlayerHit = 0;
            invulnerableTime++;
            if (invulnerableTime > invulnerableDuration) {
                invulnerableTime = 0;
                isMapCollisionOff = 0;
            }
        } else {
            isMapCollisionOff = 0;
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        if (invulnerableTime == 0 && isPlayerHit == 1) {
            powerLevel = 1;
            SetPowerLevel(powerLevel);
            invulnerableTime = 1;
            NewExplosion(playerX, playerY, 2);
            NewExplosion(playerX + 2, playerY, 2);
            StartSound(30);
        }
        if (invulnerableTime > 0) {
            isPlayerHit = 0;
            invulnerableTime++;
            if (invulnerableTime > invulnerableDuration) invulnerableTime = 0;
        } else {
            isMapCollisionOff = 0;
        }
        break;
    case 20:
        isLevelComplete = 1;
        invulnerableTime = 0;
        isMapCollisionOff = 1;
        isPlayerControlOn = 0;
        if (playerY < 32) isLevelEnding = 1;
        if (playerX < 16) {
            playerX++;
            playerBankFrame = 4;
        }
        if (playerX > 16) {
            playerX--;
            playerBankFrame = 2;
        }
        if (playerY > 0) {
            playerY -= 6;
        } else {
            powerLevel = 0;
        }
        break;
    }

    if (isBossDefeated == 1) {
        isLevelComplete = 1;
        invulnerableTime = 1;
        isMapCollisionOff = 1;
        isPlayerControlOn = 0;
        if (playerY < 32) isLevelEnding = 1;
        if (playerX < 16) {
            playerX++;
            playerBankFrame = 4;
        }
        if (playerX > 16) {
            playerX--;
            playerBankFrame = 2;
        }
        if (playerY > 0) playerY -= 6;
    }
}

/* 080B6: set the weapon power level; 0 = lost (also drops the option) */
void SetPowerLevel(int16 level)
{
    playerWidth = 2;
    playerHeight = 23;
    unusedPlayerBoxX = 0;
    unusedPlayerBoxY = 0;

    if (level == 0) {
        SetOption(0);
        specialWeaponTimer = 0;
        SetDrawPage(!drawPageNumber);
        DrawActorTile(6, 36, 80);
        SetDrawPage(!drawPageNumber);
        DrawActorTile(6, 36, 80);
    }

    if (powerLevel > 0) {
        SetDrawPage(!drawPageNumber);
        DrawActorTile(powerLevel + 5, 36, 80);
        SetDrawPage(!drawPageNumber);
        DrawActorTile(powerLevel + 5, 36, 80);
    }

    switch (level) {
    case 1:
        maxPlayerShots = shotLimit;
        break;
    case 2:
        maxPlayerShots = shotLimit * 2;
        break;
    case 3:
    case 4:
        maxPlayerShots = shotLimit * 3;
        break;
    case 5:
        maxPlayerShots = shotLimit * 4;
        break;
    case 6:
        maxPlayerShots = shotLimit * 6;
        break;
    }
}

/* 081CE: set the player's option (helper ships) kind 0..3 */
void SetOption(int16 kind)
{
    switch (kind) {
    case 0:
        optionType = 0;
        break;
    case 1:
        optionType = 1;
        optionX[0] = playerX - 1;
        optionY[0] = playerY + 4;
        optionHP[0] = optionStartHP;
        optionX[1] = playerX + 3;
        optionY[1] = playerY + 4;
        optionHP[1] = optionStartHP;
        break;
    case 2:
        optionType = 2;
        optionTimer = optionDuration2;
        optionX[0] = -1;
        optionY[0] = -2;
        optionHP[0] = 1;
        optionPathPos[0] = 0;
        optionX[1] = 4;
        optionY[1] = 10;
        optionHP[1] = 1;
        optionPathPos[1] = 7;
        break;
    case 3:
        optionType = 3;
        optionTimer = optionDuration3;
        optionX[0] = playerX - 1;
        optionY[0] = playerY - 4;
        optionHP[0] = 1;
        break;
    }

    if (optionType > 0) {
        SetDrawPage(!drawPageNumber);
        DrawActorTile(optionType + 12, 36, 96);
        SetDrawPage(!drawPageNumber);
        DrawActorTile(optionType + 12, 36, 96);
    } else {
        SetDrawPage(!drawPageNumber);
        DrawActorTile(19, 36, 96);
        SetDrawPage(!drawPageNumber);
        DrawActorTile(19, 36, 96);
    }
}

/* 0831C: draw the player ship, its exhaust, and the options */
int16 DrawPlayer(void)
{
    register int16 i = 0;
    byte visible = 1;
    byte frame = 0;

    if (deathState != 0) return 0;
    SDL_ONLY(SceneObject(SCENE_PLAYER, 0, playerX, playerY);)

    if (deathState == 0) {
        if (isPlayerHidden == 0 && invulnerableTime == 0) {
            DrawActorTile(playerBankFrame, playerX, playerY);
            DrawActorTile(playerBankFrame + 1, playerX + 2, playerY);
            DrawActorTile(playerBankFrame + 20, playerX, playerY + 16);
            DrawActorTile(playerBankFrame + 21, playerX + 2, playerY + 16);
        }
        if (isPlayerHidden == 0 && invulnerableTime % 2 != 0) {
            DrawActorTile(playerBankFrame, playerX, playerY);
            DrawActorTile(playerBankFrame + 1, playerX + 2, playerY);
            DrawActorTile(playerBankFrame + 20, playerX, playerY + 16);
            DrawActorTile(playerBankFrame + 21, playerX + 2, playerY + 16);
        }
        if (isPlayerHidden == 0 && invulnerableTime % 2 == 0) {
            DrawActorTileIntensity(playerBankFrame, playerX, playerY);
            DrawActorTileIntensity(playerBankFrame + 1, playerX + 2, playerY);
            DrawActorTileIntensity(playerBankFrame + 20, playerX, playerY + 16);
            DrawActorTileIntensity(playerBankFrame + 21, playerX + 2, playerY + 16);
        }

        /* exhaust */
        if (isBossDefeated == 1 || speedUpTimer != 0 || frontScrollSpeed > 2) {
            DrawSprite(drawPageNumber + 812, playerX, playerY + 25);
            if (!SB_IsVocPlaying()) StartSound(24);
        } else if (isNorthKeyDown == 1 || cmdNorth == 1) {
            DrawSprite(40, playerX, playerY + 25);
        } else if (isSouthKeyDown == 1 || cmdSouth == 1) {
            DrawSprite(41, playerX, playerY + 25);
        } else if (scrollStopTimer == 0) {
            DrawSprite(drawPageNumber + 40, playerX, playerY + 25);
        }
    }

    SDL_ONLY(SceneObject(SCENE_SHIELD, 0, playerX, playerY);)
    switch (optionType) {
    case 1:
        optionX[0] = playerX - 1;
        optionY[0] = playerY + 4;
        optionX[1] = playerX + 3;
        optionY[1] = playerY + 4;

        if (optionHP[0] < 1 && optionHP[1] < 1) SetOption(0);

        if (optionHP[0] > 1) DrawActorTile(49, optionX[0] - 1, optionY[0]);
        if (optionHP[0] == 1 && drawPageNumber == 0) DrawActorTile(49, optionX[0] - 1, optionY[0]);
        if (optionHP[1] > 1) DrawActorTile(50, optionX[1], optionY[1]);
        if (optionHP[1] == 1 && drawPageNumber == 0) DrawActorTile(50, optionX[1], optionY[1]);
        break;

    case 2:
        optionTimer--;
        if (optionTimer < 1) SetOption(0);

        for (i = 0; i < 2; i++) {
            SDL_ONLY(SceneObject(SCENE_SHIELD, i + 1, playerX, playerY);)
            switch (optionPath[optionPathPos[i]]) {
            case 1:
                optionY[i] -= 6;
                frame = 0;
                break;
            case 2:
                optionX[i]++;
                optionY[i] -= 6;
                frame = 1;
                break;
            case 3:
                optionX[i]++;
                frame = 2;
                break;
            case 4:
                optionX[i]++;
                optionY[i] += 6;
                frame = 3;
                break;
            case 5:
                optionY[i] += 6;
                frame = 4;
                break;
            case 6:
                optionX[i]--;
                optionY[i] += 6;
                frame = 5;
                break;
            case 7:
                optionX[i]--;
                frame = 6;
                break;
            case 8:
                optionX[i]--;
                optionY[i] -= 6;
                frame = 7;
                break;
            }

            if (optionTimer < 50) visible = drawPageNumber + i;

            if (visible == 1) {
                DrawSprite(frame + 160, optionX[i] + playerX - 1, optionY[i] + playerY);
            }

            optionPathPos[i]++;
            if (optionPath[optionPathPos[i]] == 0) optionPathPos[i] = 0;
        }
        break;

    case 3:
        optionTimer--;
        optionX[0] = playerX - 1;
        optionY[0] = playerY - 4;

        if (optionTimer < 1) SetOption(0);

        if (optionTimer > 50 || drawPageNumber == 0) {
            DrawSpriteBlock(51, optionX[0], optionY[0], 3, 1);
            DrawSpriteBlock(54, optionX[0], optionY[0] + 16, 3, 1);
        }
        break;
    }
}

/* 087CE [sub_087ce, high]: a power-up capsule; shoot it open (g_6B1D 1) then
   collect it */
void UpdatePowerUp(int16 actor)
{
    register int16 hits;

    DrawSprite2(actorTile[actor] + actorTimer[actor], actorX[actor], actorY[actor]);

    if (actorDeathState[actor] == 0 && actorHeight[actor] == 1) {
        DrawSprite2(actorTile2[actor] + actorTimer[actor], actorX[actor], actorY[actor]);

        hits = CountHitsByPlayerShots(actorX[actor], actorY[actor], 1, 16);
        if (hits != 0) {
            actorHP[actor] = actorHP[actor] - hits;
            if (actorHP[actor] <= 0) {
                actorDeathState[actor] = 1;
                NewExplosion(actorX[actor], actorY[actor], 12);
            } else {
                StartSound(18);
            }
        }
    }

    if ((actorDeathState[actor] == 1 || actorHeight[actor] == 0) && actorHeight[actor] != 20 &&
        IsTouching(actorX[actor], actorY[actor], 1, 16, playerX, playerY, playerWidth, playerHeight, 1)) {
        if (actorVariant[actor] != 2) {
            actorClass[actor] = 0;
        } else {
            actorHeight[actor] = 20;
            actorTimer[actor] = 0;
            actorTile[actor] = 16;
        }

        kills++;

        switch (actorVariant[actor]) {
        case 1:
            if (maxShotLimit > shotLimit) {
                shotLimit++;
                SetPowerLevel(powerLevel);
                DrawLivesBombsPower();
            }
            break;
        case 2:
            lives++;
            DrawLivesBombsPower();
            break;
        case 3:
            if (scrollStopTimer == 0) {
                savedBackScrollSpeed = backScrollSpeed;
                savedFrontScrollSpeed = frontScrollSpeed;
            }
            scrollStopTimer = actorRate[actor];
            NewActor(0, 0, 30, 38, 5, 10, 860, 0, 11, 100, 1, 1, 1, 0);
            break;
        case 4:
            speedUpTimer = actorRate[actor];
            break;
        case 5:
            rapidFireTimer = actorRate[actor];
            break;
        case 6:
            bombs++;
            DrawLivesBombsPower();
            break;
        }

        if (actorVariant[actor] != 2) {
            StartSound(10);
        } else {
            StartSound(11);
        }
    }

    if (!IsOnScreen(actorX[actor], actorY[actor])) actorClass[actor] = 0;

    if (actorHeight[actor] != 20) {
        actorTimer[actor]++;
        actorY[actor] += 2;
    } else {
        actorY[actor] -= 2;
    }

    if (actorTimer[actor] > 7) actorTimer[actor] = 0;
}
