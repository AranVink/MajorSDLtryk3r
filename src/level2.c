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
GAME AND LEVEL STATE

Difficulty, new game, level start and restart state, and a few small helpers.

Included by unit1.c (module 1135); see there.
*/

/* 0A68E: difficulty-dependent tuning */
void SetDifficultyValues(void)
{
    if (difficulty == 1) {
        invulnerableDuration = 80;
        startShotLimit = 4;
        specialWeaponInterval = 300;
        startBombs = 5;
        optionStartHP = 11;
        optionDuration2 = 700;
        optionDuration3 = 400;
    }
    if (difficulty == 2) {
        invulnerableDuration = 60;
        startShotLimit = 3;
        specialWeaponInterval = 400;
        startBombs = 4;
        optionStartHP = 8;
        optionDuration2 = 600;
        optionDuration3 = 300;
    }
    if (difficulty == 3) {
        invulnerableDuration = 40;
        startShotLimit = 2;
        specialWeaponInterval = 500;
        startBombs = 3;
        optionStartHP = 5;
        optionDuration2 = 500;
        optionDuration3 = 200;
    }
}

/* 0A719: start-of-game state */
void InitializeNewGame(void)
{
    isMenuFromTitle = 1;
    statusIconKind = 20;
    isGameOver = 0;
    score = 0;
    gameEnemyTotal = 0;
    gameKills = 0;
    gameMenTotal = 0;
    gameMenSaved = 0;
    lives = startLives;
    powerLevel = 0;
    optionType = 0;
    SetDifficultyValues();
    if (difficulty == 1) lives = 4;
    if (difficulty == 2) lives = 3;
    if (difficulty == 3) lives = 2;
    shotLimit = startShotLimit;
    bombs = startBombs;
}

/* 0A799: start-of-level state */
void InitializeLevelState(void)
{
    register int16 i = 0;

    frameMod13 = i;
    slowFrameCount = i;
    statusIconKind = 20;
    frontLoopEndRow = 32;
    frontLoopStartRow = mapWidth * mapHeight - mapWidth * 12;
    backLoopEndRow = 32;
    backLoopStartRow = mapWidth * mapHeight - mapWidth * 12;
    isGameOver = 0;
    enemyTotal = i;
    kills = i;
    menTotal = i;
    menSaved = i;
    mapMenCount = i;
    bonusPoints = 0;
    isLevelRestart = 0;
    isBossDefeated = 0;
    lightningTimer1 = 25;
    lightningTimer2 = 50;
    isLightning1On = 1;
    isLightning2On = 1;
    isPlayerControlOn = 1;
    isFlyingIn = 1;
    invulnerableTime = 1;
    isNorthKeyDown = 0;
    isSouthKeyDown = 0;
    isWestKeyDown = 0;
    isEastKeyDown = 0;
    isFireKeyDown = 0;
    isFirePressed = 0;
    isBombKeyDown = 0;
    isBombPressed = 0;
    cmdFire = 0;
    cmdBomb = 0;
    cmdNorth = 0;
    cmdSouth = 0;
    cmdWest = 0;
    cmdEast = 0;
    unused0108 = i;
    unused017a = i;
    titleIdleCount = i;
    frontFineScroll = i;
    backFineScroll = i;
    backdropFineScroll = i;
    backdropTileOffset = 0x1200;
    backdropScrollCount = i;
    backLayerColumn = i;
    backLayerRow = i;
    backScrollSpeed = 1;
    frontScrollSpeed = 2;
    canFire = i;
    canBomb = i;
    levelExitState = i;
    drawPageNumber = i;
    isHiScoreShown = 0;
    playerShotCount = i;
    scrollStopTimer = i;
    rapidFireTimer = i;
    speedUpTimer = i;
    isPaletteFlashPending = i;
    if (rapidFire != 10) rapidFire = i;
    playerSpeedX = 1;
    playerSpeedY = 4;
    playerX = 16;
    playerY = 169;
    invulnerableTime = 1;
    deathState = 0;
    isPlayerHit = 0;
    curtainKind = 0;
    curtainColor = 0;
    miniBossState = 0;
    playerWidth = 2;
    playerHeight = 23;
    unusedPlayerBoxX = 0;
    unusedPlayerBoxY = 0;
    isLevelEnding = 0;
    exitFadeStep = 0;
    unused0c58 = 0;
    mapWidth = 32;
    frontLayerColumn = 0;
    frontLayerRow = mapWidth * mapHeight - mapWidth * 12;
    backLayerColumn = 32;
    backLayerRow = mapWidth * mapHeight - mapWidth * 12;
    frameCount = 0;
    specialWeaponTimer = 0;
    numQueuedA = 0;
    for (i = 0; i < 450; i++) queuedA[i].type = 0;
    numQueuedB = 0;
    for (i = 0; i < 100; i++) queuedB[i].type = 0;
    numQueuedB = 1;
    queuedB[0].type = 1;
    queuedB[0].x = 0;
    queuedB[0].y = 0;
    for (i = 0; i < 50; i++) explosions[i].active = 0;
    for (i = 0; i < 2; i++) {
        specialWeaponState[i] = 0;
        specialWeaponKind[i] = 0;
    }
    for (i = 0; i < 35; i++) playerShots[i].active = 0;
    for (i = 0; i < 20; i++) enemyBullets[i].active = 0;
    unused06aa = 0;
    for (i = 0; i < 10; i++) turrets[i].active = 0;
    for (i = 0; i < 20; i++) sceneryKind[i] = 0;
    for (i = 0; i < 40; i++) actorClass[i] = 0;
}

