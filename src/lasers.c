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
LASERS AND GUNS

Laser turrets and gates, gun pods and spawners.

Included by unit3.c (module 2D41); see there.
*/

/* 24180 [sub_24180, medium]: set the number of laser drones to destroy
   (laserDronesLeft) to 8 */
void SetLaserDroneCount(void)
{
    laserDronesLeft = 8;
}

/* 24186 [sub_24186, medium]: laser turret beam */
void UpdateLaserShot(register int16 i)
{
    byte dx = 0, dy = 0, w = 0, h = 0, stop = 0;

    if (actorRate[i] == 1 && drawPageNumber) stop = 1;
    switch (actorStep[i]) {
    case 0: case 1:
        dx = 0; dy = 0; w = 1; h = 16;
        DrawSprite(actorTile[i], actorX[i], actorY[i]);
        break;
    case 2: case 3:
        dx = 1; dy = 0; w = 3; h = 16;
        DrawSprite(actorTile[i] + 20, actorX[i] - 1, actorY[i]);
        DrawSprite(actorTile[i] + 21, actorX[i] + 1, actorY[i]);
        break;
    case 4: case 5:
        dx = 1; dy = 8; w = 3; h = 30;
        DrawSprite2x2(actorTile[i] + 2, actorX[i] - 1, actorY[i] - 8);
        break;
    case 6: case 7:
        dx = 1; dy = 6; w = 3; h = 20;
        DrawSprite2x2(actorTile[i] + 4, actorX[i] - 1, actorY[i] - 8);
        break;
    case 8:
        actorClass[i] = 0;
        break;
    }
    actorStep[i]++;
    if (CountHitsByPlayerShots(actorX[i] - dx, actorY[i] - dy, w, h)) StartSound(7);
    if (IsTouchingPlayer(actorX[i] - dx, actorY[i] - dy, w, h)) isPlayerHit = isPlayerHit;
    if (!SB_IsVocPlaying()) StartSound(0x18);
    if (!stop) {
        /* "-= 1"/"+= 1": TC shares the code of case bodies written the same way */
        switch (actorVariant[i]) {
        case 3: case 7: actorX[i]++; break;
        case 2: case 8: if (drawPageNumber) actorX[i]++; break;
        case 10: case 16: if (drawPageNumber) actorX[i]--; break;
        case 11: case 15: actorX[i]--; break;
        case 12: case 13: case 14: actorX[i] -= 1; break;
        case 4: case 5: case 6: actorX[i] += 1; break;
        }
    }
    if (!stop) {
        switch (actorVariant[i]) {
        case 6: case 12: actorY[i] += 4; break;
        case 7: case 8: case 9: case 10: case 11: actorY[i] += 8; break;
        case 1: case 2: case 3: case 15: case 16: case 17: actorY[i] -= 8; break;
        case 4: case 14: actorY[i] -= 4; break;
        }
    }
}

/* 2445C [sub_2445c, medium]: laser turret drone */
void UpdateLaserDrone(register int16 i)
{
    byte hits = 0, dir = 0;

    DrawSprite(actorTile[i] + actorStep[i], actorX[i], actorY[i]);
    hits = CountHitsByPlayerShots(actorX[i], actorY[i], 1, 16);
    actorHP[i] -= hits;
    if (actorHP[i] < 1) {
        actorClass[i] = 0;
        NewExplosion(actorX[i], actorY[i] + 8, 0x60);
        laserDronesLeft--;
    } else if (hits) {
        StartSound(0x12);
    }
    if (actorTimer[i] > 18) {
        dir = DirectionToPlayer16(actorX[i], actorY[i] - 8);
        FireEnemyBullet(actorX[i] + 1, actorY[i], dir);
        actorTimer[i] = 0;
    } else {
        actorTimer[i]++;
    }
    actorY[i] += frontScrollSpeed;
    actorStep[i]++;
    if (actorStep[i] > 3) actorStep[i] = 0;
}

/* 2457E [sub_2457e, medium]: draw the laser generator at x, y */
void DrawLaserGenerator(register int16 x, register int16 y)
{
    byte c = 0, r = 0, hits = 0;

    hits += CountHitsByPlayerShots(x + 1, y, 0, 0x18);
    hits += CountHitsByPlayerShots(x + 2, y, 1, 0x36);
    hits += CountHitsByPlayerShots(x + 4, y, 0, 0x18);
    if (hits) StartSound(7);
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 3; c++) {
            DrawBackdropTile(drawPageNumber * 3 + c + r * 20 + 0x50, c * 2 + x, r * 16 + y);
        }
    }
    if (!SB_IsVocPlaying()) StartSound(0x18);
}

