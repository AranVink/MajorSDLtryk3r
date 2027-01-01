/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * QUICK SAVES
 *
 * A saved game of the original starts at the beginning of a level. A quick save is the
 * whole state of the level instead: every variable that the game's frames depend on, and
 * the map, which shots can change. There is one, in quick.ms. It has no other format than
 * the variables' own, so a version of the game with other variables does not load it.
 *
 * GameLoop() calls QuickUpdate() between two frames, the only place where nothing is
 * half done.
 */
#include "../stryker.h"

#define FILE_NAME       "quick.ms"
#define NEW_FILE_NAME   "quicknew.ms"
#define MESSAGE_FRAMES  25              /* two seconds */
#define MAX_SIZE        65536

static const char magic[8] = { 'S','T','R','Y','K','Q','S','1' };

typedef struct {
    const char *name;
    void *data;
    dword size;
} Variable;

static int request = 0;                 /* the key to act on, or 0 */
static int messageFrames = 0;
static int isAllowed = 0;

/* The original's variables, as traced in trace.c. mapData is a pointer, so this cannot
   be a constant table. */
static int GetVariables(const Variable **result)
{
#define V(name) { #name, (void *)&name, sizeof(name) }
#define A(name, count) { #name, (void *)name, (count) * sizeof(name[0]) }
    static Variable variables[400];
    const Variable all[] = {
        V(drawPageNumber), V(drawPageOffset), V(levelNum), V(mapHeight), V(mapEnemyCount),
        V(levelFlags), V(levelHeaderByte2), V(episode), V(invulnerableTime), V(deathState),
        V(playerX), V(playerY), V(isCheatModeOn), V(mapMenCount), V(difficulty), V(bonusPoints),
        V(frontLayerColumn), V(turretWeaponKind), V(frontLoopEndRow), V(frontLoopStartRow),
        V(backLoopEndRow), V(backLoopStartRow), V(enemyTotal), V(menTotal), V(isBossDefeated),
        V(isBackScrollHalved), V(isLightning1On), V(isLightning2On), V(bossLevelState),
        V(animTileOffset), V(shotHitAttrMask), V(shotChangeAttrMask), V(animTileAttrMask),
        V(trackAttrMask), V(isLightningLevel), V(unusedLevelFlag), V(bossLevelFlagBit),
        V(lightningFlagBit), V(unusedLevelFlagBit), V(borderAnimOffset), V(mapWidth),
        V(frontFineScroll), V(backFineScroll), V(backdropFineScroll), V(backdropTileOffset),
        V(backLayerColumn), V(backLayerRow), V(backScrollSpeed), V(frontScrollSpeed), V(shotLimit),
        V(maxShotLimit), V(numQueuedA), V(numQueuedB), V(miniBossState), V(frontLayerRow),
        V(invulnerableDuration), V(curtainKind), V(curtainColor), V(isGameOverSoundPlayed),
        V(isGameOver), V(deathCountdown), V(lives), V(isLevelReloadPending), V(isPlayerControlOn),
        V(isFirePressed), V(isBombPressed), V(isBombKeyHeld), V(isFlyingIn), V(isLevelComplete),
        V(playerBankFrame), V(isMapCollisionOff), V(canBomb), V(canFire), V(hasFired),
        V(isLevelEnding), V(rapidFire), V(kills), V(savedBackScrollSpeed), V(savedFrontScrollSpeed),
        V(rapidFireTimer), V(maxPowerLevel), V(statusIconKind), V(specialWeaponX), V(specialWeaponY),
        V(specialWeaponState), V(specialWeaponPathPos), V(specialWeaponSubStep), V(specialWeaponKind),
        V(unusedPlayerBoxX), V(unusedPlayerBoxY), V(specialWeaponTimer), V(maxPlayerShots),
        V(optionTimer), V(optionDuration2), V(optionDuration3), V(optionStartHP), V(powerLevel),
        A(actorDir, 40), A(actorRate, 40), A(actorHP, 40), V(turrets), V(enemyBullets),
        V(playerShots), V(bombFlashState), V(optionType), V(optionHP), V(optionX), V(optionY),
        V(optionPathPos), V(isPlayerHidden), V(speedUpTimer), V(scrollStopTimer), V(playerWidth),
        V(playerHeight), A(sceneryX, 20), A(sceneryY, 20), A(sceneryKind, 20), A(scenerySpeed, 20),
        A(sceneryUnused, 20), A(sceneryTile1, 20), A(sceneryTile2, 20), V(playerShotSpeedX),
        V(playerShotSpeedY), V(playerShotCount), V(isInvincible), V(isPlayerHit), A(actorTile, 40),
        A(actorTile2, 40), V(miniBossX), V(miniBossY), V(miniBossPathPos), V(miniBossHP),
        V(miniBossFrame), V(miniBossPickupKind), V(bombs), A(actorX, 40), A(actorY, 40),
        A(actorDeathState, 40), A(actorVariant, 40), A(actorTile3, 40), A(actorExplosion, 40),
        A(actorScore, 40), A(actorAnimFrame, 40), V(lastActor), V(actorClass), V(actorType),
        A(actorStep, 40), V(gameEnemyTotal), V(gameKills), V(gameMenTotal), V(gameMenSaved),
        V(menSaved), V(isLevelRestart), V(levelExitState), V(unused0108), V(lightningTimer1),
        V(lightningTimer2), V(isPaletteFlashPending), V(unused017a), V(backdropScrollCount),
        V(unused06aa), V(frameCount), V(specialWeaponInterval), V(playerSpeedX), V(playerSpeedY),
        V(score), V(isHiScoreShown), V(exitFadeStep), V(unused0c58), V(slowFrameCount), V(frameMod13),
        V(explosions), A(actorWidth, 40), A(actorTimer, 40), A(actorHeight, 40), V(isSpawningOff),
        V(frameMod6), V(autofireCount), V(savedPowerLevel), V(savedLives), V(savedOptionType),
        V(savedShotLimit), V(savedBombs), V(savedLevelNum), V(savedGameEnemyTotal), V(savedGameKills),
        V(savedGameMenTotal), V(savedGameMenSaved), V(savedScore), V(paletteCycleIndex),
        A(paletteCycleColors, 16), A(levelPalette, 16), A(flashPalette, 16), V(prevPlayerX),
        V(prevPlayerY), V(playerMinX), V(playerMaxX), V(playerMinY), V(playerMaxY),
        V(endBossBodyFrame), V(endBossCoreFrame), V(endBossIsOpen), V(endBossGunTile1),
        V(endBossGunTile2), V(endBossGunTile3), V(endBossGunTile4), V(endBossBaseTile),
        V(endBossUnusedFlag), V(endBossCoreLift), V(endBossCoreTileOffset), V(endBossIsMoving),
        V(endBossThrustersOn), V(endBossStunTimer), V(epBossThrustersOn), V(endBossGunDir1),
        V(endBossGunDir2), V(endBossGunDir3), V(endBossGunDir4), V(epBossBodyFrame),
        V(epBossIsMoving), V(epBossMouthTile), V(epBossMouthStep), V(epBossHatchState),
        V(epBossGunTile1), V(epBossGunTile2), V(epBossGunTile3), V(epBossGunTile4), V(epBossGunDir1),
        V(epBossGunDir2), V(epBossGunDir3), V(epBossGunDir4), V(epBossHatchFrame), V(epBossHatchTile),
        V(epBossPhase), V(epBossPathPhase), V(midBossBodyFrame), V(midBossTopFrame),
        V(midBossIsMoving), V(midBossGunTile1), V(midBossGunTile2), V(midBossGunTile3),
        V(midBossGunDir1), V(midBossGunDir2), V(midBossGunDir3), V(midBossLauncher1),
        V(midBossLauncher2), V(midBossLauncher3), V(midBossLauncher4), V(twinBossesDown),
        V(laserDronesLeft), V(bossSideGunsOn), V(sweepLaserY), V(sweepLaserIsMoving),
        V(sweepLaserStep), V(sweepLaserEmittersOn), V(sweepLaserBeamOn), V(sweepLaserScriptPos),
        V(gunPodLeftX), V(gunPodRightX), V(gunPodY), V(gunPodsMoving), V(gunPodFrame),
        V(gunPodLeftStep), V(gunPodRightStep), V(gunPodScriptPos), V(generatorOn1), V(generatorOn2),
        V(generatorOn3), V(generatorGlow1), V(generatorGlow2), V(generatorGlow3),
        V(generatorScriptPos), V(turretOn1), V(turretOn2), V(turretOn3), V(turretScriptPos),
        V(fighterWaveTimer), V(fighterWaveScriptPos), V(droneSpawnTimer), V(droneScriptPos),
        V(bossAnimFrame), V(bossGunTimer), V(bossGunScriptPos), V(gunPodsAnimating), V(bossFrame),
        V(boss3AimedFireOn), V(isBossGateDown), A(queuedA, 450), A(queuedB, 101),
        A(tileAttributes, 480), A(mapData, 33528),
    };
#undef V
#undef A

    memcpy(variables, all, sizeof(all));
    *result = variables;
    return sizeof(all) / sizeof(all[0]);
}

