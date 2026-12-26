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
BOSSES

Movement scripts, the end boss, the episode bosses, the mid boss and the twin
bosses.

Included by unit3.c (module 2D41); see there.
*/

/* 20A64 [sub_20a64, medium]: clear statusIconKind and put the default icon back in the
   status panel */
void ResetStatusIcon(void)
{
    statusIconKind = 20;
    outport(0x3ce, 0x105);
    DrawStatusIcon(9, 1, 0x0b, 1);
    outport(0x3ce, 5);
}

/* 20AA2 [sub_20aa2, high]: step actor i along a movement script */
void StepActorAlongPath(register int16 i, byte *path)
{
again:
    switch (path[actorTimer[i]]) {
    case 1:
        actorY[i] -= 4;
        break;
    case 2:
        actorX[i]++;
        actorY[i] -= 4;
        break;
    case 3:
        actorX[i]++;
        break;
    case 4:
        actorX[i]++;
        actorY[i] += 4;
        break;
    case 5:
        actorY[i] += 4;
        break;
    case 6:
        actorX[i]--;
        actorY[i] += 4;
        break;
    case 7:
        actorX[i]--;
        break;
    case 8:
        actorX[i]--;
        actorY[i] -= 4;
        break;
    case 20:
        actorTimer[i] = path[actorTimer[i] + 1];
        goto again;
    }
    actorTimer[i]++;
}

/* 20B5E [sub_20b5e, low]: falling two-tile object */
void UpdateFallingBomb(register int16 i)
{
    if (actorVariant[i] == 1) {
        DrawSprite(actorTile[i] + drawPageNumber, actorX[i], actorY[i] - 16);
        DrawSprite(actorTile[i] + drawPageNumber + 20, actorX[i], actorY[i]);
    } else {
        DrawBackdropTile(drawPageNumber + 0x3a, actorX[i], actorY[i] - 16);
        DrawBackdropTile(drawPageNumber + 0x4e, actorX[i], actorY[i]);
    }
    if (CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 1, 32)) StartSound(7);
    if (IsTouchingPlayer(actorX[i], actorY[i] - 16, 1, 32)) isPlayerHit = isPlayerHit;  /* gives the lone "mov ax,[isPlayerHit]" */
    actorY[i] += 8;
    if (actorY[i] > 0xca) actorClass[i] = 0;
}

/* 20C7B [sub_20c7b, high]: reset the end boss state and spawn it (type 13,
   class 2) */
void SpawnEndBoss(void)
{
    endBossBodyFrame = 0;
    endBossCoreFrame = 0;
    endBossIsOpen = 0;
    endBossGunTile1 = 0;
    endBossGunTile2 = 0;
    endBossGunTile3 = 0;
    endBossGunTile4 = 0;
    endBossBaseTile = 0;
    endBossUnusedFlag = 0;
    endBossCoreLift = 0;
    endBossCoreTileOffset = 0;
    endBossThrustersOn = 1;
    endBossIsMoving = 1;
    endBossStunTimer = 0;
    NewActor(0x0c, 0, 0x0d, 1, 0, 0, 0, 0, 0x0b, 7, 5000, 2, 0, 0);
}

/* 20CF3 [sub_20cf3, medium]: draw the end boss */
void DrawEndBoss(register int16 i)
{
    byte off = 0;

    DrawBackdropTile(endBossBodyFrame + 0x50, actorX[i] - endBossIsOpen, actorY[i] - 48);
    DrawBackdropTile(endBossBodyFrame + 0x51, actorX[i] + 2 - endBossIsOpen, actorY[i] - 48);
    DrawBackdropTile(endBossBodyFrame + 0x64, actorX[i] - endBossIsOpen, actorY[i] - 32);
    DrawBackdropTile(endBossBodyFrame + 0x65, actorX[i] + 2 - endBossIsOpen, actorY[i] - 32);
    DrawBackdropTile(endBossBodyFrame + 0x79, actorX[i] + 2 - endBossIsOpen, actorY[i] - 16);
    DrawBackdropTile(endBossBodyFrame + 0x52, actorX[i] + endBossIsOpen + 4, actorY[i] - 48);
    DrawBackdropTile(endBossBodyFrame + 0x53, actorX[i] + endBossIsOpen + 6, actorY[i] - 48);
    DrawBackdropTile(endBossBodyFrame + 0x66, actorX[i] + endBossIsOpen + 4, actorY[i] - 32);
    DrawBackdropTile(endBossBodyFrame + 0x67, actorX[i] + endBossIsOpen + 6, actorY[i] - 32);
    DrawBackdropTile(endBossBodyFrame + 0x7a, actorX[i] + endBossIsOpen + 4, actorY[i] - 16);
    DrawBackdropTile(endBossGunTile1 + 0x78, actorX[i] - endBossIsOpen, actorY[i] - 16);
    DrawBackdropTile(endBossGunTile2 + 0x8d, actorX[i] + 2 - endBossIsOpen, actorY[i]);
    DrawBackdropTile(endBossGunTile3 + 0x8e, actorX[i] + endBossIsOpen + 4, actorY[i]);
    DrawBackdropTile(endBossGunTile4 + 0x7b, actorX[i] + endBossIsOpen + 6, actorY[i] - 16);
    DrawBackdropTile(endBossBaseTile + 0x8c, actorX[i] - endBossIsOpen, actorY[i]);
    DrawBackdropTile(endBossBaseTile + 0x8f, actorX[i] + endBossIsOpen + 6, actorY[i]);
    if (endBossIsOpen == 1) {
        DrawBackdropTile(endBossCoreFrame + endBossCoreTileOffset + 0xa0, actorX[i] + 3, actorY[i] - 48 - endBossCoreLift);
        DrawBackdropTile(endBossCoreFrame + endBossCoreTileOffset + 0xb4, actorX[i] + 3, actorY[i] - 32 - endBossCoreLift);
        DrawBackdropTile(endBossCoreFrame + endBossCoreTileOffset + 0xc8, actorX[i] + 3, actorY[i] - 16 - endBossCoreLift);
        DrawBackdropTile(endBossCoreFrame + endBossCoreTileOffset + 0xdc, actorX[i] + 3, actorY[i] - endBossCoreLift);
    }
    if (endBossThrustersOn == 1 && actorDeathState[i] == 0) {
        if (episode == 2) off = 2;
        DrawBackdropTile(drawPageNumber + 0x2e, actorX[i] + off, actorY[i] - 80);
        DrawBackdropTile(drawPageNumber + 0x42, actorX[i] + off, actorY[i] - 64);
        DrawBackdropTile(drawPageNumber + 0x2e, actorX[i] + 6 - off, actorY[i] - 80);
        DrawBackdropTile(drawPageNumber + 0x42, actorX[i] + 6 - off, actorY[i] - 64);
        if (!SB_IsVocPlaying()) StartSound(0x18);
    }
    if (episode == 2 && epBossThrustersOn != 1 && !SB_IsVocPlaying()) StartSound(0x19);
}

