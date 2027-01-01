/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * TRACE: compares the DOS and the Linux version. Only in builds with -DTRACE.
 *
 * The environment variable TRACE selects what to play, instead of the title loop:
 *   D1 .. D3    the four recorded demos of an episode
 *   Lnn-mm      levels nn to mm (0..35), invincible, with generated input
 * All waits pass at once. Every frame, the variables that changed are written to
 * TRACE.BIN as words: the count, then (variable number, value or checksum) pairs.
 * Every 16th frame also covers the spawn queues, the map and a video page. Both
 * versions must write the same file.
 */
#include "stryker.h"

#define MAX_VARS 340
#define MAX_FRAMES 4500

void GameLoop(void);
#ifdef PLATFORM_DOS
void LoadDemoData();
#endif

static FILE *traceFile;
static word lastValue[MAX_VARS];
static word changes[MAX_VARS * 2];
static word varCount, changeCount;
static word traceFrame;
static int16 isTraceRunning = 0;
static int16 isLevelTrace = 0;
static int16 quickState = 0;            /* TraceQuickSave(): 1 = saved, 2 = loaded */
static dword inputSeed;

/* What every IDLE() does: let any wait end, and press Enter. */
void TraceIdle(void)
{
    gameTickCount += 100;
    lastScancode = (lastScancode == 0x1c) ? 0x9c : 0x1c;
}

static void TraceValue(word value)
{
    if (value != lastValue[varCount]) {
        lastValue[varCount] = value;
        changes[changeCount++] = varCount;
        changes[changeCount++] = value;
    }
    varCount++;
}

static void TraceBytes(byte far *p, word size)
{
    word sum = 0;

    if (size == 1) {
        sum = *p;
    } else if (size == 2) {
        sum = p[0] | (word)p[1] << 8;
    } else {
        while (size--) sum = (word)(sum * 31) + *p++;
    }
    TraceValue(sum);
}

static word PageSum(int16 plane, word base)
{
#ifdef PLATFORM_DOS
    byte far *video = (byte far *)0xa0000000L;
    word sum = 0;
    word i;

    outport(0x3ce, plane << 8 | 4);
    for (i = 0; i < 8000; i++) sum = sum * 3 + video[base + i];
    outport(0x3ce, 4);
    return sum;
#else
    word EgaPlaneSum(int plane, word base);

    return EgaPlaneSum(plane, base);
#endif
}

#define V(name) TraceBytes((byte far *)&name, sizeof(name))
#define A(name, count) TraceBytes((byte far *)name, (count) * sizeof(name[0]))