static dword Checksum(dword sum, const void *data, dword size)
{
    const byte *p = data;

    while (size--) sum = (sum ^ *p++) * 16777619u;
    return sum;
}

/* Of the names and sizes: tells whether a file has the same variables. */
static dword LayoutSum(dword *size)
{
    const Variable *v;
    dword sum = 2166136261u;
    int i, count = GetVariables(&v);

    *size = 0;
    for (i = 0; i < count; i++) {
        sum = Checksum(sum, v[i].name, strlen(v[i].name) + 1);
        sum = Checksum(sum, &v[i].size, sizeof(v[i].size));
        *size += v[i].size;
    }
    return sum;
}

/* The file: magic, layout, random seed, checksum of all that follows, variables. */
typedef struct {
    char magic[8];
    dword layout, seed, sum;
} Header;

static byte state[MAX_SIZE];

int QuickSave(void)
{
    const Variable *v;
    Header header;
    dword size;
    byte *p = state;
    int i, count = GetVariables(&v), isWritten;
    FILE *fp;

    memcpy(header.magic, magic, sizeof(magic));
    header.layout = LayoutSum(&size);
    header.seed = DosGetRandSeed();
    if (size > MAX_SIZE) return 0;
    for (i = 0; i < count; i++) {
        memcpy(p, v[i].data, v[i].size);
        p += v[i].size;
    }
    header.sum = Checksum(2166136261u, state, size);

    /* The last quick save stays until the new one is complete. */
    fp = fopen(NEW_FILE_NAME, "wb");
    if (fp == NULL) return 0;
    isWritten = fwrite(&header, sizeof(header), 1, fp) == 1 && fwrite(state, size, 1, fp) == 1;
    if (fclose(fp) != 0) isWritten = 0;
    return isWritten && DosReplaceSave(NEW_FILE_NAME, FILE_NAME);
}