/* 211E6 [sub_211e6, medium]: end boss */
void UpdateEndBoss(register int16 i)
{
    byte hits = 0, total = 0;

    if (actorDeathState[i] == 1) {
        endBossCoreTileOffset = 0;
        DrawEndBoss(i);
        NEW_EXPLOSION_AT_RANDOM(actorX[i] + rand() % 9 - 1, actorY[i] + 8 - rand() % 32, 0x12);
        if (endBossStunTimer > 0) {
            endBossStunTimer--;
            if (endBossStunTimer == 0) actorDeathState[i] = 0;
        } else {
            actorTimer[i]++;
            if (actorTimer[i] == 40) isBossDefeated = 1;
            if (actorTimer[i] == 1) {
                ResetStatusIcon();
                AddScore(5000);
            }
        }
        return;
    }

    endBossGunDir1 = DirectionToPlayer16(actorX[i] - endBossIsOpen, actorY[i] - 8);
    if (endBossGunDir1 < 9) endBossGunDir1 = 8;
    if (endBossGunDir1 > 15) endBossGunDir1 = 14;
    endBossGunDir2 = DirectionToPlayer16(actorX[i] + 2 - endBossIsOpen, actorY[i]);
    if (endBossGunDir2 < 7) endBossGunDir2 = 6;
    if (endBossGunDir2 > 13) endBossGunDir2 = 12;
    endBossGunDir3 = DirectionToPlayer16(actorX[i] + endBossIsOpen + 3, actorY[i]);
    if (endBossGunDir3 < 5) endBossGunDir3 = 4;
    if (endBossGunDir3 > 11) endBossGunDir3 = 10;
    endBossGunDir4 = DirectionToPlayer16(actorX[i] + endBossIsOpen + 6, actorY[i] - 8);
    if (endBossGunDir4 < 3) endBossGunDir4 = 2;
    if (endBossGunDir4 > 9) endBossGunDir4 = 8;
    endBossGunTile1 = endBossGunDir1 / 2 - 4;
    endBossGunTile1 = endBossGunTile1 * 4;
    endBossGunTile2 = endBossGunDir2 / 2 - 3;
    endBossGunTile2 = endBossGunTile2 * 4;
    endBossGunTile3 = endBossGunDir3 / 2 - 2;
    endBossGunTile3 = endBossGunTile3 * 4;
    endBossGunTile4 = endBossGunDir4 / 2 - 1;
    endBossGunTile4 = endBossGunTile4 * 4;
    DrawEndBoss(i);

    if (actorHP[i] > difficulty * 10 && endBossIsOpen == 1) {
        hits = CountHitsByPlayerShots(actorX[i] + 3, actorY[i] - 48, 1, 0x40);
        if (hits) {
            NewExplosion(actorX[i] + 3, actorY[i] - 16, 0x60);
            hits = 1;
        }
        actorHP[i] += hits;
        if (actorHP[i] > difficulty * 14) {
            actorDeathState[i] = 1;
            endBossCoreTileOffset = 0;
            actorTimer[i] = 0;
            NEW_EXPLOSION_AT_RANDOM(actorX[i] + rand() % 9 - 1, actorY[i] + 8 - rand() % 32, 0x12);
        }
        total += CountHitsByPlayerShots(actorX[i] - 1, actorY[i] - 48, 1, 0x30);
        total += CountHitsByPlayerShots(actorX[i] + 1, actorY[i] - 48, 1, 0x40);
        total += CountHitsByPlayerShots(actorX[i] + 5, actorY[i] - 48, 1, 0x40);
        total += CountHitsByPlayerShots(actorX[i] + 7, actorY[i] - 48, 1, 0x30);
        if (total) StartSound(0x12);
        if (IsTouchingPlayer(actorX[i] - 1, actorY[i] - 48, 1, 0x30) ||
            IsTouchingPlayer(actorX[i] + 1, actorY[i] - 48, 5, 0x40) ||
            IsTouchingPlayer(actorX[i] + 7, actorY[i] - 48, 1, 0x30)) isPlayerHit = isPlayerHit;
    } else {
        hits += CountHitsByPlayerShots(actorX[i], actorY[i] - 48, 1, 0x30);
        hits += CountHitsByPlayerShots(actorX[i] + 2, actorY[i] - 48, 3, 0x40);
        hits += CountHitsByPlayerShots(actorX[i] + 6, actorY[i] - 48, 1, 0x30);
        if (hits) {
            hits = 1;
            StartSound(0x12);
        }
        if (IsTouchingPlayer(actorX[i], actorY[i] - 48, 1, 0x30) ||
            IsTouchingPlayer(actorX[i] + 2, actorY[i] - 48, 3, 0x40) ||
            IsTouchingPlayer(actorX[i] + 6, actorY[i] - 48, 1, 0x30)) isPlayerHit = isPlayerHit;
    }
    if (actorHP[i] < difficulty * 10 + 1) {
        actorHP[i] += hits;
        if (actorHP[i] > difficulty * 10) {
            endBossStunTimer = 30;
            actorDeathState[i] = 1;
            NewExplosion(actorX[i] + 1 - endBossIsOpen, actorY[i], 0x60);
            NewExplosion(actorX[i] + endBossIsOpen + 5, actorY[i], 0x60);
        }
    }
    if (drawPageNumber) {
        switch (endBossScripts[episode - 1][actorStep[i]]) {
        case 1:
            FireEnemyBullet(actorX[i] - endBossIsOpen, actorY[i] - 8, endBossGunDir1);
            break;
        case 2:
            FireEnemyBullet(actorX[i] + 2 - endBossIsOpen, actorY[i], endBossGunDir2);
            break;
        case 3:
            FireEnemyBullet(actorX[i] + endBossIsOpen + 4, actorY[i], endBossGunDir3);
            break;
        case 4:
            FireEnemyBullet(actorX[i] + endBossIsOpen + 6, actorY[i] - 8, endBossGunDir4);
            break;
        case 5: endBossBaseTile = 4; break;
        case 6: endBossBaseTile = 0; break;
        case 7: endBossUnusedFlag = 4; break;
        case 8: endBossUnusedFlag = 0; break;
        case 9: endBossIsMoving = 1; break;
        case 10: endBossIsMoving = 0; break;
        case 11: endBossIsOpen = 1; break;
        case 12: endBossIsOpen = 0; break;
        case 13:
            endBossCoreLift = 9;
            endBossCoreTileOffset = 0;
            StartSound(0x14);
            NewActor(actorX[i] + 1, actorY[i], 0x0e, 0, 0, 0, 0x3a, 0, 0, 0, 0, 2, 0, 0);
            break;
        case 14: endBossThrustersOn = 1; break;
        case 15: endBossThrustersOn = 0; break;
        case 16:
            NewActor(actorX[i] - 1 - endBossIsOpen, actorY[i], 0x0c, 1, 1, 2, 0x213, 0, 0, 0, 500, 2, 0, 0);
            break;
        case 17:
            NewActor(actorX[i] + endBossIsOpen + 4, actorY[i], 0x0c, 1, 1, 2, 0x213, 0, 0, 0, 500, 2, 0, 0);
            break;
        case 18:
            FireEnemyBullet(actorX[i] + 2 - endBossIsOpen, actorY[i], endBossGunDir2);
            FireEnemyBullet(actorX[i] + endBossIsOpen + 4, actorY[i], endBossGunDir3);
            break;
        case 19:
            FireEnemyBullet(actorX[i] - endBossIsOpen, actorY[i] - 8, endBossGunDir1);
            FireEnemyBullet(actorX[i] + endBossIsOpen + 6, actorY[i] - 8, endBossGunDir4);
            break;
        case 20:
            if (actorHP[i] < difficulty * 10 + 1) actorStep[i] = 0;
            break;
        case 21:
            actorStep[i] = 0;
            break;
        }
        actorStep[i]++;
    }
    if (endBossIsMoving == 1) StepActorAlongPath(i, endBossPaths[episode - 1]);
    if (endBossCoreLift < 5) endBossCoreTileOffset = 4;
    else endBossCoreTileOffset = 0;
    if (endBossCoreLift) endBossCoreLift--;
    endBossBodyFrame += 4;
    if (endBossBodyFrame > 12) endBossBodyFrame = 0;
    endBossCoreFrame++;
    if (endBossCoreFrame > 3) endBossCoreFrame = 0;
}