/* Called by GameLoop, once a frame, when a page has just been finished. */
void TraceFrame(void)
{
    int16 i;

    if (!isTraceRunning) return;
#ifdef PLATFORM_SDL
    /* Every nth frame: does the recorded scene look like the EGA's picture? */
    if (getenv("TRACE_SCENE") != NULL && traceFrame % atoi(getenv("TRACE_SCENE")) == 0) {
        i = SceneCompare();
        if (i != 0) printf("scene: level %d frame %d: %d pixels differ\n", levelNum, traceFrame, i);
    }
#endif
    lastScancode = 0;
    varCount = 0;
    changeCount = 0;
    V(drawPageNumber); V(drawPageOffset); V(levelNum); V(mapHeight); V(mapEnemyCount);
    V(levelFlags); V(levelHeaderByte2); A(tileAttributes, 500); V(episode); V(demoState);
    V(invulnerableTime); V(deathState); V(playerX); V(playerY); V(isCheatModeOn);
    V(mapMenCount); V(difficulty); V(bonusPoints); V(frontLayerColumn);
    V(turretWeaponKind); V(frontLoopEndRow); V(frontLoopStartRow); V(backLoopEndRow);
    V(backLoopStartRow); V(enemyTotal); V(menTotal); V(isBossDefeated);
    V(isBackScrollHalved); V(isLightning1On); V(isLightning2On); V(bossLevelState);
    V(animTileOffset); V(shotHitAttrMask); V(shotChangeAttrMask); V(animTileAttrMask);
    V(trackAttrMask); V(isLightningLevel); V(unusedLevelFlag); V(bossLevelFlagBit);
    V(lightningFlagBit); V(unusedLevelFlagBit); V(borderAnimOffset); V(mapWidth);
    V(frontFineScroll); V(backFineScroll); V(backdropFineScroll); V(backdropTileOffset);
    V(backLayerColumn); V(backLayerRow); V(backScrollSpeed); V(frontScrollSpeed);
    V(shotLimit); V(maxShotLimit); V(numQueuedA); V(numQueuedB); V(miniBossState);
    V(frontLayerRow); V(invulnerableDuration); V(curtainKind); V(curtainColor);
    V(isGameOverSoundPlayed); V(isGameOver); V(deathCountdown); V(lives);
    V(isLevelReloadPending); V(isPlayerControlOn); V(isFirePressed); V(isBombPressed);
    V(isBombKeyHeld); V(isFlyingIn); V(isLevelComplete); V(playerBankFrame);
    V(isMapCollisionOff); V(canBomb); V(canFire); V(hasFired); V(isLevelEnding);
    V(rapidFire); V(kills); V(savedBackScrollSpeed); V(savedFrontScrollSpeed);
    V(rapidFireTimer); V(maxPowerLevel); V(statusIconKind); V(specialWeaponX);
    V(specialWeaponY); V(specialWeaponState); V(specialWeaponPathPos);
    V(specialWeaponSubStep); V(specialWeaponKind); V(unusedPlayerBoxX);
    V(unusedPlayerBoxY); V(specialWeaponTimer); V(maxPlayerShots); V(optionTimer);
    V(optionDuration2); V(optionDuration3); V(optionStartHP); V(powerLevel);
    A(actorDir, 40); A(actorRate, 40); A(actorHP, 40); V(turrets); V(enemyBullets);
    V(playerShots); V(bombFlashState); V(optionType); V(optionHP); V(optionX); V(optionY);
    V(optionPathPos); V(isPlayerHidden); V(speedUpTimer); V(scrollStopTimer);
    V(playerWidth); V(playerHeight); A(sceneryX, 20); A(sceneryY, 20); A(sceneryKind, 20);
    A(scenerySpeed, 20); A(sceneryUnused, 20); A(sceneryTile1, 20); A(sceneryTile2, 20);
    V(playerShotSpeedX); V(playerShotSpeedY); V(playerShotCount); V(isInvincible);
    V(isPlayerHit); A(actorTile, 40); A(actorTile2, 40); V(miniBossX); V(miniBossY);
    V(miniBossPathPos); V(miniBossHP); V(miniBossFrame); V(miniBossPickupKind); V(bombs);
    A(actorX, 40); A(actorY, 40); A(actorDeathState, 40); A(actorVariant, 40);
    A(actorTile3, 40); A(actorExplosion, 40); A(actorScore, 40); A(actorAnimFrame, 40);
    V(lastActor); V(actorClass); V(actorType); A(actorStep, 40); V(isMenuFromTitle);
    V(gameEnemyTotal); V(gameKills); V(gameMenTotal); V(gameMenSaved); V(menSaved);
    V(isLevelRestart); V(levelExitState); V(unused0108); V(lightningTimer1);
    V(lightningTimer2); V(isPaletteFlashPending); V(unused017a); V(backdropScrollCount);
    V(unused06aa); V(frameCount); V(specialWeaponInterval); V(playerSpeedX);
    V(playerSpeedY); V(score); V(isHiScoreShown); V(exitFadeStep); V(unused0c58);
    V(slowFrameCount); V(frameMod13); V(explosions); A(actorWidth, 40); A(actorTimer, 40);
    A(actorHeight, 40); V(isTitleLoopActive); V(isInLevel); V(lastLevelPlayed);
    V(isDemoAborted); V(restoreSlot); V(isNewGame); V(isSpawningOff); V(frameMod6);
    V(autofireCount); V(savedPowerLevel); V(savedLives); V(savedOptionType);
    V(savedShotLimit); V(savedBombs); V(savedLevelNum); V(savedGameEnemyTotal);
    V(savedGameKills); V(savedGameMenTotal); V(savedGameMenSaved); V(savedScore);
    V(paletteCycleIndex); A(paletteCycleColors, 16); A(levelPalette, 16);
    A(flashPalette, 16); V(prevPlayerX); V(prevPlayerY); V(playerMinX); V(playerMaxX);
    V(playerMinY); V(playerMaxY); V(demoHoldCount); V(isFlipAfterWait); V(demoInputBits);
    V(demoInputPos); V(demoStartLevel); V(titleRequest); V(isQuitRequested);
    V(isMissionSelectCancelled); V(presetMission); V(optionsMenuRow);
    V(powerupAnimFrame1); V(powerupAnimFrame2); V(mainMenuRow); V(isMissionSelectShown);
    V(selectedEpisode); V(endTextSection); V(isPageSkip); V(isIntroSkipped);
    V(isEndingIntro); V(finishedEpisode); V(isBriefingPilotExtra); V(briefingAnimFrame);
    V(endBossBodyFrame); V(endBossCoreFrame); V(endBossIsOpen); V(endBossGunTile1);
    V(endBossGunTile2); V(endBossGunTile3); V(endBossGunTile4); V(endBossBaseTile);
    V(endBossUnusedFlag); V(endBossCoreLift); V(endBossCoreTileOffset);
    V(endBossIsMoving); V(endBossThrustersOn); V(endBossStunTimer); V(epBossThrustersOn);
    V(endBossGunDir1); V(endBossGunDir2); V(endBossGunDir3); V(endBossGunDir4);
    V(epBossBodyFrame); V(epBossIsMoving); V(epBossMouthTile); V(epBossMouthStep);
    V(epBossHatchState); V(epBossGunTile1); V(epBossGunTile2); V(epBossGunTile3);
    V(epBossGunTile4); V(epBossGunDir1); V(epBossGunDir2); V(epBossGunDir3);
    V(epBossGunDir4); V(epBossHatchFrame); V(epBossHatchTile); V(epBossPhase);
    V(epBossPathPhase); V(midBossBodyFrame); V(midBossTopFrame); V(midBossIsMoving);
    V(midBossGunTile1); V(midBossGunTile2); V(midBossGunTile3); V(midBossGunDir1);
    V(midBossGunDir2); V(midBossGunDir3); V(midBossLauncher1); V(midBossLauncher2);
    V(midBossLauncher3); V(midBossLauncher4); V(twinBossesDown); V(laserDronesLeft);
    V(bossSideGunsOn); V(sweepLaserY); V(sweepLaserIsMoving); V(sweepLaserStep);
    V(sweepLaserEmittersOn); V(sweepLaserBeamOn); V(sweepLaserScriptPos); V(gunPodLeftX);
    V(gunPodRightX); V(gunPodY); V(gunPodsMoving); V(gunPodFrame); V(gunPodLeftStep);
    V(gunPodRightStep); V(gunPodScriptPos); V(generatorOn1); V(generatorOn2);
    V(generatorOn3); V(generatorGlow1); V(generatorGlow2); V(generatorGlow3);
    V(generatorScriptPos); V(turretOn1); V(turretOn2); V(turretOn3); V(turretScriptPos);
    V(fighterWaveTimer); V(fighterWaveScriptPos); V(droneSpawnTimer); V(droneScriptPos);
    V(bossAnimFrame); V(bossGunTimer); V(bossGunScriptPos); V(gunPodsAnimating);
    V(bossFrame); V(boss3AimedFireOn);
    if (traceFrame % 16 == 0) {
        TraceBytes((byte far *)queuedA, 450 * sizeof(QueuedActor));
        TraceBytes((byte far *)queuedB, 100 * sizeof(QueuedActor));
        TraceBytes((byte far *)mapData, 33528u);
        TraceBytes((byte far *)tileAttributes, 500);
#ifdef PLATFORM_SDL
        /* A quick load may give the monitor's noise another phase, which nothing depends on. */
        if (getenv("TRACE_NO_VIDEO") == NULL)
#endif
        for (i = 0; i < 8; i++) TraceValue(PageSum(i % 4, i < 4 ? 0 : 0x2000));
    }
    fwrite(&changeCount, 2, 1, traceFile);
    fwrite(changes, 2, changeCount, traceFile);
    traceFrame++;
    if (isLevelTrace) {
        isInvincible = 1;
        if (traceFrame >= MAX_FRAMES) isLevelEnding = 1;
    }
    gameTickCount = 1000;
}