/* 24669 [sub_24669, medium]: laser gate (two generators) */
void UpdateLaserGate(register int16 i)
{
    DrawLaserGenerator(0, actorY[i] - 48);
    DrawLaserGenerator(0x1e, actorY[i] - 48);
    DrawBackdropTile(0x5a, 2, actorY[i] - 96);
    DrawBackdropTile(0x5b, 4, actorY[i] - 96);
    DrawBackdropTile(0x6e, 0x1e, actorY[i] - 96);
    DrawBackdropTile(0x6f, 0x20, actorY[i] - 96);
    DrawBackdropTile(0x56, 0x0a, actorY[i] - 160);
    DrawBackdropTile(0x6a, 0x0a, actorY[i] - 144);
    DrawBackdropTile(0x56, 0x19, actorY[i] - 160);
    DrawBackdropTile(0x6a, 0x19, actorY[i] - 144);
    if (IsTouchingPlayer(actorX[i] - 2, actorY[i] - 48, 0, 0x18) ||
        IsTouchingPlayer(actorX[i], actorY[i] - 48, 1, 0x36) ||
        IsTouchingPlayer(actorX[i] + 2, actorY[i] - 48, 0, 0x18)) isPlayerHit = isPlayerHit;
    if (IsTouchingPlayer(actorX[i] + 0x1c, actorY[i] - 48, 0, 0x18) ||
        IsTouchingPlayer(actorX[i] + 0x1e, actorY[i] - 48, 1, 0x36) ||
        IsTouchingPlayer(actorX[i] + 0x20, actorY[i] - 48, 0, 0x18)) isPlayerHit = isPlayerHit;
    actorY[i] += frontScrollSpeed;
    if (bossLevelState == 2) {
        actorClass[i] = 0;
        bossSideGunsOn = 1;
    }
}

/* 248A1 [sub_248a1, low]: sweeping laser gate */
void UpdateBossSweepLasers(void)
{
    byte j = 0, hits = 0;

    hits += CountHitsByPlayerShots(2, sweepLaserY, 3, 16);
    hits += CountHitsByPlayerShots(0x1e, sweepLaserY, 3, 16);
    if (hits) StartSound(0x12);
    if (drawPageNumber) {
        switch (sweepLaserScript[sweepLaserScriptPos]) {
        case 1: sweepLaserIsMoving = 1; break;
        case 2: sweepLaserIsMoving = 0; break;
        case 3: sweepLaserEmittersOn = 1; break;
        case 4: sweepLaserEmittersOn = 0; break;
        case 5: sweepLaserBeamOn = 1; break;
        case 6: sweepLaserBeamOn = 0; break;
        case 20: sweepLaserScriptPos = 0; break;
        }
        sweepLaserScriptPos++;
    }
    if (sweepLaserEmittersOn == 1) {
        DrawBackdropTile(drawPageNumber + 0x44, 6, sweepLaserY);
        DrawBackdropTile(drawPageNumber + 0x44, 0x1c, sweepLaserY);
        StartSound(0x16);
    }
    if (sweepLaserBeamOn == 1) {
        for (j = 6; j < 30; j += 4) {
            DrawBackdropTile(drawPageNumber + 0x46, j, sweepLaserY);
            DrawBackdropTile(!drawPageNumber + 0x46, j + 2, sweepLaserY);
        }
        StartSound(0x16);
        if (IsTouchingPlayer(6, sweepLaserY, 0x17, 16)) isPlayerHit = isPlayerHit;
        if (CountHitsByPlayerShots(6, sweepLaserY, 0x17, 16)) StartSound(0x12);
    }
    if (sweepLaserIsMoving) {
        sweepLaserY += sweepLaserStep;
        if (sweepLaserY < 0x60) sweepLaserStep = 1;
        if (sweepLaserY > 0x90) sweepLaserStep = 0xff;
    }
}