/* 0AAC4 [sub_0aac4, high]: reset the level state for a restart after death */
void ResetLevelForRestart(void)
{
    register int16 i = 0;

    miniBossState = 0;
    rapidFireTimer = i;
    isPaletteFlashPending = i;
    if (rapidFire != 10) rapidFire = i;
    if (scrollStopTimer != 0) {
        frontScrollSpeed = savedFrontScrollSpeed;
        backScrollSpeed = savedBackScrollSpeed;
    }
    scrollStopTimer = 0;
    speedUpTimer = 0;
    playerSpeedX = 1;
    playerSpeedY = 4;
    numQueuedA = 0;
    for (i = 0; i < 450; i++) queuedA[i].type = 0;
    numQueuedB = 0;
    for (i = 0; i < 100; i++) queuedB[i].type = 0;
    numQueuedB = 1;
    queuedB[0].type = 1;
    queuedB[0].x = 0;
    queuedB[0].y = 0;
    for (i = 0; i < 50; i++) explosions[i].active = 0;
    for (i = 0; i < 2; i++) {
        specialWeaponState[i] = 0;
        specialWeaponKind[i] = 0;
    }
    for (i = 0; i < 35; i++) playerShots[i].active = 0;
    for (i = 0; i < 20; i++) enemyBullets[i].active = 0;
    unused06aa = 0;
    for (i = 0; i < 10; i++) turrets[i].active = 0;
    for (i = 0; i < 20; i++) sceneryKind[i] = 0;
    for (i = 0; i < 40; i++) actorClass[i] = 0;
}

/* 0AC39 [sub_0ac39, medium]: level flags from the level header word 4848 */
void SetLevelFlags(void)
{
    unusedLevelFlag = 0;
    isLightningLevel = 0;
    isLightning1On = 1;
    isLightning2On = 1;
    bossLevelState = 0;
    if (levelFlags & unusedLevelFlagBit) unusedLevelFlag = 1;
    if (levelFlags & lightningFlagBit) isLightningLevel = 1;
    if (levelFlags & bossLevelFlagBit) {
        bossLevelState = 1;
        frontScrollSpeed = 1;
        backScrollSpeed = 2;
    }
}

/* 0AC8D [sub_0ac8d, high]: debug: show free memory and scancodes until Esc */
void ShowDebugMemoryInfo(void)
{
    while (lastScancode != SCANCODE_ESC) {
        WaitForKeyOrButton2(5, 5);
        printf(FMT_DWORD_SP2, coreleft());
        printf("%x\n", lastScancode);
    }
    lastScancode = 0;
}

/* 0ACCF [sub_0accf, high]: call ToggleDrawPage */
void ToggleDrawPage2(void)
{
    ToggleDrawPage();
}

/* 0ACD4 [sub_0acd4, high]: empty */
void EmptyFunction(void)
{
}

/* 0ACD5 */
void WaitHard(int16 delay)
{
    gameTickCount = 0;

    while (gameTickCount < delay)
        IDLE();  /* VOID */

    gameTickCount = 0;
}