/* 21B05 [sub_21b05, low]: rising two-tile object */
void UpdateRisingObject(register int16 i)
{
    if (IsAreaOnScreen(actorX[i], actorY[i] - 16, 1, 32)) {
        DrawBackdropTile(actorTile[i], actorX[i], actorY[i] - 16);
        DrawBackdropTile(actorTile[i] + 20, actorX[i], actorY[i]);
        if (actorVariant[i] == 1) actorX[i]++;
        else actorX[i]--;
        actorY[i] -= 2;
    } else {
        actorClass[i] = 0;
    }
}

/* 21BA8 [sub_21ba8, high]: reset the episode boss state and spawn it (type 15,
   class 2) */
void SpawnEpisodeBoss(void)
{
    epBossBodyFrame = 0;
    epBossThrustersOn = 1;
    epBossIsMoving = 1;
    epBossMouthTile = 0;
    epBossMouthStep = 0;
    epBossHatchState = 0;
    epBossGunTile1 = 0;
    epBossGunTile2 = 0;
    epBossGunTile3 = 0;
    epBossGunTile4 = 0;
    epBossGunDir1 = 0;
    epBossGunDir2 = 0;
    epBossGunDir3 = 0;
    epBossGunDir4 = 0;
    epBossHatchFrame = 0;
    epBossHatchTile = 0;
    epBossPhase = 0;
    epBossPathPhase = 0;
    NewActor(0x0b, 0, 0x0f, 1, 0, 0, 0, 0, 0x0b, 7, 5000, 2, 0, 0);
}

