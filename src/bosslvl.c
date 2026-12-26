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
BOSS LEVELS

The three boss levels and their bosses.

Included by unit3.c (module 2D41); see there.
*/

/* 25480 [sub_25480, medium]: start the boss level */
void StartBoss(void)
{
    bossAnimFrame = 0;
    bossSideGunsOn = 0;
    sweepLaserY = 0x70;
    sweepLaserIsMoving = 1;
    sweepLaserStep = 1;
    sweepLaserEmittersOn = 0;
    sweepLaserBeamOn = 0;
    sweepLaserScriptPos = 0;
    gunPodLeftX = 0xa;
    gunPodRightX = 0x19;
    gunPodY = 0x30;
    gunPodsMoving = 0;
    gunPodFrame = 0;
    gunPodLeftStep = 1;
    gunPodRightStep = 0xff;
    gunPodScriptPos = 0;
    generatorOn1 = 0;
    generatorOn2 = 0;
    generatorOn3 = 0;
    generatorGlow1 = 0;
    generatorGlow2 = 0;
    generatorGlow3 = 0;
    generatorScriptPos = 0;
    turretOn1 = 0;
    turretOn2 = 0;
    turretOn3 = 0;
    turretScriptPos = 0;
    fighterWaveTimer = 0;
    fighterWaveScriptPos = 0;
    droneSpawnTimer = 0;
    droneScriptPos = 0;
    bossGunTimer = 0;
    bossGunScriptPos = 0;
    NewActor(0x0b, 0, 0x11, 1, 0, 0, 0, 0, 0x0b, 7, 10000, 2, 0, 0);
}

/* 25557 [sub_25557, medium]: first boss */
void UpdateBoss(register int16 i)
{
    byte h2 = 0, h1 = 0;
    word far *p = (word far *)mapData + frontLayerColumn / 2 + frontLayerRow;

    if (bossSideGunsOn == 1) {
        DrawBackdropTile(drawPageNumber * 3 + 0x51, 2, 0xa0);
        DrawBackdropTile(drawPageNumber * 3 + 0x52, 4, 0xa0);
        DrawBackdropTile(drawPageNumber * 3 + 0x50, 0x1e, 0xa0);
        DrawBackdropTile(drawPageNumber * 3 + 0x51, 0x20, 0xa0);
        if (IsTouchingPlayer(2, 0xa0, 2, 0x10) || IsTouchingPlayer(0x1f, 0xa0, 2, 0x10))
            isPlayerHit = isPlayerHit;
        h1 += CountHitsByPlayerShots(2, 0xa0, 2, 0x10);
        h1 += CountHitsByPlayerShots(0x1f, 0xa0, 2, 0x10);
        if (h1 != 0) StartSound(7);
    }
    DrawBackdropTile(bossAnimFrame * 2 + 0x5a, 2, sweepLaserY);
    DrawBackdropTile(bossAnimFrame * 2 + 0x5b, 4, sweepLaserY);
    DrawBackdropTile(bossAnimFrame * 2 + 0x6e, 0x1e, sweepLaserY);
    DrawBackdropTile(bossAnimFrame * 2 + 0x6f, 0x20, sweepLaserY);
    if (gunPodFrame != 0 && actorDeathState[i] == 0) {
        DrawBackdropTile(gunPodFrame + 0x55, gunPodLeftX, gunPodY);
        DrawBackdropTile(gunPodFrame + 0x69, gunPodLeftX, gunPodY + 0x10);
        DrawBackdropTile(gunPodFrame + 0x55, gunPodRightX, gunPodY);
        DrawBackdropTile(gunPodFrame + 0x69, gunPodRightX, gunPodY + 0x10);
        gunPodFrame++;
        if (gunPodFrame == 5) gunPodFrame = 1;
    } else {
        DrawBackdropTile(0x56, gunPodLeftX, gunPodY);
        DrawBackdropTile(0x6a, gunPodLeftX, gunPodY + 0x10);
        DrawBackdropTile(0x56, gunPodRightX, gunPodY);
        DrawBackdropTile(0x6a, gunPodRightX, gunPodY + 0x10);
    }
    if (actorDeathState[i] == 1) {
        if (actorVariant[i] < 3) {
            NEW_EXPLOSION_AT_RANDOM(rand() % 11 + 12, rand() % 38 + 16, 0x12);
            if (actorTimer[i] >= 0x50) {
                actorDeathState[i] = 0;
                actorVariant[i]++;
                bossSideGunsOn = 1;
            }
            actorTimer[i]++;
            if (actorTimer[i] == 1) AddScore(10000);
        } else {
            if (drawPageNumber != 0) NEW_EXPLOSION_AT_RANDOM(rand() % 3 + 2, rand() % 160 + 16, 0x12);
            if (drawPageNumber == 0) NEW_EXPLOSION_AT_RANDOM(rand() % 5 + 6, rand() % 72 + 16, 0x12);
            if (drawPageNumber != 0) NEW_EXPLOSION_AT_RANDOM(rand() % 11 + 12, rand() % 56 + 16, 0x12);
            if (drawPageNumber == 0) NEW_EXPLOSION_AT_RANDOM(rand() % 5 + 0x18, rand() % 72 + 16, 0x12);
            if (drawPageNumber != 0) NEW_EXPLOSION_AT_RANDOM(rand() % 3 + 0x1f, rand() % 160 + 16, 0x12);
            if (actorTimer[i] >= 0x50) isBossDefeated = 1;
            actorTimer[i]++;
            if (actorTimer[i] == 1) {
                ResetStatusIcon();
                AddScore(10000);
            }
        }
    } else {
        if (IsTouchingPlayer(0xd, 0x10, 9, 0x10) || IsTouchingPlayer(0xf, 0x20, 5, 0xc))
            isPlayerHit = isPlayerHit;
        h2 += CountHitsByPlayerShots(0xd, 0x10, 9, 0x10);
        h2 += CountHitsByPlayerShots(0xf, 0x20, 5, 0xc);
        if (h2 != 0) {
            h2 = 1;
            StartSound(0x12);
        }
        if (laserDronesLeft != 0) {
            UpdateBossGenerators();
        } else {
            actorHP[i] += h2;
            if (actorHP[i] >= difficulty * 20) {
                actorHP[i] = 0;
                actorDeathState[i] = 1;
                actorTimer[i] = 0;
                bossSideGunsOn = 0;
            }
            if (actorVariant[i] == 1) {
                UpdateBossTurrets();
                SpawnBossFighterWaves();
            }
            if (actorVariant[i] == 2) {
                UpdateBossSweepLasers();
                SpawnBossDrones();
            }
            if (actorVariant[i] == 3) {
                UpdateBossGunPods();
                UpdateBossSweepLasers();
                UpdateBossGuns();
            }
            p[0x40] = (bossAnimFrame << 5) + 0x1c70;
            p[0x4f] = (bossAnimFrame << 5) + 0x19f0;
            bossAnimFrame++;
            if (bossAnimFrame == 4) bossAnimFrame = 0;
        }
    }
}