/* 24A91 [sub_24a91, low]: twin gun pods */
void UpdateBossGunPods(void)
{
    byte hits = 0;

    hits += CountHitsByPlayerShots(gunPodLeftX, gunPodY, 0, 0x18);
    hits += CountHitsByPlayerShots(gunPodRightX, gunPodY, 0, 0x18);
    if (hits) StartSound(0x12);
    if (drawPageNumber) {
        switch (gunPodScript[gunPodScriptPos]) {
        case 1: gunPodsMoving = 1; break;
        case 2: gunPodsMoving = 0; break;
        case 3: gunPodFrame = 1; break;
        case 4: gunPodFrame = 0; break;
        case 5:
            StartSound(5);
            FireEnemyBullet(gunPodLeftX, gunPodY + 0x20, 8);
            DrawBackdropTile(0x43, gunPodLeftX, gunPodY + 0x18);
            FireEnemyBullet(gunPodRightX, gunPodY + 0x20, 8);
            DrawBackdropTile(0x43, gunPodRightX, gunPodY + 0x18);
            break;
        case 6:
            NewActor(4, 0x24, 0x1e, 0x16, 5, 0x0a, 0x8c, 0, 0x0b, 0x64, 1, 1, 1, 0);
            break;
        case 20: gunPodScriptPos = 0; break;
        }
        gunPodScriptPos++;
    }
    if (gunPodsMoving) {
        gunPodLeftX += gunPodLeftStep;
        if (gunPodLeftX < 13) gunPodLeftStep = 1;
        if (gunPodLeftX > 22) gunPodLeftStep = 0xff;
    }
    if (gunPodsMoving) {
        gunPodRightX += gunPodRightStep;
        if (gunPodRightX < 13) gunPodRightStep = 1;
        if (gunPodRightX > 22) gunPodRightStep = 0xff;
    }
}

/* 24C63 [sub_24c63, low]: three laser generators */
void UpdateBossGenerators(void)
{
    if (drawPageNumber) {
        switch (generatorScript[generatorScriptPos]) {
        case 1: generatorGlow1 = !generatorGlow1; break;
        case 2: generatorGlow3 = !generatorGlow3; break;
        case 4: generatorOn1 = !generatorOn1; break;
        case 5: generatorOn3 = !generatorOn3; break;
        case 7: generatorGlow1 = !generatorGlow1;
        case 3: generatorGlow2 = !generatorGlow2; break;
        case 8: generatorOn1 = !generatorOn1;
        case 6: generatorOn2 = !generatorOn2; break;
        case 20: generatorScriptPos = generatorScriptArg[generatorScriptPos]; break;
        }
        generatorScriptPos++;
    }
    if (generatorGlow1 == 1) DrawBackdropTile(drawPageNumber + 0x48, 0x0a, 0x50);
    if (generatorGlow3 == 1) DrawBackdropTile(drawPageNumber + 0x48, 0x11, 0x40);
    if (generatorGlow2 == 1) DrawBackdropTile(drawPageNumber + 0x48, 0x18, 0x50);
    if (generatorOn1 == 1) {
        DrawLaserGenerator(8, 0x50);
        if (IsTouchingPlayer(9, 0x50, 0, 0x18) || IsTouchingPlayer(0x0a, 0x50, 1, 0x36) ||
            IsTouchingPlayer(0x0c, 0x50, 0, 0x18)) isPlayerHit = isPlayerHit;
    }
    if (generatorOn3 == 1) {
        DrawLaserGenerator(0x0f, 0x40);
        if (IsTouchingPlayer(0x10, 0x50, 0, 0x18) || IsTouchingPlayer(0x11, 0x50, 1, 0x36) ||
            IsTouchingPlayer(0x13, 0x50, 0, 0x18)) isPlayerHit = isPlayerHit;
    }
    if (generatorOn2 == 1) {
        DrawLaserGenerator(0x16, 0x50);
        if (IsTouchingPlayer(0x17, 0x50, 0, 0x18) || IsTouchingPlayer(0x18, 0x50, 1, 0x36) ||
            IsTouchingPlayer(0x1a, 0x50, 0, 0x18)) isPlayerHit = isPlayerHit;
    }
}