/* 21C34 [sub_21c34, medium]: draw the episode 1-3 boss */
void DrawEpisodeBoss(register int16 i)
{
    DrawBackdropTile(epBossBodyFrame + 0x64, actorX[i], actorY[i] - 32);
    DrawBackdropTile(epBossBodyFrame + 0x51, actorX[i] + 2, actorY[i] - 48);
    DrawBackdropTile(epBossBodyFrame + 0x65, actorX[i] + 2, actorY[i] - 32);
    DrawBackdropTile(epBossBodyFrame + 0x79, actorX[i] + 2, actorY[i] - 16);
    DrawBackdropTile(epBossBodyFrame + 0x8d, actorX[i] + 2, actorY[i]);
    DrawBackdropTile(epBossBodyFrame + 0x52, actorX[i] + 4, actorY[i] - 48);
    DrawBackdropTile(epBossBodyFrame + 0x66, actorX[i] + 4, actorY[i] - 32);
    DrawBackdropTile(epBossBodyFrame + 0x8e, actorX[i] + 4, actorY[i]);
    DrawBackdropTile(epBossBodyFrame + 0x53, actorX[i] + 6, actorY[i] - 48);
    DrawBackdropTile(epBossBodyFrame + 0x67, actorX[i] + 6, actorY[i] - 32);
    DrawBackdropTile(epBossBodyFrame + 0x7b, actorX[i] + 6, actorY[i] - 16);
    DrawBackdropTile(epBossBodyFrame + 0x8f, actorX[i] + 6, actorY[i]);
    DrawBackdropTile(epBossBodyFrame + 0x68, actorX[i] + 8, actorY[i] - 32);
    if (episode != 3) {
        DrawBackdropTile(epBossGunTile1 + 0x50, actorX[i], actorY[i] - 48);
        DrawBackdropTile(epBossGunTile2 + 0x54, actorX[i] + 8, actorY[i] - 48);
    } else {
        DrawBackdropTile(epBossBodyFrame + 0x50, actorX[i], actorY[i] - 48);
        DrawBackdropTile(epBossBodyFrame + 0x54, actorX[i] + 8, actorY[i] - 48);
    }
    DrawBackdropTile(epBossGunTile3 + 0x8c, actorX[i], actorY[i]);
    DrawBackdropTile(epBossGunTile4 + 0x90, actorX[i] + 8, actorY[i]);
    if (epBossHatchState == 0) {
        DrawBackdropTile(0x38, actorX[i], actorY[i] - 32);
        DrawBackdropTile(0x4c, actorX[i], actorY[i] - 16);
        DrawBackdropTile(0x39, actorX[i] + 8, actorY[i] - 32);
        DrawBackdropTile(0x4d, actorX[i] + 8, actorY[i] - 16);
    } else {
        DrawBackdropTile(epBossHatchFrame + 0x78, actorX[i], actorY[i] - 16);
        DrawBackdropTile(epBossHatchTile + 0x7c, actorX[i] + 8, actorY[i] - 16);
    }
    if (epBossThrustersOn == 1 && episode != 3) {
        DrawBackdropTile(drawPageNumber + 0x3a, actorX[i] + 4, actorY[i] - 80);
        DrawBackdropTile(drawPageNumber + 0x4e, actorX[i] + 4, actorY[i] - 64);
        if (!SB_IsVocPlaying()) StartSound(0x18);
    }
    if (epBossThrustersOn == 1 && episode == 3) {
        DrawBackdropTile(drawPageNumber + 0x3a, actorX[i], actorY[i] - 80);
        DrawBackdropTile(drawPageNumber + 0x4e, actorX[i], actorY[i] - 64);
        DrawBackdropTile(drawPageNumber + 0x3a, actorX[i] + 8, actorY[i] - 80);
        DrawBackdropTile(drawPageNumber + 0x4e, actorX[i] + 8, actorY[i] - 64);
        if (!SB_IsVocPlaying()) StartSound(0x18);
    }
    if (epBossThrustersOn != 1 && !SB_IsVocPlaying()) StartSound(0x19);
    DrawBackdropTile(epBossMouthTile + 0x7a, actorX[i] + 4, actorY[i] - 16);
}