/* Read the file into `state`. */
static int ReadState(dword *seed)
{
    Header header;
    dword size, layout = LayoutSum(&size);
    FILE *fp = fopen(FILE_NAME, "rb");
    int isRead;

    if (fp == NULL) return 0;
    isRead = size <= MAX_SIZE && fread(&header, sizeof(header), 1, fp) == 1 && fread(state, size, 1, fp) == 1;
    fclose(fp);
    if (!isRead || memcmp(header.magic, magic, sizeof(magic)) != 0 || header.layout != layout ||
        header.sum != Checksum(2166136261u, state, size)) return 0;
    *seed = header.seed;
    return 1;
}

static void ApplyState(void)
{
    const Variable *v;
    const byte *p = state;
    int i, count = GetVariables(&v);

    for (i = 0; i < count; i++) {
        memcpy(v[i].data, p, v[i].size);
        p += v[i].size;
    }
}

/* Where a variable is in `state` */
static byte SavedByte(const void *variable)
{
    const Variable *v;
    const byte *p = state;
    int i, count = GetVariables(&v);

    for (i = 0; i < count && v[i].data != variable; i++) p += v[i].size;
    return *p;
}

int QuickSaveExists(void)
{
    dword seed;

    return ReadState(&seed) && SavedByte(&levelNum) < 36 && IsEpisodeInstalled(SavedByte(&levelNum) / 12 + 1);
}

/* The monitor in the status panel: the boss, a weapon that flies by, or nothing */
static void DrawMonitor(void)
{
    int16 page = drawPageNumber;
    word offset = drawPageOffset;
    int16 weapon = specialWeaponKind[1] != 0 ? specialWeaponKind[1] : specialWeaponKind[0];

    if (statusIconKind != 20) DrawMessagePortrait();
    if (weapon != 0) {
        outport(0x3ce, 0x105);
        if (statusIconKind == 20) DrawStatusIcon(1, 3, 3, 3);
        outport(0x3ce, 5);
        SetDrawPage(!drawPageNumber);
        DrawActorTile(weapon + 6, 36, 168);
        SetDrawPage(!drawPageNumber);
        DrawActorTile(weapon + 6, 36, 168);
    }
    drawPageNumber = page;
    drawPageOffset = offset;
}