/* 24ED6 [sub_24ed6, low]: three turrets */
void UpdateBossTurrets(void)
{
    byte dir = 0;

    if (drawPageNumber) {
        switch (turretScript[turretScriptPos]) {
        case 1: turretOn1 = !turretOn1; break;
        case 2: turretOn3 = !turretOn3; break;
        case 3: turretOn2 = !turretOn2; break;
        case 4:
            dir = DirectionToPlayer16(0x0a, 0x4c) + 1;
            NewActor(8, 0x4c, 0x12, dir, 0, 0, 0x32e, 0, 0, 0, 0, 2, 0, 0);
            break;
        case 5:
            dir = DirectionToPlayer16(0x11, 0x3c) + 1;
            NewActor(0x0f, 0x3c, 0x12, dir, 0, 0, 0x32e, 0, 0, 0, 0, 2, 0, 0);
            break;
        case 6:
            dir = DirectionToPlayer16(0x18, 0x4c) + 1;
            NewActor(0x16, 0x4c, 0x12, dir, 0, 0, 0x32e, 0, 0, 0, 0, 2, 0, 0);
            break;
        case 20: turretScriptPos = 0; break;
        }
        turretScriptPos++;
    }
    if (turretOn1 == 1) DrawBackdropTile(drawPageNumber + 0x48, 0x0a, 0x50);
    if (turretOn3 == 1) DrawBackdropTile(drawPageNumber + 0x48, 0x11, 0x40);
    if (turretOn2 == 1) DrawBackdropTile(drawPageNumber + 0x48, 0x18, 0x50);
}

/* 2509E [sub_2509e, medium]: spawner (every 21 frames) */
void SpawnBossFighterWaves(void)
{
    if (fighterWaveTimer >= 21) {
        switch (fighterWaveScript[fighterWaveScriptPos]) {
        case 1: NewActor(0, 0x34, 0x1e, 0x25, 5, 0x0a, 0x35c, 0, 0x0b, 0x64, 1, 1, 1, 0); break;
        case 2: NewActor(4, 0x24, 0x1e, 0x25, 5, 0x0a, 0x35c, 0, 0x0b, 0x64, 1, 1, 1, 0); break;
        case 3: NewActor(0x16, 0x24, 0x1e, 0x22, 5, 0x0a, 0x35c, 0, 0x0b, 0x64, 1, 1, 1, 0); break;
        case 4: NewActor(0x1a, 0x34, 0x1e, 0x22, 5, 0x0a, 0x35c, 0, 0x0b, 0x64, 1, 1, 1, 0); break;
        case 20: fighterWaveScriptPos = 0; break;
        }
        fighterWaveScriptPos++;
        fighterWaveTimer = 0;
    }
    fighterWaveTimer++;
}

/* 251DA [sub_251da, medium]: spawner (every 3 frames) */
void SpawnBossDrones(void)
{
    if (droneSpawnTimer >= 3) {
        switch (droneScript[droneScriptPos]) {
        case 1: NewActor(2, 0x34, 4, 1, 4, 1, 0xc0, 0, 0x0b, 7, 0x64, 2, 3, 0); break;
        case 2: NewActor(6, 0x24, 4, 1, 4, 1, 0xc0, 0, 0x0b, 7, 0x64, 2, 2, 0); break;
        case 3: NewActor(0x18, 0x24, 4, 1, 4, 1, 0xc0, 0, 0x0b, 7, 0x64, 2, 2, 0); break;
        case 4: NewActor(0x1c, 0x34, 4, 1, 4, 1, 0xc0, 0, 0x0b, 7, 0x64, 2, 3, 0); break;
        case 20: droneScriptPos = 0; break;
        }
        droneScriptPos++;
        droneSpawnTimer = 0;
    }
    droneSpawnTimer++;
}

/* 2532A [sub_2532a, low]: four guns */
void UpdateBossGuns(void)
{
    byte pad, dir, a = 0, b = 0, c = 0, d = 0;

    if (bossGunTimer >= 5) {
        switch (bossGunScript[bossGunScriptPos]) {
        case 1: a = 1; break;
        case 2: b = 1; break;
        case 5: a = 1;
        case 4: d = 1; break;
        case 6: b = 1;
        case 3: c = 1; break;
        case 20: bossGunScriptPos = 0; break;
        }
        bossGunScriptPos++;
        bossGunTimer = 0;
        if (a == 1) {
            dir = DirectionToPlayer16(3, 0x34);
            FireEnemyBullet(4, 0x34, dir);
        }
        if (b == 1) {
            dir = DirectionToPlayer16(7, 0x24);
            FireEnemyBullet(8, 0x24, dir);
        }
        if (c == 1) {
            dir = DirectionToPlayer16(0x1a, 0x24);
            FireEnemyBullet(0x1b, 0x24, dir);
        }
        if (d == 1) {
            dir = DirectionToPlayer16(0x1e, 0x34);
            FireEnemyBullet(0x1f, 0x34, dir);
        }
    }
    bossGunTimer++;
}