/* 22179 [sub_22179, medium]: episode 1-3 boss */
void UpdateEpisodeBoss(register int16 i)
{
    byte hits = 0;

    if (actorDeathState[i] == 1) {
        DrawEpisodeBoss(i);
        if (actorVariant[i] == 4) {
            epBossThrustersOn = 0;
            actorTimer[i]++;
            if (actorTimer[i] == 40) isBossDefeated = 1;
            if (actorTimer[i] == 1) {
                ResetStatusIcon();
                AddScore(10000);
            }
        }
        if (actorVariant[i] == 2) {
            actorTimer[i]++;
            if (actorTimer[i] > 10) {
                actorTimer[i] = 0;
                actorDeathState[i] = 0;
            }
        } else {
            NEW_EXPLOSION_AT_RANDOM(actorX[i] + rand() % 11 - 1, actorY[i] + 8 - rand() % 32, 0x12);
        }
        if (actorVariant[i] == 1) epBossBodyFrame += 5;
        if (epBossBodyFrame > 15) epBossBodyFrame = 0;
        if (actorVariant[i] == 1 && drawPageNumber) {
            epBossThrustersOn = 1;
            if (actorX[i] > 13) actorX[i]--;
            if (actorX[i] < 13) actorX[i]++;
            if (actorY[i] > 0) actorY[i] -= 4;
            if (actorX[i] == 13 && actorY[i] == 0) {
                actorVariant[i] = 2;
                epBossPhase = 1;
                actorStep[i] = 0;
                epBossPathPhase = 1;
                actorTimer[i] = 0;
            }
        }
        return;
    }

    epBossGunDir1 = DirectionToPlayer16(actorX[i], actorY[i] - 40);
    if (epBossGunDir1 < 9) epBossGunDir1 = 8;
    if (epBossGunDir1 > 15) epBossGunDir1 = 14;
    epBossGunDir2 = DirectionToPlayer16(actorX[i] + 9, actorY[i] - 40);
    if (epBossGunDir2 < 3) epBossGunDir2 = 2;
    if (epBossGunDir2 > 9) epBossGunDir2 = 8;
    epBossGunDir3 = DirectionToPlayer16(actorX[i], actorY[i]);
    if (epBossGunDir3 < 7) epBossGunDir3 = 6;
    if (epBossGunDir3 > 13) epBossGunDir3 = 12;
    epBossGunDir4 = DirectionToPlayer16(actorX[i] + 9, actorY[i]);
    if (epBossGunDir4 < 5) epBossGunDir4 = 4;
    if (epBossGunDir4 > 11) epBossGunDir4 = 10;
    epBossGunTile1 = epBossGunDir1 / 2 - 4;
    epBossGunTile1 = epBossGunTile1 * 5;
    epBossGunTile2 = epBossGunDir2 / 2 - 1;
    epBossGunTile2 = epBossGunTile2 * 5;
    epBossGunTile3 = epBossGunDir3 / 2 - 3;
    epBossGunTile3 = epBossGunTile3 * 5;
    epBossGunTile4 = epBossGunDir4 / 2 - 2;
    epBossGunTile4 = epBossGunTile4 * 5;
    if (epBossMouthStep) epBossMouthStep++;
    epBossMouthTile = epBossMouthAnim[epBossMouthStep];
    if (epBossMouthAnim[epBossMouthStep] == 25) {
        epBossMouthStep = 0;
        epBossMouthTile = 0;
    }
    if (epBossMouthAnim[epBossMouthStep] == 20) {
        if (episode != 2) NewActor(actorX[i] + 2, actorY[i] - 24, 4, 1, 4, 1, 0xc0, 0, 0x0b, 7, 400, 2, 0x14, 0);
        if (episode == 2) NewActor(actorX[i] + 2, actorY[i] - 24, 0x0c, 1, 2, 2, 0x214, 0, 0, 0, 500, 2, 0, 0);
        epBossMouthTile = 15;
    }
    DrawEpisodeBoss(i);

    if (actorHP[i] > difficulty * 15 - 1 && actorVariant[i] == 4 && epBossMouthTile == 15) {
        hits += CountHitsByPlayerShots(actorX[i] + 4, actorY[i] - 16, 1, 0x10);
        if (hits) {
            NewExplosion(actorX[i] + 4, actorY[i] - 16, 0x60);
            hits = 1;
        }
        actorHP[i] += hits;
        if (actorHP[i] > difficulty * 20 - 1) {
            actorDeathState[i] = 1;
            actorTimer[i] = 0;
        }
    }
    hits += CountHitsByPlayerShots(actorX[i], actorY[i] - 48, 1, 0x40);
    hits += CountHitsByPlayerShots(actorX[i] + 4, actorY[i] - 48, 1, 0x30);
    hits += CountHitsByPlayerShots(actorX[i] + 8, actorY[i] - 48, 1, 0x40);
    if (hits) {
        hits = 1;
        StartSound(0x12);
    }
    if (actorHP[i] < difficulty * 10) {
        if (hits) NewExplosion(actorX[i] + 4, actorY[i] - 16, 0x60);
        actorHP[i] += hits;
        if (actorHP[i] > difficulty * 10 - 1) {
            actorHP[i] = difficulty * 15;
            actorDeathState[i] = 1;
        }
    }
    if (IsTouchingPlayer(actorX[i], actorY[i] - 48, 1, 0x2e) ||
        IsTouchingPlayer(actorX[i] + 4, actorY[i] - 48, 5, 0x30) ||
        IsTouchingPlayer(actorX[i] + 8, actorY[i] - 48, 1, 0x40)) isPlayerHit = isPlayerHit;

    if (actorVariant[i] == 2 || actorVariant[i] == 3) {
        epBossBodyFrame += 5;
        if (epBossBodyFrame > 15) epBossBodyFrame = 0;
        if (actorVariant[i] == 3) {
            epBossThrustersOn = 0;
            actorTimer[i]++;
            if (actorTimer[i] == 10) {
                epBossHatchState = 1;
                NewExplosion(actorX[i] + 1, actorY[i] - 24, 0x60);
                NewExplosion(actorX[i] + 8, actorY[i] - 24, 0x60);
                NewActor(actorX[i] - 2, actorY[i] - 16, 2, 0, 0, 0, 0x35, 0, 0, 0, 0, 3, 0, 0);
                NewActor(actorX[i] + 6, actorY[i] - 16, 2, 1, 0, 0, 0x36, 0, 0, 0, 0, 3, 0, 0);
            }
            if (actorTimer[i] > 25) {
                epBossHatchFrame += 5;
                if (epBossHatchFrame > 15) epBossHatchFrame = 0;
                epBossHatchTile = epBossHatchFrame;
            }
            if (actorTimer[i] > 35) {
                actorTimer[i] = 0;
                actorVariant[i] = 4;
                epBossIsMoving = 0;
            }
        }
        if (actorVariant[i] == 2) {
            actorY[i] += 4;
            if (actorY[i] > 0x50) actorVariant[i] = 3;
        }
        return;
    }

    if (drawPageNumber) {
        switch (epBossScripts[episode - 1][epBossPhase][actorStep[i]]) {
        case 1:
            FireEnemyBullet(actorX[i], actorY[i] - 40, epBossGunDir1);
            break;
        case 2:
            FireEnemyBullet(actorX[i] + 9, actorY[i] - 40, epBossGunDir2);
            break;
        case 3:
            FireEnemyBullet(actorX[i], actorY[i], epBossGunDir3);
            break;
        case 4:
            FireEnemyBullet(actorX[i] + 9, actorY[i], epBossGunDir4);
            break;
        case 5: epBossIsMoving = 1; break;
        case 6: epBossIsMoving = 0; break;
        case 7: epBossThrustersOn = 1; break;
        case 8: epBossThrustersOn = 0; break;
        case 9: epBossHatchState = 0; break;
        case 10: epBossHatchState = 1; break;
        case 11: epBossHatchState = 2; break;
        case 12:
            StartSound(5);
            FireEnemyBullet(actorX[i] + 1, actorY[i] + 8, 8);
            FireEnemyBullet(actorX[i] + 8, actorY[i] + 8, 8);
            DrawBackdropTile(0x37, actorX[i] + 1, actorY[i]);
            DrawBackdropTile(0x37, actorX[i] + 8, actorY[i]);
            break;
        case 13: epBossMouthStep = 1; break;
        case 20: actorStep[i] = 0; break;
        case 21: actorStep[i] = 8; break;
        }
        actorStep[i]++;
    }
    if (epBossIsMoving == 1) {
        if (epBossPathPhase == 0) StepActorAlongPath(i, epBossPaths0[episode - 1]);
        if (epBossPathPhase == 1) StepActorAlongPath(i, epBossPaths1[episode - 1]);
    }
    epBossBodyFrame += 5;
    if (epBossBodyFrame > 15) epBossBodyFrame = 0;
    if (epBossHatchState == 1) {
        epBossHatchFrame += 5;
        if (epBossHatchFrame > 15) epBossHatchFrame = 0;
        epBossHatchTile = epBossHatchFrame;
    }
}

/* 22B0E [sub_22b0e, medium]: falling mine */
void UpdateFallingMine(register int16 i)
{
    byte hits = 0;

    DrawBackdropTile(drawPageNumber + 0x3a, actorX[i], actorY[i] - 16);
    DrawBackdropTile(drawPageNumber + 0x4e, actorX[i], actorY[i]);
    DrawSprite(0x1c1, actorX[i], actorY[i] - 32);
    hits = CountHitsByPlayerShots(actorX[i], actorY[i] - 16, 0, 0x1c);
    actorHP[i] -= hits;
    if (actorHP[i] < 1) {
        actorClass[i] = 0;
        NewExplosion(actorX[i], actorY[i], 0x62);
        AddScore(200);
    } else if (hits) {
        StartSound(7);
    }
    if (IsTouchingPlayer(actorX[i], actorY[i] - 16, 0, 0x18)) isPlayerHit = isPlayerHit;
    actorY[i] += 4;
    if (actorY[i] > 0xca) actorClass[i] = 0;
}

/* 22C43 [sub_22c43, high]: reset the mid boss state and spawn it (type 3,
   class 3) */
