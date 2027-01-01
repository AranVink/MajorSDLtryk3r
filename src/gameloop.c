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
GAME LOOP

The level intro, cheats, and the game loop.

Included by unit1.c (module 1135); see there.
*/

#ifdef TRACE
void TraceFrame(void);
void TraceRun(void);
void TraceQuickSave(void);
#endif
#ifdef PLATFORM_SDL
byte isQuickLoadChosen = 0;
#endif

/* 0B59A: "Good luck, Major Stryker." */
void ShowLevelIntro(void)
{
    register int16 i = 0;

    outport(0x3ce, 0x105);
    DrawStatusIcon(13, 1, 13, 1);
    DrawStatusLine("              Good luck, Major Stryker.", 2);
    i = 15;
    while (i != 0) {
        i--;
        while (gameTickCount < 11)
            IDLE();  /* VOID */
        gameTickCount = 0;
        ToggleDrawPage();
    }
    ClearStatusLine();
    DrawStatusIcon(9, 1, 11, 1);
    gameTickCount = 15;
    outport(0x3ce, 5);
}

/* 0B61A [sub_0b61a, medium]: redraw the playfield backdrop band (animated by
   page) */
void FillPlayfieldWithTiles(void)
{
    register int16 x = 0;
    int16 row = x;
    register int16 n = x;

    n = drawPageNumber;
    SDL_ONLY(SceneShutters(drawPageNumber, n);)
    for (row = 1; row < 11; row++) {
        for (x = 2; x < 34; x += 2) {
            DrawSolidTile((n % 3) * 32 + 0x4ea0, row * 640 + x);
            n++;
        }
    }
    DrawStatusIcon(9, 1, 11, 1);
}

/* 0B687: Backspace+H+S toggles cheat mode; then Tab+I (invincible),
   Tab+O (option power), Tab+S (shield), Tab+R (rapid fire) */
void ToggleCheats(void)
{
    if (isCheatAllowed != 0 && isShareware == 0) {
        if (isKeyBackspace && isKeyH && isKeyS && !isKeyA && !isKeyD2 && !isKeyG2 && !isKeyJ) {
            isCheatModeOn = !isCheatModeOn;
            if (isCheatModeOn == 0) ShowPlayfieldMessage(" CHEAT MODE OFF ", 10);
            if (isCheatModeOn == 1) ShowPlayfieldMessage(" CHEAT MODE ON  ", 0);
            SelectActivePage(drawPageNumber);
            WaitSpinner(2, 233, 105);
            while (lastScancode & 0x80) {
                gameTickCount = 15;
                IDLE();
            }
            lastScancode = 0;
        }
        if (isCheatModeOn && isKeyTab) {
            if (lastScancode == 0x17 && cheatCodeStep == 10 && cheatCode2Step == 4) {
                isInvincible = !isInvincible;
                if (isInvincible == 0) ShowPlayfieldMessage(" INVINCIBLE OFF ", 10);
                if (isInvincible == 1) ShowPlayfieldMessage(" INVINCIBLE ON  ", 0);
                SelectActivePage(drawPageNumber);
                WaitSpinner(2, 233, 105);
            }
            if (lastScancode == 0x18 && powerLevel > 0) {
                powerLevel++;
                if (powerLevel > 6) powerLevel = 1;
                ShowPlayfieldMessage("    OPTION      ", 0);
                DrawActorTile(powerLevel + 5, 24, 90);
                SetPowerLevel(powerLevel);
                SelectActivePage(drawPageNumber);
                WaitSpinner(2, 233, 105);
            }
            if (lastScancode == 0x1f && powerLevel > 0) {
                optionType++;
                if (optionType > 3) optionType = 0;
                ShowPlayfieldMessage("    SHIELD      ", 0);
                if (optionType != 0) DrawActorTile(optionType + 12, 24, 90);
                SetOption(optionType);
                SelectActivePage(drawPageNumber);
                while (!(lastScancode & 0x80))
                    IDLE();  /* VOID */
                while (lastScancode & 0x80)
                    IDLE();  /* VOID */
            }
            if (lastScancode == 0x13) {
                if (rapidFire == 10) {
                    rapidFire = 0;
                    rapidFireTimer = 0;
                } else {
                    rapidFire = 10;
                }
                if (rapidFire == 0) ShowPlayfieldMessage(" RAPID FIRE OFF ", 10);
                if (rapidFire == 10) ShowPlayfieldMessage(" RAPID FIRE ON  ", 0);
                SelectActivePage(drawPageNumber);
                WaitSpinner(2, 233, 105);
            }
        }
    }
}