/* 25AB8 [sub_25ab8, medium]: set laserDronesLeft to 8, as SetLaserDroneCount; no
   callers */
void SetLaserDroneCount2(void)
{
    laserDronesLeft = 8;
}

/* 25ABE [sub_25abe, medium]: start the second boss */
void StartBoss2(void)
{
    bossFrame = 0;
    isBossGateDown = 0;
    gunPodLeftX = 0xc;
    gunPodRightX = 0x17;
    gunPodY = 0x3a;
    gunPodsMoving = 0;
    gunPodFrame = 0;
    gunPodsAnimating = 0;
    gunPodLeftStep = 0xff;
    gunPodRightStep = 1;
    gunPodScriptPos = 0;
    generatorOn3 = 0;
    generatorGlow3 = 0;
    generatorScriptPos = 0;
    fighterWaveTimer = 0;
    fighterWaveScriptPos = 0;
    droneSpawnTimer = 0;
    droneScriptPos = 0;
    bossGunTimer = 0;
    bossGunScriptPos = 0;
    NewActor(0x0b, 0, 0x15, 1, 0, 0, 0, 0, 0x0b, 7, 10000, 2, 0, 0);
}

/* 25B54 [sub_25b54, medium]: boss gate */
void UpdateBossGate(register int16 i)
{
    DrawLaserGenerator(0xf, actorY[i] - 48);
    if (IsTouchingPlayer(0x10, actorY[i] - 48, 0, 0x18) ||
        IsTouchingPlayer(0x11, actorY[i] - 48, 1, 0x36) ||
        IsTouchingPlayer(0x13, actorY[i] - 48, 0, 0x18))
        isPlayerHit = isPlayerHit;
    DrawBackdropTile(0x56, 0xc, actorY[i] - 0x76);
    DrawBackdropTile(0x6a, 0xc, actorY[i] - 0x66);
    DrawBackdropTile(0x56, 0x17, actorY[i] - 0x76);
    DrawBackdropTile(0x6a, 0x17, actorY[i] - 0x66);
    actorY[i] += frontScrollSpeed;
    if (bossLevelState == 2) {
        actorClass[i] = 0;
        isBossGateDown = 1;
    }
}