void SpawnMidBoss(void)
{
    midBossBodyFrame = 0;
    midBossTopFrame = 0;
    midBossIsMoving = 1;
    midBossGunTile1 = 0;
    midBossGunTile2 = 0;
    midBossGunTile3 = 0;
    midBossGunDir1 = 0;
    midBossGunDir2 = 0;
    midBossGunDir3 = 0;
    midBossLauncher1 = 0;
    midBossLauncher2 = 0;
    midBossLauncher3 = 0;
    midBossLauncher4 = 0;
    NewActor(0x0b, 0, 3, 1, 0, 0, 0, 0, 0, 0, 5000, 3, 0, 0);
}

/* 22CB0 [sub_22cb0, medium]: draw the episode 1-2 mid boss */
void DrawMidBoss(register int16 i)
{
    byte c = 0, r = 0;

    if (midBossLauncher1 < 6) {
        DrawBackdropTile(0x3a, actorX[i] + 2, actorY[i] - 24);
        DrawBackdropTile(0x4e, actorX[i] + 2, actorY[i] - 8);
    }
    if (midBossLauncher2 < 6 && episode == 1) {
        DrawBackdropTile(0x3a, actorX[i] + 3, actorY[i] - 20);
        DrawBackdropTile(0x4e, actorX[i] + 3, actorY[i] - 4);
    }
    if (midBossLauncher3 < 6 && episode == 1) {
        DrawBackdropTile(0x3a, actorX[i] + 6, actorY[i] - 20);
        DrawBackdropTile(0x4e, actorX[i] + 6, actorY[i] - 4);
    }
    if (midBossLauncher4 < 6) {
        DrawBackdropTile(0x3a, actorX[i] + 7, actorY[i] - 24);
        DrawBackdropTile(0x4e, actorX[i] + 7, actorY[i] - 8);
    }
    DrawBackdropTile(midBossGunTile1 + 0x50, actorX[i] + 2, actorY[i] - 16);
    DrawBackdropTile(midBossGunTile2 + 0x42, actorX[i] + 4, actorY[i]);
    DrawBackdropTile(midBossGunTile3 + 0x64, actorX[i] + 6, actorY[i] - 16);
    for (r = 0; r < 4; r++) {
        for (c = 0; c < 5; c++) {
            DrawBackdropTile(r * 20 + c + midBossBodyFrame + 0xa0, actorX[i] + c * 2, actorY[i] + r * 16 - 48);
        }
    }
    DrawBackdropTile(midBossTopFrame + 0x78, actorX[i] + 4, actorY[i] - 80);
    DrawBackdropTile(midBossTopFrame + 0x8c, actorX[i] + 4, actorY[i] - 64);
}

/* 22F43 [sub_22f43, medium]: episode 1-2 mid boss */
void UpdateMidBoss(register int16 i)
{
    byte hits = 0;

    if (actorDeathState[i] == 1) {
        NEW_EXPLOSION_AT_RANDOM(actorX[i] + rand() % 11 - 1, actorY[i] + 8 - rand() % 32, 0x12);
        if (actorVariant[i] == 2) {
            actorTimer[i]++;
            if (actorTimer[i] > 30) {
                NewExplosion(actorX[i] + 3, actorY[i] + 16, 0x60);
                NewExplosion(actorX[i] + 6, actorY[i] + 16, 0x60);
                NewExplosion(actorX[i] + 1, actorY[i], 0x18c);
                NewExplosion(actorX[i] + 8, actorY[i], 0x18c);
                actorClass[i] = 0;
                SpawnTwinBosses();
                return;
            }
        }
        DrawMidBoss(i);
        if (actorVariant[i] == 1 && drawPageNumber) {
            if (actorX[i] > 13) actorX[i]--;
            if (actorX[i] < 13) actorX[i]++;
            if (actorY[i] > 0x54) actorY[i] -= 4;
            if (actorY[i] < 0x54) actorY[i] += 4;
            if (actorX[i] == 13 && actorY[i] == 0x54) {
                actorVariant[i] = 2;
                actorTimer[i] = 0;
            }
        }
        midBossBodyFrame += 5;
        if (midBossBodyFrame > 15) midBossBodyFrame = 0;
        return;
    }

    midBossGunDir1 = DirectionToPlayer16(actorX[i], actorY[i] - 8);
    if (midBossGunDir1 < 9) midBossGunDir1 = 8;
    if (midBossGunDir1 > 15) midBossGunDir1 = 14;
    midBossGunDir2 = DirectionToPlayer16(actorX[i] + 4, actorY[i]);
    if (midBossGunDir2 < 5) midBossGunDir2 = 4;
    if (midBossGunDir2 > 13) midBossGunDir2 = 12;
    midBossGunDir3 = DirectionToPlayer16(actorX[i] + 8, actorY[i] - 8);
    if (midBossGunDir3 < 3) midBossGunDir3 = 2;
    if (midBossGunDir3 > 9) midBossGunDir3 = 8;
    midBossGunTile1 = midBossGunDir1 / 2 - 4;
    midBossGunTile1 = midBossGunTile1;
    midBossGunTile2 = midBossGunDir2 / 2 - 2;
    midBossGunTile2 = midBossGunTile2;
    midBossGunTile3 = midBossGunDir3 / 2 - 1;
    midBossGunTile3 = midBossGunTile3;
    DrawMidBoss(i);

    if (midBossLauncher1 == 0 && actorX[i] + 2 > playerX - 1 && actorX[i] + 2 < playerX + 3) {
        midBossLauncher1 = 40;
        StartSound(6);
        NewActor(actorX[i], actorY[i] - 8, 0x10, 0, 0, 2, 0, 0, 0, 0, 0, 2, 0, 0);
    }
    if (midBossLauncher1 > 0) midBossLauncher1--;
    if (episode == 1 && midBossLauncher2 == 0 && actorX[i] + 3 > playerX - 1 && actorX[i] + 3 < playerX + 3) {
        midBossLauncher2 = 40;
        StartSound(6);
        NewActor(actorX[i] + 1, actorY[i] - 4, 0x10, 0, 0, 2, 0, 0, 0, 0, 0, 2, 0, 0);
    }
    if (midBossLauncher2 > 0) midBossLauncher2--;
    if (episode == 1 && midBossLauncher3 == 0 && actorX[i] + 6 > playerX - 1 && actorX[i] + 6 < playerX + 3) {
        midBossLauncher3 = 40;
        StartSound(6);
        NewActor(actorX[i] + 4, actorY[i] - 4, 0x10, 0, 0, 2, 0, 0, 0, 0, 0, 2, 0, 0);
    }
    if (midBossLauncher3 > 0) midBossLauncher3--;
    if (midBossLauncher4 == 0 && actorX[i] + 7 > playerX - 1 && actorX[i] + 7 < playerX + 3) {
        midBossLauncher4 = 40;
        StartSound(6);
        NewActor(actorX[i] + 5, actorY[i] - 8, 0x10, 0, 0, 2, 0, 0, 0, 0, 0, 2, 0, 0);
    }
    if (midBossLauncher4 > 0) midBossLauncher4--;

    hits += CountHitsByPlayerShots(actorX[i] + 2, actorY[i] - 16, 5, 0x10);
    hits += CountHitsByPlayerShots(actorX[i] + 4, actorY[i] - 80, 1, 0x60);
    if (hits) {
        hits = 1;
        StartSound(0x12);
    }
    actorHP[i] += hits;
    if (actorHP[i] > difficulty * 10) actorDeathState[i] = 1;
    if (IsTouchingPlayer(actorX[i], actorY[i] - 32, 3, 0x20) ||
        IsTouchingPlayer(actorX[i] + 4, actorY[i] - 80, 1, 0x60) ||
        IsTouchingPlayer(actorX[i] + 6, actorY[i] - 32, 3, 0x20)) isPlayerHit = isPlayerHit;

    if (drawPageNumber) {
        switch (midBossScripts[episode - 1][actorStep[i]]) {
        case 1:
            FireEnemyBullet(actorX[i] + 2, actorY[i] - 8, midBossGunDir1);
            break;
        case 2:
            FireEnemyBullet(actorX[i] + 4, actorY[i] + 8, midBossGunDir2);
            FireEnemyBullet(actorX[i] + 5, actorY[i] + 8, midBossGunDir2);
            break;
        case 3:
            FireEnemyBullet(actorX[i] + 7, actorY[i] - 8, midBossGunDir3);
            break;
        case 4: midBossIsMoving = 1; break;
        case 5: midBossIsMoving = 0; break;
        case 20: actorStep[i] = 0; break;
        }
        actorStep[i]++;
    }
    if (midBossIsMoving == 1) StepActorAlongPath(i, midBossPaths[episode - 1]);
    midBossBodyFrame += 5;
    if (midBossBodyFrame > 15) midBossBodyFrame = 0;
    midBossTopFrame++;
    if (midBossTopFrame > 3) midBossTopFrame = 0;
    if (episode != 3 && !SB_IsVocPlaying()) StartSound(0x19);
}