/* Go to the saved state, from another moment of a level or from the menu. */
int QuickLoad(void)
{
    char names[3][12] = { "actors.dr1", "actors2.dr1", "actors3.dr1" };
    char lastMusic[20];
    dword seed;
    int i, wasInLevel = isInLevel, isHiScoreMarked;

    if (!QuickSaveExists() || !ReadState(&seed)) return 0;
    snprintf(lastMusic, sizeof(lastMusic), "%s", levelMusicName);

    /* The graphics and the music of the level. This also queues the level's objects, so
       the saved ones have to replace them after it. */
    ApplyState();
    for (i = 0; i < 3; i++) names[i][strlen(names[i]) - 1] = '1' + levelNum / 12;
    LoadGroupEntryData(names[0], introTiles, 38400U);
    LoadGroupEntryData(names[1], actors2Tiles, 38400U);
    LoadGroupEntryData(names[2], actors3Tiles, 28800U);
    numQueuedA = numQueuedB = 0;
    InitializeLevelQuiet(levelFileNames[levelNum]);
    SetDifficultyValues();
    if (hiScore < score) hiScore = score;

    /* The status panel. This changes some of the state, too. */
    ApplyState();
    SceneEnd();
    SetDrawPage(drawPageNumber);
    DrawGameScreen();
    ClearStatusLine();
    isHiScoreMarked = score >= hiScore;
    ApplyState();
    isHiScoreShown = isHiScoreMarked;
    DrawMonitor();
    SelectDrawPage(drawPageNumber);     /* not SetDrawPage(): drawPageOffset is saved, too */
    SelectActivePage(!drawPageNumber);

    DosSetRandSeed(seed);
    isInLevel = 1;
    isNewGame = 0;
    isMenuFromTitle = 1;
    restoreSlot = 20;
    lastScancode = 0;
    gameTickCount = 0;
    if (!wasInLevel || strcmp(lastMusic, levelMusicName) != 0) {
        StartMusic(levelMusicName);
        if (musicEnabled) StartAdLibPlayback();
    }
    return 1;
}

static void ShowMessage(char *text, int color)
{
    ClearStatusLine();
    DrawStatusLine((byte *)text, color);
    messageFrames = MESSAGE_FRAMES;
}

/* The status line is needed for something else. */
void QuickEndMessage(void)
{
    if (messageFrames > 0) ClearStatusLine();
    messageFrames = 0;
}

/* Only between two frames: menus, messages and the pause get all keys. */
void QuickAllow(int enabled) { isAllowed = enabled; }

/* Is this key for a quick save or load? Called for every key that is pressed. */
int QuickKey(byte code)
{
    if (code != SCANCODE_QUICK_SAVE && code != SCANCODE_QUICK_LOAD) return 0;
    if (demoState != 0 || !isAllowed) return 0;
    if (code == scancodeNorth || code == scancodeSouth || code == scancodeWest || code == scancodeEast ||
        code == scancodeFire || code == scancodeBomb) return 0;
    request = code;
    return 1;
}

/* Called by GameLoop() before each frame */
void QuickUpdate(void)
{
    int key = request;

    request = 0;
    if (demoState != 0) return;
    if (messageFrames > 0 && --messageFrames == 0) ClearStatusLine();
    if (key == SCANCODE_QUICK_SAVE) {
        /* Not when it is too late to do better the next time */
        if (deathState != 0 || isLevelEnding || isGameOver) ShowMessage("               Not possible now", 4);
        else if (QuickSave()) ShowMessage("               Quick save done", 2);
        else ShowMessage("             Quick save failed!", 4);
    }
    if (key == SCANCODE_QUICK_LOAD) {
        if (QuickLoad()) ShowMessage("               Quick save loaded", 2);
        else ShowMessage("               No quick save yet", 4);
    }
}

/* Called when a level starts: a message or a key from the last one is no longer good. */
void QuickReset(void)
{
    request = 0;
    messageFrames = 0;
}