/* 25C6E [sub_25c6e, low]: second boss gates */
void UpdateBoss2Gates(void)
{
    if (drawPageNumber != 0) {
        switch (boss2GateScript[generatorScriptPos]) {
        case 2: generatorGlow3 = !generatorGlow3; break;
        case 5: generatorOn3 = !generatorOn3; break;
        case 20: generatorScriptPos = generatorScriptArg[generatorScriptPos]; break;
        }
        generatorScriptPos++;
    }
    if (generatorGlow3 == 1) DrawBackdropTile(drawPageNumber + 0x48, 0x11, 0x80);
    if (generatorOn3 == 1) {
        DrawLaserGenerator(0xf, 0x80);
        if (IsTouchingPlayer(0x10, 0x80, 0, 0x18) ||
            IsTouchingPlayer(0x11, 0x80, 1, 0x36) ||
            IsTouchingPlayer(0x13, 0x80, 0, 0x18))
            isPlayerHit = isPlayerHit;
    }
}

/* 25D4D [sub_25d4d, medium]: boss fighter waves */
void SpawnBoss2FighterWaves(void)
{
    if (fighterWaveTimer >= 0x15) {
        switch (fighterWaveScript[fighterWaveScriptPos]) {
        case 1: NewActor(0, 0x35, 0x1e, 0x25, 5, 0xa, 0x35c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 2: NewActor(6, 0x25, 0x1e, 0x25, 5, 0xa, 0x35c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 3: NewActor(0x14, 0x25, 0x1e, 0x22, 5, 0xa, 0x35c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 4: NewActor(0x1a, 0x35, 0x1e, 0x22, 5, 0xa, 0x35c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 20: fighterWaveScriptPos = 0; break;
        }
        fighterWaveScriptPos++;
        fighterWaveTimer = 0;
    }
    fighterWaveTimer++;
}

/* 25E89 [sub_25e89, medium]: boss ground turrets */
void SpawnBoss2Missiles(void)
{
    if (droneSpawnTimer >= 3) {
        if (boss2MissileScript[droneScriptPos] > 0 && boss2MissileScript[droneScriptPos] < 7) StartSound(6);
        switch (boss2MissileScript[droneScriptPos]) {
        case 1: NewActor(0x3, 0x44, 0xb, 1, 2, 2, 0x1bd, 1, 1, 9, 0xc8, 2, 0, 0); break;
        case 2: NewActor(0x9, 0x34, 0xb, 1, 2, 2, 0x1bd, 1, 1, 9, 0xc8, 2, 0, 0); break;
        case 3: NewActor(0x16, 0x34, 0xb, 1, 2, 2, 0x1bd, 1, 1, 9, 0xc8, 2, 0, 0); break;
        case 4: NewActor(0x1c, 0x44, 0xb, 1, 2, 2, 0x1bd, 1, 1, 9, 0xc8, 2, 0, 0); break;
        case 5: NewActor(0xd, 0x44, 0xb, 1, 2, 2, 0x1bd, 1, 1, 9, 0xc8, 2, 0, 0); break;
        case 6: NewActor(0x12, 0x44, 0xb, 1, 2, 2, 0x1bd, 1, 1, 9, 0xc8, 2, 0, 0); break;
        case 20: droneScriptPos = 0; break;
        }
        droneScriptPos++;
        droneSpawnTimer = 0;
    }
    droneSpawnTimer++;
}

/* 26066 [sub_26066, low]: second boss guns */
void UpdateBoss2Guns(void)
{
    byte pad, dir, a = 0, b = 0, c = 0, d = 0;

    if (bossGunTimer >= 5) {
        switch (boss2GunScript[bossGunScriptPos]) {
        case 1: a = 1; break;
        case 2: b = 1; break;
        case 5: a = 1;
        case 4: d = 1; break;
        case 6: b = 1;
        case 3: c = 1; break;
        case 7: NewActor(0xf, 0x34, 4, 1, 4, 1, 0xc0, 0, 0xb, 7, 0x190, 2, 3, 0); break;
        case 20: bossGunScriptPos = 0; break;
        }
        bossGunScriptPos++;
        bossGunTimer = 0;
        if (a == 1) {
            dir = DirectionToPlayer16(3, 0x34);
            FireEnemyBullet(4, 0x34, dir);
        }
        if (b == 1) {
            dir = DirectionToPlayer16(9, 0x24);
            FireEnemyBullet(0xa, 0x24, dir);
        }
        if (c == 1) {
            dir = DirectionToPlayer16(0x18, 0x24);
            FireEnemyBullet(0x19, 0x24, dir);
        }
        if (d == 1) {
            dir = DirectionToPlayer16(0x1e, 0x34);
            FireEnemyBullet(0x1f, 0x34, dir);
        }
    }
    bossGunTimer++;
}

/* 261FF [sub_261ff, low]: second boss cannons */
void UpdateBoss2Cannons(void)
{
    if (drawPageNumber != 0) {
        switch (gunPodScript[gunPodScriptPos]) {
        case 1: gunPodsMoving = 1; break;
        case 2: gunPodsMoving = 0; break;
        case 3: gunPodsAnimating = 1; break;
        case 4: gunPodsAnimating = 0; break;
        case 5:
            StartSound(5);
            FireEnemyBullet(gunPodLeftX, gunPodY + 0x20, 8);
            DrawBackdropTile(0x43, gunPodLeftX, gunPodY + 0x18);
            FireEnemyBullet(gunPodRightX, gunPodY + 0x20, 8);
            DrawBackdropTile(0x43, gunPodRightX, gunPodY + 0x18);
            break;
        case 6: NewActor(4, 0x24, 0x1e, 0x16, 5, 0xa, 0x8c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 20: gunPodScriptPos = 0; break;
        }
        gunPodScriptPos++;
    }
    if (gunPodsMoving != 0) {
        gunPodLeftX += gunPodLeftStep;
        if (gunPodLeftX < 4) gunPodLeftStep = 1;
        if (gunPodLeftX > 0xb) gunPodLeftStep = 0xff;
    }
    if (gunPodsMoving != 0) {
        gunPodRightX += gunPodRightStep;
        gunPodY += gunPodRightStep * 3;
        if (gunPodRightX < 0x18) gunPodRightStep = 1;
        if (gunPodRightX > 0x1f) gunPodRightStep = 0xff;
    }
}

/* 26386 [sub_26386, medium]: second boss */
void UpdateBoss2(register int16 i)
{
    byte h2 = 0, h1 = 0;
    word far *p = (word far *)mapData + frontLayerColumn / 2 + frontLayerRow;

    DrawBackdropTile(gunPodFrame + 0x56, gunPodLeftX, gunPodY);
    DrawBackdropTile(gunPodFrame + 0x6a, gunPodLeftX, gunPodY + 0x10);
    DrawBackdropTile(gunPodFrame + 0x56, gunPodRightX, gunPodY);
    DrawBackdropTile(gunPodFrame + 0x6a, gunPodRightX, gunPodY + 0x10);
    if (gunPodsAnimating == 1 && actorDeathState[i] == 0) {
        gunPodFrame++;
        if (gunPodFrame == 4) gunPodFrame = 0;
    }
    if (actorDeathState[i] == 1) {
        if (actorVariant[i] < 3) {
            NEW_EXPLOSION_AT_RANDOM(rand() % 6 + 14, rand() % 38 + 16, 0x12);
            if (actorTimer[i] >= 0x50) {
                actorDeathState[i] = 0;
                actorVariant[i]++;
                isBossGateDown = 1;
            }
            actorTimer[i]++;
            if (actorTimer[i] == 1) AddScore(10000);
        } else {
            NEW_EXPLOSION_AT_RANDOM(rand() % 9 + 2, rand() % 96 + 32, 0x12);
            NEW_EXPLOSION_AT_RANDOM(rand() % 25 + 10, rand() % 112 + 16, 0x12);
            NEW_EXPLOSION_AT_RANDOM(rand() % 33 + 0x1a, rand() % 96 + 32, 0x12);
            if (actorTimer[i] >= 0x50) isBossDefeated = 1;
            actorTimer[i]++;
            if (actorTimer[i] == 1) {
                ResetStatusIcon();
                AddScore(10000);
            }
        }
    } else {
        h2 += CountHitsByPlayerShots(0x10, 0x10, 3, 0x10);
        if (h2 != 0) {
            h2 = 1;
            StartSound(0x12);
        }
        if (laserDronesLeft != 0) {
            UpdateBoss2Gates();
        } else {
            actorHP[i] += h2;
            if (actorHP[i] >= difficulty * 20) {
                actorHP[i] = 0;
                actorDeathState[i] = 1;
                actorTimer[i] = 0;
                bossSideGunsOn = 0;
            }
            if (actorVariant[i] == 1) {
                SpawnBoss2FighterWaves();
                UpdateBoss2Gates();
            }
            if (actorVariant[i] == 2) {
                UpdateBoss2Cannons();
                SpawnBoss2Missiles();
                UpdateBoss2Gates();
            }
            if (actorVariant[i] == 3) {
                UpdateBoss2Cannons();
                UpdateBoss2Guns();
                UpdateBoss2Gates();
            }
            h1 += CountHitsByPlayerShots(gunPodLeftX, gunPodY, 0, 0x18);
            h1 += CountHitsByPlayerShots(gunPodRightX, gunPodY, 0, 0x18);
            if (h1 != 0) StartSound(0x12);
            bossFrame++;
            if (bossFrame == 4) bossFrame = 0;
        }
    }
}

/* 26665 [sub_26665, medium]: start the third boss */
void StartBoss3(void)
{
    byte pad, k = 0;
    word far *p = (word far *)mapData + frontLayerColumn / 2 + frontLayerRow;

    bossFrame = 0;
    isBossGateDown = 0;
    boss3AimedFireOn = 0;
    gunPodLeftX = 0xb;
    gunPodRightX = 0x18;
    gunPodY = 0x4d;
    gunPodsMoving = 0;
    gunPodFrame = 0;
    gunPodsAnimating = 0;
    gunPodLeftStep = 1;
    gunPodRightStep = 0xff;
    gunPodScriptPos = 0;
    turretOn1 = 0;
    turretOn2 = 0;
    turretOn3 = 0;
    turretScriptPos = 0;
    fighterWaveTimer = 0;
    fighterWaveScriptPos = 0;
    droneSpawnTimer = 0;
    droneScriptPos = 0;
    bossGunTimer = 0;
    bossGunScriptPos = 0;
    NewActor(0x0b, 0, 0x16, 1, 0, 0, 0, 0, 0x0b, 7, 10000, 2, 0, 0);
    for (k = 0; k < 3; k++) {
        (p + k)[0xe1] = 0x1c70;
        (p + k)[0xec] = 0x1c70;
    }
}

/* 26761 [sub_26761, medium]: third boss fighter waves */
void SpawnBoss3FighterWaves(void)
{
    byte dir = 0;

    if (fighterWaveTimer >= 0x15) {
        switch (boss3FighterScript[fighterWaveScriptPos]) {
        case 1: NewActor(2, 0x24, 0x1e, 0x25, 5, 0xa, 0x35c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 2: NewActor(8, 0x34, 0x1e, 0x25, 5, 0xa, 0x35c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 3: NewActor(0x12, 0x34, 0x1e, 0x22, 5, 0xa, 0x35c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 4: NewActor(0x18, 0x24, 0x1e, 0x22, 5, 0xa, 0x35c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 5: boss3AimedFireOn = 1; break;
        case 6: boss3AimedFireOn = 0; break;
        case 20: fighterWaveScriptPos = 0; break;
        }
        fighterWaveScriptPos++;
        fighterWaveTimer = 0;
    }
    if (drawPageNumber != 0 && boss3AimedFireOn == 1) {
        dir = DirectionToPlayer16(0x11, 0x64) + 1;
        NewActor(0xf, 0x64, 0x12, dir, 0, 0, 0x32e, 0, 0, 0, 0, 2, 0, 0);
    }
    fighterWaveTimer++;
}

/* 2691D [sub_2691d, medium]: third boss turrets */
void SpawnBoss3Mines(void)
{
    byte dir = 0;

    if (droneSpawnTimer >= 3) {
        switch (boss3MineScript[droneScriptPos]) {
        case 1: NewActor(0x5, 0x2c, 0xc, 4, 1, 3, 0x213, 0, 0, 0, 0x64, 2, 0, 0); break;
        case 2: NewActor(0xb, 0x3c, 0xc, 4, 1, 3, 0x213, 0, 0, 0, 0x64, 2, 0, 0); break;
        case 3: NewActor(0x14, 0x3c, 0xc, 4, 1, 3, 0x213, 0, 0, 0, 0x64, 2, 0, 0); break;
        case 4: NewActor(0x1a, 0x2c, 0xc, 4, 1, 3, 0x213, 0, 0, 0, 0x64, 2, 0, 0); break;
        case 5:
            dir = DirectionToPlayer16(0x11, 0x10);
            FireEnemyBullet(0x10, 0x10, dir);
            FireEnemyBullet(0x13, 0x10, dir);
            break;
        case 6: boss3AimedFireOn = 1; break;
        case 7: boss3AimedFireOn = 0; break;
        case 20: droneScriptPos = 0; break;
        }
        droneScriptPos++;
        droneSpawnTimer = 0;
    }
    if (drawPageNumber != 0 && boss3AimedFireOn == 1) {
        dir = DirectionToPlayer16(0x11, 0x64) + 1;
        NewActor(0xf, 0x64, 0x12, dir, 0, 0, 0x32e, 0, 0, 0, 0, 2, 0, 0);
    }
    droneSpawnTimer++;
}

/* 26B0C [sub_26b0c, low]: third boss guns */
void UpdateBoss3Guns(void)
{
    byte pad, dir, a = 0, b = 0, c = 0, d = 0;

    if (bossGunTimer >= 5) {
        switch (boss3GunScript[bossGunScriptPos]) {
        case 1: a = 1; break;
        case 2: b = 1; break;
        case 5: a = 1;
        case 4: d = 1; break;
        case 6: b = 1;
        case 3: c = 1; break;
        case 7: NewActor(0xf, 0x10, 4, 1, 4, 1, 0xc0, 0, 0xb, 7, 0x190, 2, 3, 0); break;
        case 8: boss3AimedFireOn = 1; break;
        case 9: boss3AimedFireOn = 0; break;
        case 20: bossGunScriptPos = 0; break;
        }
        bossGunScriptPos++;
        bossGunTimer = 0;
        if (a == 1) {
            dir = DirectionToPlayer16(5, 0x24);
            FireEnemyBullet(6, 0x24, dir);
        }
        if (b == 1) {
            dir = DirectionToPlayer16(0xb, 0x34);
            FireEnemyBullet(0xc, 0x34, dir);
        }
        if (c == 1) {
            dir = DirectionToPlayer16(0x16, 0x34);
            FireEnemyBullet(0x17, 0x34, dir);
        }
        if (d == 1) {
            dir = DirectionToPlayer16(0x1c, 0x24);
            FireEnemyBullet(0x1d, 0x24, dir);
        }
    }
    if (drawPageNumber != 0 && boss3AimedFireOn == 1) {
        dir = DirectionToPlayer16(6, 0x5c) + 1;
        NewActor(4, 0x5c, 0x12, dir, 1, 0, 0x32e, 0, 0, 0, 0, 2, 0, 0);
        dir = DirectionToPlayer16(0x1c, 0x5c) + 1;
        NewActor(0x1a, 0x5c, 0x12, dir, 1, 0, 0x32e, 0, 0, 0, 0, 2, 0, 0);
    }
    bossGunTimer++;
}

/* 26D57 [sub_26d57, low]: third boss cannons */
void UpdateBoss3Cannons(void)
{
    if (drawPageNumber != 0) {
        switch (gunPodScript[gunPodScriptPos]) {
        case 1: gunPodsMoving = 1; break;
        case 2: gunPodsMoving = 0; break;
        case 3: gunPodsAnimating = 1; break;
        case 4: gunPodsAnimating = 0; break;
        case 5:
            StartSound(5);
            FireEnemyBullet(gunPodLeftX, gunPodY + 0x20, 8);
            DrawBackdropTile(0x43, gunPodLeftX, gunPodY + 0x18);
            FireEnemyBullet(gunPodRightX, gunPodY + 0x20, 8);
            DrawBackdropTile(0x43, gunPodRightX, gunPodY + 0x18);
            break;
        case 6: NewActor(4, 0x24, 0x1e, 0x16, 5, 0xa, 0x8c, 0, 0xb, 0x64, 1, 1, 1, 0); break;
        case 20: gunPodScriptPos = 0; break;
        }
        gunPodScriptPos++;
    }
    if (gunPodsMoving != 0) {
        gunPodLeftX += gunPodLeftStep;
        if (gunPodLeftX < 0xc) gunPodLeftStep = 1;
        if (gunPodLeftX > 0x17) gunPodLeftStep = 0xff;
    }
    if (gunPodsMoving != 0) {
        gunPodRightX += gunPodRightStep;
        if (gunPodRightX < 0xc) gunPodRightStep = 1;
        if (gunPodRightX > 0x17) gunPodRightStep = 0xff;
    }
}

/* 26ED0 [sub_26ed0, medium]: third boss gate */
void UpdateBoss3Gate(register int16 i)
{
    DrawBackdropTile(0x56, 0xb, actorY[i] - 0x43);
    DrawBackdropTile(0x6a, 0xb, actorY[i] - 0x33);
    DrawBackdropTile(0x56, 0x18, actorY[i] - 0x43);
    DrawBackdropTile(0x6a, 0x18, actorY[i] - 0x33);
    actorY[i] += frontScrollSpeed;
    if (bossLevelState == 2) {
        actorClass[i] = 0;
        isBossGateDown = 1;
    }
    if (drawPageNumber != 0) StartSound(0x1b);
}

/* 26F77 [sub_26f77, medium]: third boss */
void UpdateBoss3(register int16 i)
{
    byte h2 = 0, h1 = 0;
    word far *p = (word far *)mapData + frontLayerColumn / 2 + frontLayerRow;

    DrawBackdropTile(gunPodFrame + 0x56, gunPodLeftX, gunPodY);
    DrawBackdropTile(gunPodFrame + 0x6a, gunPodLeftX, gunPodY + 0x10);
    DrawBackdropTile(gunPodFrame + 0x56, gunPodRightX, gunPodY);
    DrawBackdropTile(gunPodFrame + 0x6a, gunPodRightX, gunPodY + 0x10);
    if (gunPodsAnimating == 1 && actorDeathState[i] == 0) {
        gunPodFrame++;
        if (gunPodFrame == 4) gunPodFrame = 0;
    }
    if (actorDeathState[i] == 1) {
        if (actorVariant[i] < 3) {
            NEW_EXPLOSION_AT_RANDOM(rand() % 6 + 14, rand() % 38 + 16, 0x12);
            if (actorTimer[i] >= 0x50) {
                actorDeathState[i] = 0;
                actorVariant[i]++;
                isBossGateDown = 1;
            }
            actorTimer[i]++;
            if (actorTimer[i] == 1) AddScore(10000);
        } else {
            NEW_EXPLOSION_AT_RANDOM(rand() % 9 + 2, rand() % 96 + 32, 0x12);
            NEW_EXPLOSION_AT_RANDOM(rand() % 25 + 10, rand() % 112 + 16, 0x12);
            NEW_EXPLOSION_AT_RANDOM(rand() % 33 + 0x1a, rand() % 96 + 32, 0x12);
            if (actorTimer[i] >= 0x50) isBossDefeated = 1;
            actorTimer[i]++;
            if (actorTimer[i] == 1) {
                ResetStatusIcon();
                AddScore(10000);
            }
        }
    } else {
        h2 += CountHitsByPlayerShots(0xd, 0x10, 9, 0x10);
        h2 += CountHitsByPlayerShots(0xf, 0x20, 5, 0xc);
        if (h2 != 0) {
            h2 = 1;
            StartSound(0x12);
        }
        if (drawPageNumber != 0) StartSound(0x1b);
        if (laserDronesLeft == 0) {
            actorHP[i] += h2;
            if (actorHP[i] >= difficulty * 20) {
                actorHP[i] = 0;
                actorDeathState[i] = 1;
                actorTimer[i] = 0;
                bossSideGunsOn = 0;
            }
            if (actorVariant[i] == 1) SpawnBoss3FighterWaves();
            if (actorVariant[i] == 2) SpawnBoss3Mines();
            if (actorVariant[i] == 3) {
                UpdateBoss3Cannons();
                UpdateBoss3Guns();
            }
            h1 += CountHitsByPlayerShots(gunPodLeftX, gunPodY, 0, 0x18);
            h1 += CountHitsByPlayerShots(gunPodRightX, gunPodY, 0, 0x18);
            if (h1 != 0) StartSound(0x12);
            bossFrame++;
            if (bossFrame == 4) bossFrame = 0;
        }
    }
}

/* end of module 2D41 */