/* 2367B [sub_2367b, high]: spawn the twin bosses (int: UpdateMidBoss calls it
   undeclared) */
int16 SpawnTwinBosses(void)
{
    twinBossesDown = 0;
    midBossBodyFrame = 0;
    midBossTopFrame = 0;
    midBossIsMoving = 1;
    midBossGunTile1 = 0;
    midBossGunTile2 = 0;
    midBossGunTile3 = 0;
    midBossGunDir1 = 0;
    midBossGunDir2 = 0;
    midBossGunDir3 = 0;
    midBossLauncher1 = 0;
    midBossLauncher2 = 0;
    midBossLauncher3 = 0;
    midBossLauncher4 = 0;
    if (episode == 3) {
        NewActor(0x0b, 0x54, 4, 1, 1, 0, 0, 0, 0, 0, 5000, 3, 0, 0);
        NewActor(0x0f, 0x54, 4, 2, 1, 0, 0, 0, 0, 0, 5000, 3, 0, 0);
    } else {
        NewActor(0x0d, 0x50, 4, 1, 1, 0, 0, 0, 0, 0, 5000, 3, 0, 0);
        NewActor(0x0d, 0x50, 4, 2, 1, 0, 0, 0, 0, 0, 5000, 3, 0, 0);
    }
}

/* 23781 [sub_23781, medium]: draw a twin boss */
void DrawTwinBoss(register int16 i)
{
    byte c = 0, r = 0;

    if (actorVariant[i] == 1) {
        if (episode != 3 && midBossLauncher1 < 6) {
            DrawBackdropTile(0x3a, actorX[i] + 1, actorY[i] - 20);
            DrawBackdropTile(0x4e, actorX[i] + 1, actorY[i] - 4);
        }
        if (episode != 3 && midBossLauncher2 < 6) {
            DrawBackdropTile(0x3a, actorX[i] + 4, actorY[i] - 20);
            DrawBackdropTile(0x4e, actorX[i] + 4, actorY[i] - 4);
        }
        if (episode != 3) DrawBackdropTile(midBossGunTile1 + 0x54, actorX[i] + 2, actorY[i]);
        else if (midBossLauncher1 < 6) DrawBackdropTile(midBossBodyFrame / 3 + 0x54, actorX[i] + 2, actorY[i]);
        else DrawBackdropTile(0x58, actorX[i] + 2, actorY[i]);
    }
    if (actorVariant[i] == 2) {
        if (episode != 3 && midBossLauncher3 < 6) {
            DrawBackdropTile(0x3a, actorX[i] + 1, actorY[i] - 20);
            DrawBackdropTile(0x4e, actorX[i] + 1, actorY[i] - 4);
        }
        if (episode != 3 && midBossLauncher4 < 6) {
            DrawBackdropTile(0x3a, actorX[i] + 4, actorY[i] - 20);
            DrawBackdropTile(0x4e, actorX[i] + 4, actorY[i] - 4);
        }
        if (episode != 3) DrawBackdropTile(midBossGunTile2 + 0x54, actorX[i] + 2, actorY[i]);
        else if (midBossLauncher3 < 6) DrawBackdropTile(midBossBodyFrame / 3 + 0x54, actorX[i] + 2, actorY[i]);
        else DrawBackdropTile(0x58, actorX[i] + 2, actorY[i]);
    }
    for (r = 0; r < 3; r++) {
        for (c = 0; c < 3; c++) {
            DrawBackdropTile(r * 20 + c + midBossBodyFrame + 0x6c, actorX[i] + c * 2, actorY[i] + r * 16 - 32);
        }
    }
    DrawBackdropTile(midBossBodyFrame + 0x59, actorX[i] + 2, actorY[i] - 48);
}