#ifdef PLATFORM_SDL
/* Called by GameLoop before every frame. With TRACE_QUICK set: every 200 frames, make a
   quick save, play 40 frames, load it, and write these 40 frames again. The trace must
   come out the same as without. */
void TraceQuickSave(void)
{
    static word savedValue[MAX_VARS];
    static int32 position;
    static int16 inputPos, holdCount;
    static byte keys[6];
    static word inputBits;

    if (!isTraceRunning || getenv("TRACE_QUICK") == NULL) return;
    if (traceFrame % 200 == 53 && quickState == 0 && !isLevelEnding && QuickSave()) {
        quickState = 1;
        memcpy(savedValue, lastValue, sizeof(lastValue));
        position = ftell(traceFile);
        inputPos = demoInputPos;
        holdCount = demoHoldCount;
        inputBits = demoInputBits;
        keys[0] = isNorthKeyDown;
        keys[1] = isSouthKeyDown;
        keys[2] = isWestKeyDown;
        keys[3] = isEastKeyDown;
        keys[4] = isFireKeyDown;
        keys[5] = isBombKeyDown;
    } else if (traceFrame % 200 == 93 && quickState == 1) {
        if (!QuickLoad()) printf("quick: cannot load\n");
        else printf("quick: loaded in level %d\n", levelNum);
        quickState = 2;
        traceFrame -= 40;
        memcpy(lastValue, savedValue, sizeof(lastValue));
        fseek(traceFile, position, SEEK_SET);
        demoInputPos = inputPos;
        demoHoldCount = holdCount;
        demoInputBits = inputBits;
        isNorthKeyDown = keys[0];
        isSouthKeyDown = keys[1];
        isWestKeyDown = keys[2];
        isEastKeyDown = keys[3];
        isFireKeyDown = keys[4];
        isBombKeyDown = keys[5];
    } else if (traceFrame % 200 == 100) {
        quickState = 0;
    }
}
#endif