/* 0B91A: the game: per level setup, then the per-frame loop */
void GameLoop(void)
{
    register int16 i;
    register int16 j = 11;

top:
#ifdef PLATFORM_SDL
    QuickReset();
    if (isQuickLoadChosen) {            /* in the main menu */
        isQuickLoadChosen = 0;
        if (QuickLoad()) goto frames;
    }
#endif
    if (restoreSlot != 20) LoadGameState(restoreSlot);
    isInLevel = 1;
    if (isNewGame == 1) {
        InitializeNewGame();
        isNewGame = 0;
    }

level:
    if (isGameOver == 0) {
        savedPowerLevel = powerLevel;
        savedLives = lives;
        savedOptionType = optionType;
        savedShotLimit = shotLimit;
        savedBombs = bombs;
        savedLevelNum = levelNum;
        savedGameEnemyTotal = gameEnemyTotal;
        savedGameKills = gameKills;
        savedGameMenTotal = gameMenTotal;
        savedGameMenSaved = gameMenSaved;
        savedScore = score;
    } else {
        powerLevel = savedPowerLevel;
        lives = savedLives;
        optionType = savedOptionType;
        shotLimit = savedShotLimit;
        bombs = savedBombs;
        levelNum = savedLevelNum;
        gameEnemyTotal = savedGameEnemyTotal;
        gameKills = savedGameKills;
        gameMenTotal = savedGameMenTotal;
        gameMenSaved = savedGameMenSaved;
        score = savedScore;
    }
    InitializeLevelState();
    SetDrawPage(drawPageNumber);
    SelectActivePage(drawPageNumber);
    ShowMissionBriefing();
    StartMusic("seg3.imf");
    gameTickCount = 0;
    unusedDrawPage = drawPageNumber;
    LoadFullscreenImage("goodluck.dr1");
    RevealFullscreenImage(4);
    RevealFullscreenImage(2);
    RevealFullscreenImage(1);
    InitializeLevel(levelFileNames[levelNum]);
    SetLevelFlags();
    FillDrawPage(0, 11);
    FlashInGameScreen();
    if (isLevelComplete == 1) {
        ShowPlayfieldMessage(" SAVE GAME Y/N? ", 0);
        SelectActivePage(drawPageNumber);
        if (musicEnabled) StopAdLibPlayback();
        cmdBomb = 0;
        while (lastScancode != SCANCODE_Y && lastScancode != SCANCODE_N && !cmdBomb) {
            WaitSpinner(2, 228, 105);
        }
        if (lastScancode == SCANCODE_Y) {
            PromptSaveGame();
            FlashInGameScreen();
        }
        lastScancode = 0;
        isBombKeyDown = 0;
        cmdBomb = 0;
    }
    isLevelComplete = 0;
    SetDrawPage(!drawPageNumber);
    FillPlayfieldWithTiles();
    SetDrawPage(!drawPageNumber);
    FillPlayfieldWithTiles();
    StartMusic(levelMusicName);
    if (musicEnabled) StartAdLibPlayback();
    ShowLevelStartMessage();
    if (statusIconKind == 20) ShowLevelIntro();

#ifdef PLATFORM_SDL
frames:
#endif
    while (levelExitState != 1000 && restoreSlot == 20 && isGameOver == 0) {
#ifdef PLATFORM_SDL
#ifdef TRACE
        TraceQuickSave();
#endif
        QuickUpdate();
#endif
        frameMod13++;
        if (frameMod13 > 12) {
            frameMod13 = 0;
            slowFrameCount++;
        }
        frameMod6++;
        if (frameMod6 > 5) frameMod6 = 0;
        if (isFlipAfterWait == 0) {
            SelectDrawPage(drawPageNumber = !drawPageNumber);
            SelectActivePage(!drawPageNumber);
        }
        SetPaletteRegister(13, paletteCycleColors[paletteCycleIndex]);
        paletteCycleIndex++;
        if (paletteCycleIndex > 15) paletteCycleIndex = 0;
        frameCount++;
        if (frameCount >= 10000) frameCount = 100;
        specialWeaponTimer++;
        if (specialWeaponTimer > specialWeaponInterval) {
            FireSpecialWeapon(31, 160, powerLevel);
            specialWeaponTimer = 0;
        }
        j = frameDelay;
        if (isFlipAfterWait == 1) {
            SelectDrawPage(drawPageNumber = !drawPageNumber);
            SelectActivePage(!drawPageNumber);
        }
        SDL_ONLY(SceneShow();)
#ifdef TRACE
        TraceFrame();
#endif
        SDL_ONLY(QuickAllow(1);)
        while (gameTickCount < frameDelay)
            IDLE();  /* VOID */
        SDL_ONLY(QuickAllow(0);)
        frameDelay = j;
        gameTickCount = 0;
        j = 1;
        drawPageOffset = !drawPageNumber << 13;
        SDL_ONLY(SceneBegin();)
        SDL_ONLY(SceneSuspend();)
        DrawBackdropTopRow();
        SDL_ONLY(SceneLayer(SCENE_BACKDROP);)
        SDL_ONLY(SceneSuspend();)
        DrawMapRegion();
        SDL_ONLY(SceneLayer(SCENE_BACK);)
        if (isLightningLevel != 0) {
            if (lightningTimer1 <= 0 && isLightning1On != 0) {
                FillPlayfield(0, 2, 16, 15);
                StartSound(26);
            }
            if (lightningTimer2 <= 0 && isLightning2On != 0) {
                FillPlayfield(0xff, 2, 16, 15);
                StartSound(26);
            }
        }
        if (isSpawningOff == 0) SpawnQueuedActorsB();
        UpdateBackLayerActors();
        UpdateCarrierActors();
        SDL_ONLY(SceneSuspend();)
        DrawFrontLayer();
        SDL_ONLY(SceneLayer(SCENE_FRONT);)
        if (isSpawningOff == 0) SpawnQueuedActorsA();
        DrawSceneryObjects();
        UpdateGroundActors();
        UpdateTurrets();
        UpdateLowAirActors();
        UpdateAirActors();
        UpdateMiniBoss();
        UpdateSpecialWeapons();
        if (isPaletteFlashPending == 1) {
            bombFlashState = 2;
            isPaletteFlashPending = 0;
            for (i = 0; i < 16; i++) SetPaletteRegister(i, flashPalette[i]);
            for (i = 0; i < 16; i++) SetPaletteRegister(i, levelPalette[i]);
        }
        UpdatePlayer();
        UpdatePlayerShots();
        DrawPlayer();
        UpdateOverlayActors();
        UpdateExplosions();
        UpdateEnemyBullets();
        SDL_ONLY(SceneObjectsDone();)
        if (rapidFireTimer != 0 && rapidFire < 2) {
            rapidFire = 1;
            rapidFireTimer--;
            if (rapidFireTimer == 1) {
                rapidFireTimer = 0;
                rapidFire = 0;
            }
        }
        if (isLightningLevel != 0) {
            if (lightningTimer1 <= 0 && isLightning1On != 0) {
                FillPlayfield(0xff, 2, 16, 8);
                StartSound(26);
                lightningTimer1 = rand() % 50;
            }
            if (lightningTimer2 <= 0 && isLightning2On != 0) {
                lightningTimer2 = rand() % 50;
            }
            if (isLightning1On != 0) lightningTimer1--;
            if (isLightning2On != 0) lightningTimer2--;
        }
        ShowGameOver();
        if (frameCount < 10) {
            if (frameCount < 2) {
                FillPlayfieldPattern(0, 0, 2, 16, 15);
            } else if (frameCount < 4) {
                FillPlayfieldPattern(0, 0xff, 2, 16, 8);
            } else if (frameCount < 6) {
                FillPlayfieldPattern(0xff, 0, 2, 16, 4);
            } else if (frameCount < 8) {
                FillPlayfieldPattern(0xaa, 0x55, 2, 16, 2);
            }
        }
        if (isLevelEnding == 1) {
            exitFadeStep++;
            if (exitFadeStep < 2) {
                FillPlayfieldPattern(0, 0xff, 2, 16, 0);
            } else if (exitFadeStep < 4) {
                FillPlayfieldPattern(0xff, 0, 2, 16, 1);
            } else if (exitFadeStep < 6) {
                FillPlayfieldPattern(0x55, 0xaa, 2, 16, 3);
            } else if (exitFadeStep < 8) {
                FillPlayfieldPattern(0xaa, 0x55, 2, 16, 7);
            } else if (exitFadeStep >= 8) {
                FillPlayfieldPattern(0, 0, 2, 16, 15);
                levelExitState = 1000;
            }
        }
        DrawPlayfieldBorder();
        if (isLevelReloadPending == 1) {
            FillPlayfieldWithTiles();
            isLevelReloadPending = 0;
            TOGGLE_DRAW_PAGE();
            FillPlayfieldWithTiles();
            TOGGLE_DRAW_PAGE();
            InitializeLevelQuiet(levelFileNames[levelNum]);
            j = 0;
            while (j < 20) {
                j++;
                TOGGLE_DRAW_PAGE();
                WaitHard(11);
            }
        }
        if (demoState == 3 && frameCount == 500) isLevelEnding = 1;
        isFirePressed = 0;
        isBombPressed = 0;

        if (lastScancode < 0xff || demoState != 0) {
            if (isJoystickReady != 1 || lastScancode != 0) {
                if ((lastScancode >= SCANCODE_F1 && lastScancode <= SCANCODE_F10) ||
                    lastScancode == SCANCODE_F11 || lastScancode == SCANCODE_F12) {
                    ShowInGameMenu();
                }
                if ((lastScancode == SCANCODE_ESC || lastScancode == SCANCODE_Q) &&
                    demoState != 2 && exitFadeStep == 0) {
                    SDL_ONLY(QuickEndMessage();)
                    ShowPlayfieldMessage(" QUIT GAME Y/N? ", 10);
                    SelectActivePage(drawPageNumber);
                    outport(0x3ce, 0x105);
                    DrawStatusIcon(13, 1, 13, 1);
                    outport(0x3ce, 5);
                    if (statusIconKind == 20) {
                        DrawTextLine("Stryker, don't quit now! ", 15, 192, 2, 0);
                    } else {
                        DrawTextLine("Are you afraid Stryker!? ", 15, 192, 4, 0);
                    }
                    WaitSpinner(2, 39, 192);
                    if (lastScancode == SCANCODE_Y) {
                        isLevelEnding = 1;
                        lastScancode = 0;
                        if (demoState == 1) lastScancode = SCANCODE_ESC;
                    } else {
                        lastScancode = 0;
                    }
                    ClearStatusLine();
                    DrawStatusIcon(9, 1, 11, 1);
                    isBombKeyDown = 0;
                }
                if (demoState == 2 && isDemoInterrupted == 1) {
                    isLevelEnding = 1;
                    isDemoAborted = 1;
                    isDemoInterrupted = 0;
                }
                if (cheatCodeStep == 10 && isCheatAllowed != 0 && isKeyTab != 0 && lastScancode == SCANCODE_E) {
                    isBossDefeated = 1;
                    SelectActivePage(drawPageNumber);
                    while (isKeyTab != 0)
                        IDLE();  /* VOID */
                }
                if (isKeyTab == 0 && lastScancode == SCANCODE_P) {
                    SDL_ONLY(QuickEndMessage();)
                    SelectActivePage(drawPageNumber);
                    outport(0x3ce, 0x105);
                    DrawStatusIcon(13, 1, 13, 1);
                    outport(0x3ce, 5);
                    if (statusIconKind == 20) {
                        DrawStatusLine("                 Come on! Let's Get'em!", 2);
                    } else {
                        DrawStatusLine("                 Taking a break, Harry?", 4);
                    }
                    DrawTextLine("PAUSE", 2, 192, 13, 0);
                    WaitSpinner(2, 39, 192);
                    ClearStatusLine();
                    DrawStatusIcon(9, 1, 11, 1);
                    gameTickCount = 0;
                    lastScancode = 0;
                    isBombKeyDown = 0;
                }
                ToggleCheats();
                if (lastScancode == SCANCODE_S && isKeyTab == 0 && isKeyBackspace == 0) {
                    isSoundOn = !isSoundOn;
                    if (isSoundOn == 1) ShowPlayfieldMessage("    SOUND ON    ", 0);
                    if (isSoundOn == 0) ShowPlayfieldMessage("    SOUND OFF   ", 10);
                    SelectActivePage(drawPageNumber);
                    WaitSpinner(2, 233, 105);
                    lastScancode = 0;
                    isBombKeyDown = 0;
                }
                if (lastScancode == SCANCODE_M) {
                    musicEnabled = !musicEnabled;
                    if (!AdLibPresent) {
                        ShowPlayfieldMessage("                ", 0);
                        DrawTextLine("   ADLIB sound card not found   ", 2, 89, 12, 0);
                        DrawTextLine(" 10 High Quality Songs not used ", 2, 97, 12, 0);
                    } else {
                        if (musicEnabled == 1) {
                            ShowPlayfieldMessage("    MUSIC ON    ", 0);
                            StartAdLibPlayback();
                            StartMusic(levelMusicName);
                        }
                        if (musicEnabled == 0) {
                            StopAdLibPlayback();
                            ShowPlayfieldMessage("    MUSIC OFF   ", 10);
                        }
                    }
                    SelectActivePage(drawPageNumber);
                    WaitSpinner(2, 233, 105);
                    lastScancode = 0;
                    isBombKeyDown = 0;
                }
            }
            ReadJoystickCommands();
            if (demoState == 2) {
                if (frameCount >= 400) frameCount = 100;
                DrawDemoBanner();
                if (demoInputPos >= 998) levelExitState = 1000;
                isNorthKeyDown = 0;
                isSouthKeyDown = 0;
                isWestKeyDown = 0;
                isEastKeyDown = 0;
                isFireKeyDown = 0;
                isFirePressed = 0;
                isBombKeyDown = 0;
                isBombPressed = 0;
                if ((demoInputBits = demoInput[demoInputPos]) & 0x01) isNorthKeyDown = 1;
                if (demoInputBits & 0x02) isSouthKeyDown = 1;
                if (demoInputBits & 0x04) isWestKeyDown = 1;
                if (demoInputBits & 0x08) isEastKeyDown = 1;
                if (demoInputBits & 0x10) {
                    isFireKeyDown = 1;
                    isFirePressed = 1;
                }
                if (demoInputBits & 0x20) isBombKeyDown = 1;
                if (demoInputBits & 0x80) isLevelEnding = 1;
                demoHoldCount--;
                if (demoHoldCount < 0) {
                    demoInputPos += 2;
                    demoHoldCount = demoInput[demoInputPos + 1];
                }
            }
            if (demoState != 0 && playerY <= playerMaxY && powerLevel > 0) {
                if (demoInputBits & 0x01) {
                    playerY -= playerSpeedY;
                    if (playerY < playerMinY) playerY = playerMinY;
                }
                if (demoInputBits & 0x02) {
                    playerY += playerSpeedY;
                    if (playerY > playerMaxY) playerY = playerMaxY;
                }
                if (demoInputBits & 0x04) {
                    playerX -= playerSpeedX;
                    if (playerX < playerMinX) playerX = playerMinX;
                }
                if (demoInputBits & 0x08) {
                    playerX += playerSpeedX;
                    if (playerX > playerMaxX) playerX = playerMaxX;
                }
                if (demoInputBits & 0x10) isFirePressed = 1;
            }
            if (isPlayerControlOn != 0 && demoState == 0) {
                prevPlayerX = playerX;
                prevPlayerY = playerY;
                if (powerLevel > 0) {
                    if (isNorthKeyDown == 1 || cmdNorth == 1) {
                        playerY -= playerSpeedY;
                        if (IsPlayerHittingMap(playerX, playerY + 4) == 1 ||
                            IsPlayerHittingMap(playerX + 2, playerY + 4) == 1) {
                            playerY += playerSpeedY;
                        }
                        if (playerY < playerMinY) playerY = playerMinY;
                    }
                    if (isSouthKeyDown == 1 || cmdSouth == 1) {
                        playerY += playerSpeedY;
                        if (IsPlayerHittingMap(playerX, playerY + 20) == 1 ||
                            IsPlayerHittingMap(playerX + 2, playerY + 20) == 1) {
                            playerY -= playerSpeedY;
                        }
                        if (playerY > playerMaxY) playerY = playerMaxY;
                    }
                }
                if (isWestKeyDown == 1 || cmdWest == 1) {
                    playerX -= playerSpeedX;
                    if (IsPlayerHittingMap(playerX, playerY + 4) == 1 ||
                        IsPlayerHittingMap(playerX, playerY + 20) == 1) {
                        playerX += playerSpeedX;
                    }
                    if (playerX < playerMinX) playerX = playerMinX;
                }
                if (isEastKeyDown == 1 || cmdEast == 1) {
                    playerX += playerSpeedX;
                    if (IsPlayerHittingMap(playerX + 2, playerY + 4) == 1 ||
                        IsPlayerHittingMap(playerX + 2, playerY + 20) == 1) {
                        playerX -= playerSpeedX;
                    }
                    if (playerX > playerMaxX) playerX = playerMaxX;
                }
                if (isFireKeyDown == 1 || cmdFire == 1) isFirePressed = 1;
                if (isBombKeyDown == 1 || cmdBomb == 1) isBombPressed = 1;
            }
        }

        if (bombFlashState == 1) {
            outport(0x3ce, 5);
            bombFlashState = 0;
            FillPlayfield(0xff, 2, 16, 15);
            outport(0x3ce, 0x105);
        }
        if (bombFlashState == 2) {
            outport(0x3ce, 5);
            lastScancode = 0;
            bombFlashState = 1;
            FillPlayfield(0xff, 2, 16, 8);
            StartSound(12);
            outport(0x3ce, 0x105);
        }
        if (bossLevelState == 1) {
            frontFineScroll += frontScrollSpeed * 40;
            if (frontFineScroll >= 640) {
                frontLayerRow -= mapWidth;
                frontFineScroll = frontFineScroll - 640;
            }
            if (drawPageNumber != 0) {
                frontScrollSpeed = 0;
            } else {
                frontScrollSpeed = 1;
            }
        }
        if (bossLevelState == 0) {
            frontFineScroll += frontScrollSpeed * 40;
            if (frontFineScroll >= 640) {
                frontLayerRow -= mapWidth;
                frontFineScroll = frontFineScroll - 640;
            }
        }
        backFineScroll += backScrollSpeed * 40;
        if (backFineScroll >= 640) {
            backLayerRow -= mapWidth;
            backFineScroll = backFineScroll - 640;
        }
        backdropScrollCount += backScrollSpeed;
        if (backdropScrollCount >= 32) {
            backdropScrollCount = 0;
            if (backdropTileOffset >= 0) {
                backdropFineScroll += 40;
                if (backdropFineScroll >= 640) {
                    backdropTileOffset -= 0x200;
                    backdropFineScroll = 0;
                }
            }
        }
        if (frontLayerRow < 0) {
            frontLayerRow = mapWidth * mapHeight - mapWidth * 9;
            frontLayerColumn += 52;
        }
        if (backLayerRow < 0) {
            backLayerRow = mapWidth * mapHeight - mapWidth * 9;
            backLayerColumn += 52;
        }
        if (frontLayerColumn >= 0xd0) {
            InitializeLevelState();
            InitializeLevel(levelFileNames[levelNum]);
        }
        if (frontLayerRow < frontLoopEndRow) {
            frontLayerColumn = 0;
            frontLayerRow = frontLoopStartRow;
        }
        if (backLayerRow < backLoopEndRow) {
            backLayerColumn = 32;
            backLayerRow = backLoopStartRow;
        }
        if (isMapCollisionOff == 0 && (IsPlayerHittingMap(playerX, playerY + 4) == 1 ||
                            IsPlayerHittingMap(playerX + 2, playerY + 4) == 1)) {
            playerY += frontScrollSpeed;
            if (playerY > playerMaxY && deathState == 0) deathState = 2;
        }
        if (cheatCodeStep == 10 && lastScancode == SCANCODE_C) {
            SelectActivePage(drawPageNumber);
            while (!(lastScancode & 0x80))
                IDLE();  /* VOID */
            while (lastScancode & 0x80)
                IDLE();  /* VOID */
            gameTickCount = 15;
        }
        if (cheatCodeStep == 10 && lastScancode == SCANCODE_BACKSPACE && isKeyTab != 0) {
            DrawLargeTextLine("  SLOW    LOCK  ", 2, 2, 0, 0);
            DrawLargeTextLine("  SLOW    LOCK  ", 2, 0, 15, 0);
            if (frontScrollSpeed == 2) {
                frontScrollSpeed = 16;
                backScrollSpeed = 8;
                isBackScrollHalved = 0;
                isSpawningOff = 1;
            } else {
                frontScrollSpeed = 2;
                backScrollSpeed = 1;
                isBackScrollHalved = 0;
                isSpawningOff = 0;
            }
            SelectActivePage(drawPageNumber);
            while (!(lastScancode & 0x80))
                IDLE();  /* VOID */
        }
        if (scrollStopTimer != 0) {
            frontScrollSpeed = 0;
            backScrollSpeed = 0;
            scrollStopTimer--;
            if (scrollStopTimer == 1) {
                scrollStopTimer = 0;
                frontScrollSpeed = savedFrontScrollSpeed;
                backScrollSpeed = savedBackScrollSpeed;
            }
        }
        if (speedUpTimer != 0) {
            playerSpeedX = 2;
            playerSpeedY = 8;
            speedUpTimer--;
            if (speedUpTimer == 1) {
                speedUpTimer = 0;
                playerSpeedX = 1;
                playerSpeedY = 4;
            }
        }
        if (isBackScrollHalved == 1) backScrollSpeed = !backScrollSpeed;
        if (isFirePressed == 1 && rapidFire == 0) {
            autofireCount++;
            if (autofireCount > 5) {
                canFire = 1;
                autofireCount = 0;
            }
        } else {
            autofireCount = 0;
        }
    }

    SDL_ONLY(SceneEnd();)
    if (isLevelRestart == 1 && demoState == 0) goto level;
    if (restoreSlot != 20 && demoState == 0) goto top;
    if (isLevelComplete == 1 && demoState == 0 && levelNum != 11 && levelNum != 23 && levelNum != 35) {
        StartMusic("score!.imf");
        ShowLevelComplete(1);
        levelNum++;
        goto level;
    }
    if (isGameOver == 1 && demoState == 0) {
        enemyTotal += abs(mapEnemyCount - enemyTotal);
        menTotal += abs(mapMenCount - menTotal);
        StartMusic("so_sad.imf");
        ShowLevelComplete(0);
        FillDrawPage(0, 11);
        SetDrawPage(!drawPageNumber);
        FillDrawPage(0, 0);
        CheckHighScoreAndShow();
    }
    if (isLevelComplete == 1 && demoState == 0 &&
        (levelNum == 11 || levelNum == 23 || levelNum == 35)) {
        StartMusic("supersnc.imf");
        FinishEpisode();
    }
    frameCount = 0;
    lastLevelPlayed = levelNum;
    isInLevel = 0;
    isLevelComplete = 0;
    if (demoState != 2) StartMusic("rockit.imf");
    isTitleLoopActive = 0;
}