/* 23A8E [sub_23a8e, medium]: twin boss */
void UpdateTwinBoss(register int16 i)
{
    byte n = 0;

    if (actorDeathState[i] == 2) {
        NEW_EXPLOSION_AT_RANDOM(actorX[i] + rand() % 7 - 1, actorY[i] + 8 - rand() % 16, 0x12);
        DrawTwinBoss(i);
        actorY[i] -= 2;
        if (twinBossesDown != 2) {
            if (actorY[i] <= 0) actorClass[i] = 0;
        } else {
            actorTimer[i]++;
            if (actorTimer[i] == 40) isBossDefeated = 1;
            if (actorTimer[i] == 2) {
                ResetStatusIcon();
                AddScore(15000);
            }
        }
        return;
    }
    if (actorVariant[i] == 1) {
        midBossGunDir1 = DirectionToPlayer16(actorX[i] + 3, actorY[i]);
        if (midBossGunDir1 < 5) midBossGunDir1 = 4;
        if (midBossGunDir1 > 12) midBossGunDir1 = 12;
        midBossGunTile1 = midBossGunDir1 / 2 - 2;
        midBossGunTile1 = midBossGunTile1;
    }
    if (actorVariant[i] == 2) {
        midBossGunDir2 = DirectionToPlayer16(actorX[i] + 3, actorY[i]);
        if (midBossGunDir2 < 5) midBossGunDir2 = 4;
        if (midBossGunDir2 > 12) midBossGunDir2 = 12;
        midBossGunTile2 = midBossGunDir2 / 2 - 2;
        midBossGunTile2 = midBossGunTile2;
    }
    DrawTwinBoss(i);
    if (actorDeathState[i] == 0) {
        if (actorVariant[i] == 2) midBossBodyFrame += 3;
        if (midBossBodyFrame > 9) midBossBodyFrame = 0;
        actorTimer[i]++;
        if (actorTimer[i] >= 20) {
            if (actorVariant[i] == 1) actorX[i]--;
            if (actorX[i] < 3) {
                actorDeathState[i] = 1;
                actorTimer[i] = 35;
            }
            if (actorVariant[i] == 2) actorX[i]++;
            if (actorX[i] > 27) {
                actorDeathState[i] = 1;
                actorTimer[i] = 62;
                actorStep[i] = 6;
            }
        }
        return;
    }
    if (actorVariant[i] == 1) {
        if (midBossLauncher1 == 0 && actorX[i] + 1 > playerX - 1 && actorX[i] + 1 < playerX + 3) {
            midBossLauncher1 = 40;
            if (episode != 3) {
                StartSound(6);
                NewActor(actorX[i] - 1, actorY[i] - 4, 0x10, 0, 0, 2, 0, 0, 0, 0, 0, 2, 0, 0);
            } else {
                StartSound(0x14);
                NewActor(actorX[i], actorY[i], 0x0e, 1, 0, 0, 0x4c, 0, 0, 0, 0, 2, 0, 0);
            }
        }
        if (midBossLauncher1 > 0) midBossLauncher1--;
        if (episode != 3 && midBossLauncher2 == 0 && actorX[i] + 4 > playerX - 1 && actorX[i] + 4 < playerX + 3) {
            midBossLauncher2 = 40;
            StartSound(6);
            NewActor(actorX[i] + 2, actorY[i] - 4, 0x10, 0, 0, 2, 0, 0, 0, 0, 0, 2, 0, 0);
        }
        if (midBossLauncher2 > 0) midBossLauncher2--;
    }
    if (actorVariant[i] == 2) {
        if (midBossLauncher3 == 0 && actorX[i] + 1 > playerX - 1 && actorX[i] + 1 < playerX + 3) {
            midBossLauncher3 = 40;
            if (episode != 3) {
                StartSound(6);
                NewActor(actorX[i] - 1, actorY[i] - 4, 0x10, 0, 0, 2, 0, 0, 0, 0, 0, 2, 0, 0);
            } else {
                StartSound(0x14);
                NewActor(actorX[i], actorY[i], 0x0e, 1, 0, 0, 0x4c, 0, 0, 0, 0, 2, 0, 0);
            }
        }
        if (midBossLauncher3 > 0) midBossLauncher3--;
        if (episode != 3 && midBossLauncher4 == 0 && actorX[i] + 4 > playerX - 1 && actorX[i] + 4 < playerX + 3) {
            midBossLauncher4 = 40;
            StartSound(6);
            NewActor(actorX[i] + 2, actorY[i] - 4, 0x10, 0, 0, 2, 0, 0, 0, 0, 0, 2, 0, 0);
        }
        if (midBossLauncher4 > 0) midBossLauncher4--;
    }
    n += CountHitsByPlayerShots(actorX[i] + 1, actorY[i] - 16, 3, 0x10);
    n += CountHitsByPlayerShots(actorX[i] + 2, actorY[i] - 48, 1, 0x40);
    if (n) {
        n = 1;
        StartSound(0x12);
    }
    actorHP[i] += n;
    if (actorHP[i] > difficulty * 10) {
        actorDeathState[i] = 2;
        twinBossesDown++;
        actorTimer[i] = 0;
    }
    if (IsTouchingPlayer(actorX[i], actorY[i] - 16, 1, 0x18) ||
        IsTouchingPlayer(actorX[i] + 2, actorY[i] - 48, 1, 0x40) ||
        IsTouchingPlayer(actorX[i] + 4, actorY[i] - 16, 1, 0x18)) isPlayerHit = isPlayerHit;
    n = 0;
    if (drawPageNumber) {
        if (actorVariant[i] == 1) n = midBossGunDir1;
        else n = midBossGunDir2;
        switch (twinBossScripts[episode - 1][actorStep[i]]) {
        case 1:
            FireEnemyBullet(actorX[i] + 2, actorY[i] + 8, n);
            FireEnemyBullet(actorX[i] + 3, actorY[i] + 8, n);
            break;
        case 2: actorRate[i] = 1; break;
        case 3: actorRate[i] = 0; break;
        case 20: actorStep[i] = 0; break;
        }
        actorStep[i]++;
    }
    if (actorRate[i] == 1) StepActorAlongPath(i, twinBossPaths[episode - 1]);
    if (actorVariant[i] == 2 || twinBossesDown) {
        midBossBodyFrame += 3;
        if (midBossBodyFrame > 9) midBossBodyFrame = 0;
    }
    if (episode != 3 && !SB_IsVocPlaying()) StartSound(0x19);
}