static word InputRandom(word n)
{
    inputSeed = inputSeed * 1103515245L + 12345;
    return (word)((inputSeed >> 16) & 0x7fff) % n;
}

static void MakeInput(void)
{
    static byte moves[] = { 0, 1, 2, 4, 8, 5, 6, 9, 10, 4, 8, 1 };
    int16 i;

    for (i = 0; i < 1000; i += 2) {
        demoInput[i] = moves[InputRandom(12)] | (InputRandom(4) ? 0x10 : 0) |
            (InputRandom(25) ? 0 : 0x20);
        demoInput[i + 1] = InputRandom(16) + 3;
    }
}

/* As RunDemos does, from a fixed random seed. */
static void TraceLevel(void)
{
    word marker = 0xffff;

    fwrite(&marker, 2, 1, traceFile);
    marker = levelNum;
    fwrite(&marker, 2, 1, traceFile);
    memset(lastValue, 0, sizeof(lastValue));
    traceFrame = 0;
    quickState = 0;
    demoInputPos = 0;
    isGameOver = 0;
    isNewGame = 1;
    demoInputBits = demoInput[0];
    demoHoldCount = demoInput[1] - 1;
    demoState = 2;
    lastScancode = 0;
    isDemoInterrupted = 0;
    srand(1);
    GameLoop();
    demoState = 0;
}

void TraceRun(void)
{
    char *what = getenv("TRACE");
    int16 level, last;

    if (what == NULL) what = "D1";
#ifndef PLATFORM_DOS
#undef fopen
#endif
    traceFile = fopen("TRACE.BIN", "wb");
    musicEnabled = 0;
    StopAdLibPlayback();
    isJoystickReady = 0;
    isTraceRunning = 1;
    if (what[0] == 'D') {
        for (level = 0; level < 4; level++) {
            difficulty = 3;
            episode = what[1] - '0';
            LoadDemoData(level);
            levelNum = demoStartLevel;
            TraceLevel();
        }
    } else {
        isLevelTrace = 1;
        level = (what[1] - '0') * 10 + what[2] - '0';
        last = (what[4] - '0') * 10 + what[5] - '0';
        for (; level <= last; level++) {
            difficulty = level % 3 + 1;
            episode = level / 12 + 1;
            inputSeed = level + 1;
            MakeInput();
            levelNum = level;
            TraceLevel();
        }
    }
    fclose(traceFile);
    isTraceRunning = 0;
    isInvincible = 0;
    isQuitRequested = 1;
}
