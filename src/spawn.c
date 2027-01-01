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
 * Module 3727 (linear 27271-2A9CB): actor creation and the map-actor spawner.
 * The spawner's ~250 cases were generated from the disassembly with
 * ../../tools/genspawn.py and the special cases written by hand.
 */
#include "stryker.h"

/* 27271 */
void NewActor(int16 x, int16 y, byte type, byte a4, byte a5, int16 a6, int16 a7, int16 a8,
    int16 a9, byte a10, int16 a11, byte actor_class, byte a13, byte a14)
{
    int16 i;

    for (i = 0; i < 40; i++) {
        if (actorClass[i] == 0) {
            SDL_ONLY(SceneObject(SCENE_ACTOR, i, actorX[i], actorY[i]);)
            actorX[i] = x + 2;
            actorY[i] = y;
            actorType[i] = type;
            actorVariant[i] = a4;
            actorRate[i] = a5;
            actorHP[i] = a6;
            actorTile[i] = a7;
            actorTile2[i] = a8;
            actorTile3[i] = a9;
            actorExplosion[i] = a10;
            actorScore[i] = a11;
            actorClass[i] = actor_class;
            actorWidth[i] = a13;
            actorHeight[i] = a14;
            actorDeathState[i] = 0;
            actorDir[i] = 0;
            actorTimer[i] = 0;
            actorAnimFrame[i] = 0;
            actorStep[i] = 0;
            SDL_ONLY(SceneNewObject(SCENE_ACTOR, i);)
            lastActor = i;
            i = 40;

            if (actor_class == 1) {
                switch (type) {
                case 27: case 28: case 29: case 31: case 32: case 33: case 34: case 35:
                case 38: case 41: case 42: case 43:
                    enemyTotal++;
                    break;
                case 39: case 40:
                    enemyTotal += 2;
                }
            }
            if (actor_class == 2 || actor_class == 11) {
                switch (type) {
                case 1: case 2: case 3: case 4: case 5: case 10: case 11: case 12:
                case 13: case 15: case 16: case 17:
                    enemyTotal++;
                }
            }
            if (actor_class == 3) {
                switch (type) {
                case 3: case 4:
                    enemyTotal++;
                }
            }
        }
    }
}

/* 273DE [sub_273de, high]: update the class 9 actors (on the back layer) */
void UpdateBackLayerActors(void)
{
    int16 i;

    for (i = 0; i < 40; i++) {
        if (actorClass[i] == 9) {
            SDL_ONLY(SceneObject(SCENE_ACTOR, i, actorX[i], actorY[i]);)
            switch (actorType[i]) {
            case 2:
                UpdateBackTrackVehicle(i);
                break;
            case 3:
                UpdatePendingBackVehicle(i);
                break;
            }
        }
    }
}

/* 27416 [sub_27416, medium]: update the class 10 actors (carriers) */
void UpdateCarrierActors(void)
{
    int16 i;

    for (i = 0; i < 40; i++) {
        if (actorClass[i] == 10) {
            SDL_ONLY(SceneObject(SCENE_ACTOR, i, actorX[i], actorY[i]);)
            switch (actorType[i]) {
            case 1:
                UpdateCarrier(i);
                break;
            }
        }
    }
}

/* 2743F [sub_2743f, medium]: update the class 1 actors (on the front layer) */
void UpdateGroundActors(void)
{
    int16 i;

    for (i = 0; i < 40; i++) {
        if (actorClass[i] == 1) {
            SDL_ONLY(SceneObject(SCENE_ACTOR, i, actorX[i], actorY[i]);)
            switch (actorType[i]) {
            case 18: case 19: case 20: case 21:
                UpdateInvulnerableObject(i);
                break;
            case 26:
                UpdateArmoredBlock(i);
                break;
            case 27:
                UpdateGunEmplacement(i);
                break;
            case 28:
                UpdateGunBattery(i);
                break;
            case 29:
                UpdateWallTurret(i);
                break;
            case 30:
                UpdateEnemyGenerator(i);
                break;
            case 31:
                UpdateCyclingTurret(i);
                break;
            case 32:
                UpdateHoverGun(i);
                break;
            case 33:
                UpdateWideHoverGun(i);
                break;
            case 34:
                UpdateLauncherTurret(i);
                break;
            case 35:
                UpdateMovingGroundTarget(i);
                break;
            case 36:
                UpdateWaitingRocket(i);
                break;
            case 37:
                UpdateRocket(i);
                break;
            case 38:
                UpdatePostBeam(i);
                break;
            case 39:
                UpdateTank(i);
                break;
            case 40:
                UpdatePendingTank(i);
                break;
            case 41:
                UpdateTrackVehicle(i);
                break;
            case 42:
                UpdatePendingVehicle(i);
                break;
            case 43:
                UpdateLaserDrone(i);
                break;
            case 44:
                UpdateLaserGate(i);
                break;
            case 45:
                UpdateBossGate(i);
                break;
            case 46:
                UpdateBoss3Gate(i);
                break;
            /* 27587: [22, 23, 24, 25] */
            }
        }
    }
}

/* 27592 [sub_27592, low]: update the class 11 actors (drawn below the class 2
   air actors) */
void UpdateLowAirActors(void)
{
    int16 i;

    for (i = 0; i < 40; i++) {
        if (actorClass[i] == 11) {
            SDL_ONLY(SceneObject(SCENE_ACTOR, i, actorX[i], actorY[i]);)
            switch (actorType[i]) {
            case 6: case 7: case 8: case 9:
                UpdateInvulnerableObject(i);
                break;
            case 11:
                UpdateAmbushMissile(i);
                break;
            case 12:
                UpdateBurstMine(i);
                break;
            case 14:
                UpdateFallingBomb(i);
                break;
            case 18:
                UpdateLaserShot(i);
                break;
            /* 275ff: [10, 13, 15, 16, 17] */
            }
        }
    }
}

/* 27607 [sub_27607, medium]: update the class 2 actors */
void UpdateAirActors(void)
{
    int16 i;

    for (i = 0; i < 40; i++) {
        if (actorClass[i] == 2) {
            SDL_ONLY(SceneObject(SCENE_ACTOR, i, actorX[i], actorY[i]);)
            switch (actorType[i]) {
            case 1: case 2:
                UpdatePathEnemy(i);
                break;
            case 3:
                UpdatePowerUp(i);
                break;
            case 4:
                UpdateHomingDrone(i);
                break;
            case 5:
                UpdateDivingDrone(i);
                break;
            case 6: case 7: case 8: case 9:
                UpdateInvulnerableObject(i);
                break;
            case 10:
                UpdateTurret(i);
                break;
            case 11:
                UpdateAmbushMissile(i);
                break;
            case 12:
                UpdateBurstMine(i);
                break;
            case 13:
                UpdateEndBoss(i);
                break;
            case 14:
                UpdateFallingBomb(i);
                break;
            case 15:
                UpdateEpisodeBoss(i);
                break;
            case 16:
                UpdateFallingMine(i);
                break;
            case 17:
                UpdateBoss(i);
                break;
            case 18:
                UpdateLaserShot(i);
                break;
            case 19:
                UpdateCollectible(i);
                break;
            case 20:
                UpdateLauncherShip(i);
                break;
            case 21:
                UpdateBoss2(i);
                break;
            case 22:
                UpdateBoss3(i);
                break;
            }
        }
    }
}

/* 2771E [sub_2771e, medium]: update the class 3 actors (drawn over the
   player) */
void UpdateOverlayActors(void)
{
    int16 i;

    for (i = 0; i < 40; i++) {
        if (actorClass[i] == 3) {
            SDL_ONLY(SceneObject(SCENE_ACTOR, i, actorX[i], actorY[i]);)
            switch (actorType[i]) {
            case 1:
                UpdateOverlayObject(i);
                break;
            case 2:
                UpdateRisingObject(i);
                break;
            case 3:
                UpdateMidBoss(i);
                break;
            case 4:
                UpdateTwinBoss(i);
                break;
            case 5:
                UpdateFallingObject(i);
                break;
            }
        }
    }
}


/* 27781 */
void SpawnMapActor(int16 type, int16 x, int16 y)
{
    register int16 i = 0;

    if (powerLevel == 0) return;
    switch (type) {
        case 1:
            for (; i < 10; i++) {
                if (turrets[i].active == 0) {
                    turrets[i].x = x;
                    turrets[i].y = y;
                    turrets[i].active = 1;
                    turrets[i].timer = 30;
                    i = 10;
                }
            }
            break;
        case 2:
            NewActor(x, 0, 30, 1, 5, 10, 80, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 3:
            NewActor(x, 0, 30, 2, 5, 10, 100, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 4:
            NewActor(x, 0, 30, 3, 5, 10, 120, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 5:
            NewActor(x, 0, 30, 4, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 6:
            NewActor(x, 0, 35, 2, 1, 2, 70, 78, 11, 15, 100, 1, 1, 16);
            break;
        case 7:
            NewActor(x, 0, 35, 2, 2, 2, 71, 78, 11, 15, 100, 1, 1, 16);
            break;
        case 8:
            NewActor(x, 0, 35, 2, 3, 2, 72, 78, 11, 15, 100, 1, 1, 16);
            break;
        case 9:
            NewActor(x, 0, 35, 2, 4, 2, 74, 78, 11, 15, 100, 1, 1, 16);
            break;
        case 10:
            NewActor(x, 0, 2, 4, 1, 2, 234, 0, 4, 9, 300, 9, 1, 2);
            break;
        case 11:
            NewActor(x, 0, 3, 4, 3, 2, 234, 0, 4, 9, 300, 9, 1, 1);
            break;
        case 12:
            NewActor(x, 0, 2, 4, 1, 2, 113, 0, 4, 9, 300, 9, 1, 2);
            break;
        case 13:
            NewActor(x, 0, 3, 4, 3, 2, 113, 0, 4, 9, 300, 9, 1, 1);
            break;
        case 14: case 15: case 16: case 17:
            if (!miniBossState) {
                miniBossX = x;
                miniBossY = y;
                miniBossState = 1;
                miniBossPathPos = 0;
                miniBossHP = 10;
                miniBossPickupKind = type - 13;
            }
            break;
        case 18:
            NewActor(x, 0, 6, 0, 1, 0, 150, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 19:
            NewActor(x, 0, 7, 0, 2, 0, 150, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 20:
            NewActor(x, 0, 8, 0, 4, 0, 150, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 21:
            NewActor(x, 0, 9, 0, 8, 0, 150, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 22:
            NewActor(x, 0, 2, 4, 1, 2, 93, 0, 4, 9, 300, 9, 1, 2);
            break;
        case 23:
            NewActor(x, 0, 3, 4, 3, 2, 93, 0, 4, 9, 300, 9, 1, 1);
            break;
        case 24:
            NewActor(x, 0, 2, 4, 1, 2, 90, 0, 4, 9, 300, 9, 1, 2);
            break;
        case 25:
            NewActor(x, 0, 3, 4, 3, 2, 90, 0, 4, 9, 300, 9, 1, 1);
            break;
        case 26:
            NewActor(x, 0, 26, 0, frontScrollSpeed, 0, 116, 0, 11, 0, 0, 1, 3, 16);
            break;
        case 27:
            NewActor(x, 0, 27, 2, 35, difficulty + 1, 202, 204, 1, 9, 500, 1, 3, 32);
            break;
        case 28:
            NewActor(x, 0, 27, 1, 35, difficulty + 1, 806, 808, 1, 9, 500, 1, 3, 32);
            break;
        case 29:
            NewActor(x, 0, 27, 2, 30, difficulty + 1, 208, 210, 2, 9, 500, 1, 3, 32);
            break;
        case 30:
            NewActor(x, 0, 29, 3, 25, 2, 460, 460, 400, 9, 500, 1, 3, 32);
            break;
        case 31:
            NewActor(x, 0, 29, 3, 25, 2, 460, 460, 400, 9, 500, 1, 5, 32);
            break;
        case 32:
            NewActor(x, 0, 29, 3, 25, 2, 460, 460, 400, 9, 500, 1, 7, 32);
            break;
        case 33:
            NewActor(x, 0, 29, 3, 25, 1, 222, 224, 400, 9, 500, 1, 3, 32);
            break;
        case 34:
            NewActor(x, 0, 30, 5, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 35:
            NewActor(x, 0, 30, 6, 3, 6, 212, 0, 11, 244, 4, 1, 2, 4);
            break;
        case 36:
            NewActor(x, 0, 30, 7, 5, 15, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 37:
            NewActor(x, 0, 30, 8, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 38:
            NewActor(x, 0, 30, 9, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 39:
            NewActor(x, 0, 30, 10, 10, 12, 140, 0, 11, 100, 1, 1, 1, 8);
            break;
        case 40:
            NewActor(x, 0, 30, 11, 10, 12, 140, 0, 11, 100, 1, 1, 1, 8);
            break;
        case 41:
            NewActor(x, 0, 30, 12, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 42:
            NewActor(x, 0, 30, 13, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 43:
            NewActor(x, 0, 30, 14, 5, 6, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 44:
            NewActor(x, 0, 30, 15, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 45:
            NewActor(x, 0, 30, 16, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 46:
            NewActor(x, 0, 30, 17, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 47:
            NewActor(x, 0, 30, 18, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 48:
            NewActor(x, 0, 30, 19, 5, 20, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 49:
            NewActor(x, 0, 30, 20, 5, 12, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 50:
            NewActor(x, 0, 30, 21, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 51:
            NewActor(x, 0, 30, 22, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 52:
            NewActor(x, 0, 30, 23, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 53:
            NewActor(x, 0, 30, 24, 5, 16, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 54:
            NewActor(x, 0, 30, 25, 5, 12, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 55:
            NewActor(x, 0, 30, 26, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 56:
            NewActor(x, 0, 30, 27, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 57:
            NewActor(x, 0, 30, 28, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 58:
            NewActor(x, 0, 30, 29, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 59:
            NewActor(x, 0, 30, 30, 5, 20, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 60:
            NewActor(x, 0, 30, 31, 5, 10, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 61:
            NewActor(x, 0, 30, 32, 5, 8, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 62:
            NewActor(x, 0, 30, 33, 5, 20, 140, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 63:
            actorScore[lastActor] = 1;
            break;
        case 64:
            actorScore[lastActor] = 2;
            break;
        case 65:
            actorScore[lastActor] = 3;
            break;
        case 66:
            actorScore[lastActor] = 4;
            break;
        case 67:
            actorScore[lastActor] = 100;
            break;
        case 68:
            actorScore[lastActor] = 200;
            break;
        case 69:
            actorScore[lastActor] = 300;
            break;
        case 70:
            actorScore[lastActor] = 400;
            break;
        case 71:
            actorScore[lastActor] = 500;
            break;
        case 72:
            actorScore[lastActor] = 600;
            break;
        case 73:
            actorScore[lastActor] = 700;
            break;
        case 74:
            actorScore[lastActor] = 800;
            break;
        case 75:
            actorScore[lastActor] = 900;
            break;
        case 76:
            actorScore[lastActor] = 1000;
            break;
        case 81:
            NewActor(x, 0, 29, 1, 25, 1, 0, 0, 400, 9, 400, 1, 1, 16);
            break;
        case 82:
            NewActor(x, 0, 29, 1, 25, 2, 0, 0, 420, 9, 400, 1, 3, 16);
            break;
        case 83:
            NewActor(x, 0, 29, 1, 25, 2, 0, 0, 402, 9, 400, 1, 3, 32);
            break;
        case 84:
            NewActor(x, 0, 29, 2, 25, 3, 0, 0, 400, 9, 400, 1, 5, 32);
            break;
        case 85:
            NewActor(x, 0, 29, 3, 25, 3, 0, 0, 402, 9, 400, 1, 7, 32);
            break;
        case 86:
            NewActor(x, 0, 29, 1, 25, 3, 0, 0, 402, 9, 400, 1, 5, 48);
            break;
        case 87:
            NewActor(x, 0, 29, 1, 25, 3, 0, 0, 402, 9, 400, 1, 7, 64);
            break;
        case 88:
            NewActor(x, 0, 29, 0, 25, 2, 0, 0, 400, 9, 400, 1, 1, 32);
            break;
        case 90:
            if (maxShotLimit > shotLimit) {
                NewActor(x, 0, 3, 1, 50, 4, 588, 560, 0, 9, 200, 2, 0, 1);
                break;
            }
        case 94:
            NewActor(x, 0, 3, 5, invulnerableDuration * 3, difficulty + 1, 600, 560, 0, 9, 200, 2, 0, 1);
            break;
        case 91:
            NewActor(x, 0, 3, 2, 100, difficulty + 1, 608, 560, 0, 9, 200, 2, 0, 1);
            break;
        case 92:
            NewActor(x, 0, 3, 3, invulnerableDuration, difficulty + 1, 628, 560, 0, 9, 200, 2, 0, 1);
            break;
        case 93:
            NewActor(x, 0, 3, 4, invulnerableDuration * 2, difficulty + 1, 580, 560, 0, 9, 200, 2, 0, 1);
            break;
        case 95:
            NewActor(x, 0, 3, 6, 1, difficulty + 1, 620, 560, 0, 9, 200, 2, 0, 1);
            break;
        case 96:
            isBossDefeated = 1;
            break;
        case 97:
            actorHeight[lastActor] = 0;
            break;
        case 98:
            isLightning1On = 1;
            break;
        case 99:
            isLightning2On = 1;
            break;
        case 100:
            actorVariant[lastActor] = 0;
            break;
        case 101:
            actorVariant[lastActor] = 1;
            break;
        case 102:
            actorVariant[lastActor] = 2;
            break;
        case 103:
            actorVariant[lastActor] = 3;
            break;
        case 104:
            actorVariant[lastActor] = 4;
            break;
        case 105:
            actorVariant[lastActor] = 5;
            break;
        case 106:
            actorVariant[lastActor] = 6;
            break;
        case 107:
            actorVariant[lastActor] = 7;
            break;
        case 108:
            actorVariant[lastActor] = 8;
            break;
        case 109:
            actorVariant[lastActor] = 9;
            break;
        case 110:
            NewActor(x, 0, 4, 1, 4, 2, 80, 0, 11, 17, 100, 2, 10, 0);
            break;
        case 111:
            NewActor(x, 0, 4, 1, 4, 4, 192, 0, 11, 17, 400, 2, 20, 0);
            break;
        case 112:
            NewActor(x, 0, 4, 1, 4, 4, 192, 0, 11, 17, 400, 1, 2, 0);
            break;
        case 113:
            NewActor(x, 0, 4, 2, 4, 2, 440, 0, 11, 17, 400, 2, 10, 0);
            break;
        case 114:
            NewActor(x, 0, 4, 2, 4, 2, 440, 0, 11, 17, 400, 2, 20, 0);
            break;
        case 115:
            NewActor(x, 0, 4, 2, 4, 2, 440, 0, 11, 17, 400, 2, 1, 0);
            break;
        case 116:
            NewActor(x, 0, 5, 1, 4, 2, 80, 0, 11, 7, 100, 2, 0, 0);
            break;
        case 117:
            NewActor(x, 0, 5, 2, 4, 2, 440, 0, 11, 17, 400, 2, 0, 0);
            break;
        case 118:
            NewActor(x, 0, 5, 3, 4, 2, 416, 0, 11, 17, 400, 2, 0, 0);
            break;
        case 119:
            NewActor(x, 0, 30, 24, 5, 16, 180, 0, 11, 100, 1, 1, 3, 5);
            break;
        case 120:
            NewActor(x, 0, 30, 26, 2, 10, 180, 0, 11, 100, 1, 1, 3, 5);
            break;
        case 121:
            isBackScrollHalved = 1;
            frontScrollSpeed = 1;
            backScrollSpeed = 0;
            break;
        case 122:
            isBackScrollHalved = 0;
            frontScrollSpeed = 2;
            backScrollSpeed = 1;
            break;
        case 123:
            isBackScrollHalved = 0;
            frontScrollSpeed = 4;
            backScrollSpeed = 2;
            break;
        case 124:
            isBackScrollHalved = 0;
            frontScrollSpeed = 6;
            backScrollSpeed = 3;
            break;
        case 125:
            isBackScrollHalved = 0;
            frontScrollSpeed = 8;
            backScrollSpeed = 4;
            break;
        case 126:
            isBackScrollHalved = 0;
            frontScrollSpeed = 10;
            backScrollSpeed = 5;
            break;
        case 127:
            isBackScrollHalved = 0;
            frontScrollSpeed = 12;
            backScrollSpeed = 6;
            break;
        case 128:
            isBackScrollHalved = 0;
            frontScrollSpeed = 14;
            backScrollSpeed = 7;
            break;
        case 129:
            isBackScrollHalved = 0;
            frontScrollSpeed = 16;
            backScrollSpeed = 8;
            break;
        case 130:
            curtainKind = 0;
            curtainColor = 11;
            break;
        case 131:
            curtainKind = 1;
            curtainColor = 8;
            break;
        case 132:
            curtainKind = 2;
            curtainColor = 15;
            break;
        case 133:
            curtainKind = 2;
            curtainColor = 14;
            break;
        case 134:
            curtainKind = 2;
            curtainColor = 11;
            break;
        case 135:
            NewActor(x, 0, 1, 2, 1, 0, 404, 0, 0, 0, 0, 3, 1, 16);
            break;
        case 136:
            NewActor(x, 0, 1, 2, 2, 0, 405, 0, 0, 0, 0, 3, 3, 32);
            break;
        case 137:
            NewActor(x, 0, 1, 2, 3, 0, 407, 0, 0, 0, 0, 3, 7, 32);
            break;
        case 138:
            NewActor(x, 0, 31, 3, 0, 1, 496, 499, 2, 9, 200, 1, 1, 16);
            break;
        case 139:
            NewActor(x, 0, 31, 4, 0, 1, 496, 499, 4, 9, 200, 1, 1, 16);
            break;
        case 140:
            NewActor(x, 0, 31, 3, 0, 2, 516, 519, 2, 9, 300, 1, 1, 16);
            break;
        case 141:
            NewActor(x, 0, 31, 4, 0, 2, 516, 519, 4, 9, 300, 1, 1, 16);
            break;
        case 142:
            NewActor(x, 0, 31, 3, 0, 2, 480, 483, 2, 9, 300, 1, 1, 16);
            break;
        case 143:
            NewActor(x, 0, 31, 4, 0, 2, 480, 483, 4, 9, 300, 1, 1, 16);
            break;
        case 144:
            NewActor(x, 0, 32, 1, 25, 2, 494, 514, 1, 9, 200, 1, 1, 16);
            break;
        case 145:
            NewActor(x, 0, 32, 1, 25, 2, 495, 515, 2, 9, 200, 1, 1, 16);
            break;
        case 146:
            NewActor(x, 0, 32, 1, 25, 2, 490, 510, 3, 9, 200, 1, 1, 16);
            break;
        case 147:
            NewActor(x, 0, 32, 1, 25, 2, 492, 512, 4, 9, 200, 1, 1, 16);
            break;
        case 148:
            NewActor(x, 0, 33, 2, 19, 2, 484, 510, 3, 9, 200, 1, 1, 16);
            break;
        case 149:
            NewActor(x, 0, 33, 2, 19, 2, 504, 512, 4, 9, 200, 1, 1, 16);
            break;
        case 150:
            NewActor(x, 0, 33, 2, 29, 2, 524, 510, 1, 9, 800, 1, 1, 16);
            break;
        case 151:
            NewActor(x, 0, 34, 8, 0, difficulty + 1, 500, 514, 1, 9, 800, 1, 1, 16);
            break;
        case 152:
            NewActor(x, 170, 1, 6, 1, difficulty + 1, 473, 416, 1, 9, 200, 10, 1, 1);
            break;
        case 153:
            NewActor(x, 170, 1, 6, 2, difficulty + 1, 413, 411, 900, 9, 400, 10, 1, 1);
            break;
        case 154:
            NewActor(x, 170, 1, 6, 2, difficulty + 1, 433, 414, 904, 9, 400, 10, 1, 1);
            break;
        case 155:
            NewActor(x, 0, 1, 5, 3, difficulty + 1, 413, 411, 900, 9, 400, 10, 1, 2);
            break;
        case 156:
            NewActor(x, 0, 1, 5, 3, difficulty + 1, 433, 414, 904, 9, 400, 10, 1, 2);
            break;
        case 157:
            NewActor(x, 0, 11, 1, 1, 2, 444, 0, 1, 9, 200, 2, 0, 0);
            NewActor(x + 1, 0, 11, 1, 1, 2, 444, 0, 1, 9, 200, 2, 0, 0);
            break;
        case 158:
            NewActor(x, 0, 11, 1, 2, 2, 445, 0, 1, 9, 200, 2, 0, 0);
            NewActor(x + 1, 0, 11, 1, 2, 2, 445, 0, 1, 9, 200, 2, 0, 0);
            break;
        case 159:
            NewActor(x, 0, 11, 1, 3, 2, 446, 0, 1, 9, 200, 2, 0, 0);
            NewActor(x, 8, 11, 1, 3, 2, 446, 0, 1, 9, 200, 2, 0, 0);
            break;
        case 160:
            NewActor(x, 0, 11, 1, 4, 2, 466, 0, 1, 9, 200, 2, 0, 0);
            NewActor(x, 8, 11, 1, 4, 2, 466, 0, 1, 9, 200, 2, 0, 0);
            break;
        case 161:
            NewActor(x, 0, 11, 1, 1, 2, 440, 0, 1, 9, 200, 2, 0, 0);
            break;
        case 162:
            NewActor(x, 0, 11, 1, 2, 2, 441, 0, 1, 9, 200, 2, 0, 0);
            break;
        case 163:
            NewActor(x, 0, 11, 1, 3, 2, 442, 0, 1, 9, 200, 2, 0, 0);
            break;
        case 164:
            NewActor(x, 0, 11, 1, 4, 2, 462, 0, 1, 9, 200, 2, 0, 0);
            break;
        case 165:
            NewActor(x, 0, 6, 0, 1, 0, 154, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 166:
            NewActor(x, 0, 7, 0, 2, 0, 154, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 167:
            NewActor(x, 0, 8, 0, 4, 0, 154, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 168:
            NewActor(x, 0, 9, 0, 8, 0, 154, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 169:
            NewActor(x, 0, 36, 0, 1, 0, 538, 0, 0, 0, 0, 1, 0, 0);
            break;
        case 170:
            NewActor(x, 0, 36, 0, 2, 0, 536, 0, 0, 0, 0, 1, 0, 0);
            break;
        case 171:
            NewActor(x, 0, 36, 0, 3, 0, 450, 0, 0, 0, 0, 1, 0, 0);
            break;
        case 172:
            NewActor(x, 0, 36, 0, 4, 0, 534, 0, 0, 0, 0, 1, 0, 0);
            break;
        case 173:
            NewActor(x, 0, 37, 4, 1, 0, 538, 0, 0, 0, 0, 1, 0, 0);
            break;
        case 174:
            NewActor(x, 0, 37, 4, 2, 0, 536, 0, 0, 0, 0, 1, 0, 0);
            break;
        case 175:
            NewActor(x, 0, 37, 4, 3, 0, 450, 0, 0, 0, 0, 1, 0, 0);
            break;
        case 176:
            NewActor(x, 0, 37, 4, 4, 0, 534, 0, 0, 0, 0, 1, 0, 0);
            break;
        case 177:
            NewActor(x, 0, 12, 4, 0, 3, 530, 0, 0, 0, 500, 2, 0, 0);
            break;
        case 178:
            NewActor(x, 0, 12, 4, 1, 3, 531, 0, 0, 0, 500, 2, 0, 0);
            break;
        case 179:
            NewActor(x, 0, 12, 4, 2, 3, 532, 0, 0, 0, 500, 2, 0, 0);
            break;
        case 180:
            NewActor(x, 0, 12, 4, 3, 3, 533, 0, 0, 0, 500, 2, 0, 0);
            break;
        case 181:
            NewActor(x, 0, 31, 3, 0, 2, 568, 571, 2, 9, 300, 1, 1, 16);
            break;
        case 182:
            NewActor(x, 0, 31, 4, 0, 2, 568, 571, 4, 9, 300, 1, 1, 16);
            break;
        case 183:
            NewActor(x, 0, 38, 0, 4, difficulty + 1, 214, 215, 4, 9, 300, 1, x + 6, 0);
            break;
        case 184:
            actorWidth[lastActor] = x + 2;
            break;
        case 185:
            NewActor(x, 0, 38, 0, 4, difficulty + 1, 234, 235, 4, 9, 300, 1, x + 6, 0);
            break;
        case 186:
            bossLevelState = 2;
            break;
        case 187:
            NewActor(x, 0, 31, 3, 0, 2, 572, 575, 2, 9, 300, 1, 1, 16);
            break;
        case 188:
            NewActor(x, 0, 31, 4, 0, 2, 572, 575, 4, 9, 300, 1, 1, 16);
            break;
        case 189:
            NewActor(x, 0, 39, 4, 1, difficulty + 3, 940, 936, 4, 9, 400, 1, 1, 4);
            break;
        case 190:
            NewActor(x, 0, 40, 4, 3, difficulty + 3, 940, 936, 4, 9, 400, 1, 1, 1);
            break;
        case 191:
            NewActor(x, 0, 41, 4, 1, 2, 110, 0, 4, 9, 200, 1, 0, 4);
            break;
        case 192:
            NewActor(x, 0, 42, 4, 3, 2, 110, 0, 4, 9, 200, 1, 0, 1);
            break;
        case 193:
            NewActor(x, 0, 39, 4, 1, difficulty + 3, 944, 936, 4, 9, 400, 1, 2, 4);
            break;
        case 194:
            NewActor(x, 0, 40, 4, 3, difficulty + 3, 944, 936, 4, 9, 400, 1, 2, 1);
            break;
        case 195:
            NewActor(x, 0, 41, 4, 1, 2, 237, 0, 4, 9, 200, 1, 1, 4);
            break;
        case 196:
            NewActor(x, 0, 42, 4, 3, 2, 237, 0, 4, 9, 200, 1, 1, 1);
            break;
        case 197:
            NewActor(x, 0, 10, 4, 1, 2, 84, 0, 11, 7, 100, 2, 1, 1);
            break;
        case 198:
            NewActor(x, 185, 10, 4, 4, 2, 80, 0, 11, 7, 100, 2, 1, 0);
            break;
        case 199:
            NewActor(x, 0, 10, 4, 1, difficulty + 1, 417, 0, 11, 7, 400, 2, 2, 1);
            break;
        case 200:
            NewActor(x, 185, 10, 4, 4, difficulty + 1, 454, 0, 11, 7, 400, 2, 2, 0);
            break;
        case 203:
            actorTile[lastActor] = 80;
            break;
        case 204:
            actorTile[lastActor] = 100;
            break;
        case 205:
            actorTile[lastActor] = 120;
            break;
        case 206:
            actorTile[lastActor] = 140;
            break;
        case 207:
            actorTile[lastActor] = 192;
            break;
        case 208:
            actorTile[lastActor] = 180;
            actorWidth[lastActor] = 3;
            break;
        case 209:
            NewActor(x, 0, 39, 4, 1, difficulty + 3, 948, 800, 4, 9, 400, 1, 2, 4);
            break;
        case 210:
            NewActor(x, 0, 40, 4, 3, difficulty + 3, 948, 800, 4, 9, 400, 1, 2, 1);
            break;
        case 211:
            NewActor(x, 170, 1, 100, 0, 0, 453, 0, 0, 0, 0, 10, 1, 1);
            break;
        case 212:
            NewActor(x, 0, 1, 100, 0, 0, 473, 0, 0, 0, 0, 10, 1, 2);
            break;
        case 213:
            NewActor(x, 170, 1, 100, 0, 0, 452, 0, 0, 0, 0, 10, 1, 1);
            break;
        case 214:
            NewActor(x, 0, 1, 100, 0, 0, 433, 0, 0, 0, 0, 10, 1, 2);
            break;
        case 215:
            NewActor(x, 0, 39, 4, 1, difficulty + 3, 952, 800, 4, 9, 400, 1, 2, 4);
            break;
        case 216:
            NewActor(x, 0, 40, 4, 3, difficulty + 3, 952, 800, 4, 9, 400, 1, 2, 1);
            break;
        case 217:
            actorTile[lastActor] = 840;
            break;
        case 218:
            actorTile[lastActor] = 860;
            break;
        case 219:
            NewActor(x, 0, 10, 4, 1, difficulty + 1, 858, 0, 11, 7, 400, 2, 2, 1);
            break;
        case 220:
            NewActor(x, 0, 10, 4, 1, difficulty + 1, 804, 0, 11, 7, 400, 2, 2, 1);
            break;
        case 221:
            NewActor(x, 0, 31, 3, 0, 2, 174, 177, 2, 9, 300, 1, 1, 16);
            break;
        case 222:
            NewActor(x, 0, 31, 4, 0, 2, 174, 177, 4, 9, 300, 1, 1, 16);
            break;
        case 223:
            NewActor(x, 170, 1, 100, 0, 0, 810, 0, 0, 0, 0, 10, 1, 1);
            break;
        case 224:
            NewActor(x, 0, 1, 100, 0, 0, 830, 0, 0, 0, 0, 10, 1, 2);
            break;
        case 225:
            NewActor(x, 170, 1, 100, 0, 0, 811, 0, 0, 0, 0, 10, 1, 1);
            break;
        case 226:
            NewActor(x, 0, 1, 100, 0, 0, 831, 0, 0, 0, 0, 10, 1, 2);
            break;
        case 227:
            SpawnEndBoss();
            break;
        case 228:
            SpawnEpisodeBoss();
            break;
        case 229:
            SpawnMidBoss();
            break;
        case 230:
            StartBoss();
            break;
        case 231:
            frontLoopEndRow = frontLayerRow;
            break;
        case 232:
            backLoopEndRow = backLayerRow;
            break;
        case 233:
            SetLaserDroneCount();
            break;
        case 234:
            NewActor(x, 0, 43, 0, 0, 4, 188, 0, 4, 9, 400, 1, 0, 0);
            break;
        case 235:
            NewActor(x, 0, 44, 0, 0, 4, 0, 0, 4, 9, 300, 1, 0, 0);
            break;
        case 236:
            frontLoopStartRow = frontLayerRow;
            break;
        case 237:
            backLoopStartRow = backLayerRow;
            break;
        case 238:
            menTotal++;
            NewActor(x, 0, 19, 0, 1, 0, 880, 0, 11, 7, 0, 2, 0, 0);
            break;
        case 239:
            NewActor(x, 0, 30, 34, 5, 10, 860, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 240:
            NewActor(x, 0, 30, 35, 5, 10, 860, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 241:
            NewActor(x, 0, 30, 36, 5, 10, 860, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 242:
            NewActor(x, 0, 30, 37, 5, 10, 860, 0, 11, 100, 1, 1, 1, 4);
            break;
        case 243:
            NewActor(31, 0, 20, 1, 24, difficulty + 1, 891, 0, 11, 7, 400, 2, 2, 1);
            break;
        case 244:
            NewActor(31, 32, 20, 1, 24, difficulty + 1, 891, 0, 11, 7, 400, 2, 2, 0);
            break;
        case 245:
            NewActor(31, 64, 20, 1, 24, difficulty + 1, 891, 0, 11, 7, 400, 2, 2, 0);
            break;
        case 246:
            NewActor(65533, 0, 20, 2, 24, difficulty + 1, 895, 0, 11, 7, 400, 2, 2, 1);
            break;
        case 247:
            NewActor(65533, 32, 20, 2, 24, difficulty + 1, 895, 0, 11, 7, 400, 2, 2, 0);
            break;
        case 248:
            NewActor(65533, 64, 20, 2, 24, difficulty + 1, 895, 0, 11, 7, 400, 2, 2, 0);
            break;
        case 249:
            isLightning1On = 0;
            break;
        case 250:
            isLightning2On = 0;
            break;
        case 251:
            turretWeaponKind = 1;
            break;
        case 252:
            turretWeaponKind = 2;
            break;
        case 253:
            turretWeaponKind = 3;
            break;
        case 254:
            turretWeaponKind = 4;
            break;
        case 255:
            turretWeaponKind = 5;
            break;
        case 256:
            turretWeaponKind = 6;
            break;
        case 257:
            turretWeaponKind = 7;
            break;
    }
    switch (type) {
    case 258:
        if (difficulty == 1) actorClass[lastActor] = 0;
        break;
    case 259:
        if (difficulty != 3) actorClass[lastActor] = 0;
        break;
    case 260:
        StartBoss2();
        break;
    case 261:
        NewActor(x, 0, 45, 0, 0, 4, 0, 0, 4, 9, 300, 1, 0, 0);
        break;
    case 262:
        StartBoss3();
        break;
    case 263:
        NewActor(x, 0, 46, 0, 0, 4, 0, 0, 4, 9, 300, 1, 0, 0);
    }
}

/* 2A48C */
void QueueMapActor(int16 type, int16 x, int16 y)
{
    if (type == 238) mapMenCount++;
    switch (type) {
        case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9:
        case 14: case 15: case 16: case 17: case 18: case 19: case 20: case 21:
        case 26: case 27: case 28: case 29: case 30: case 31: case 32: case 33:
        case 34: case 35: case 36: case 37: case 38: case 39: case 40: case 41:
        case 42: case 43: case 44: case 45: case 46: case 47: case 48: case 49:
        case 50: case 51: case 52: case 53: case 54: case 55: case 56: case 57:
        case 58: case 59: case 60: case 61: case 62: case 63: case 64: case 65:
        case 66: case 67: case 68: case 69: case 70: case 71: case 72: case 73:
        case 74: case 75: case 76: case 77: case 78: case 79: case 80: case 81:
        case 82: case 83: case 84: case 85: case 86: case 87: case 88: case 89:
        case 90: case 91: case 92: case 93: case 94: case 95: case 96: case 97:
        case 98: case 99: case 100: case 101: case 102: case 103: case 104: case 105:
        case 106: case 107: case 108: case 109: case 110: case 111: case 112: case 113:
        case 114: case 115: case 116: case 117: case 118: case 119: case 120: case 121:
        case 122: case 123: case 124: case 125: case 126: case 127: case 128: case 129:
        case 130: case 131: case 132: case 133: case 134: case 135: case 136: case 137:
        case 138: case 139: case 140: case 141: case 142: case 143: case 144: case 145:
        case 146: case 147: case 148: case 149: case 150: case 151: case 152: case 153:
        case 154: case 155: case 156: case 157: case 158: case 159: case 160: case 161:
        case 162: case 163: case 164: case 165: case 166: case 167: case 168: case 169:
        case 170: case 171: case 172: case 173: case 174: case 175: case 176: case 177:
        case 178: case 179: case 180: case 181: case 182: case 183: case 184: case 185:
        case 186: case 187: case 188: case 189: case 190: case 191: case 192: case 193:
        case 194: case 195: case 196: case 197: case 198: case 199: case 200: case 201:
        case 202: case 203: case 204: case 205: case 206: case 207: case 208: case 209:
        case 210: case 215: case 216: case 217: case 218: case 219: case 220: case 221:
        case 222: case 227: case 228: case 229: case 230: case 231: case 233: case 234:
        case 235: case 236: case 238: case 239: case 240: case 241: case 242: case 243:
        case 244: case 245: case 246: case 247: case 248: case 249: case 250: case 251:
        case 252: case 253:
        queuedA[numQueuedA].type = type;
        queuedA[numQueuedA].x = x << 1;
        queuedA[numQueuedA].y = y * mapWidth;
        numQueuedA++;
        break;
        case 10: case 11: case 12: case 13: case 22: case 23: case 24: case 25:
        case 211: case 212: case 213: case 214: case 223: case 224: case 225: case 226:
        case 232: case 237:
        queuedB[numQueuedB].type = type;
        queuedB[numQueuedB].x = (x - 16) << 1;
        queuedB[numQueuedB].y = y * mapWidth;
        numQueuedB++;
    }
    switch (type) {
        case 254: case 255: case 256: case 257: case 258: case 259: case 260: case 261:
        case 262: case 263:
        queuedA[numQueuedA].type = type;
        queuedA[numQueuedA].x = x << 1;
        queuedA[numQueuedA].y = y * mapWidth;
        numQueuedA++;
        break;
        case 270:
        queuedB[numQueuedB].type = type;
        queuedB[numQueuedB].x = (x - 16) << 1;
        queuedB[numQueuedB].y = y * mapWidth;
        numQueuedB++;
    }
}

/* 2A845 */
void SpawnQueuedActorsA(void)
{
    int16 i;

    for (i = 0; i < numQueuedA; i++) {
        if (queuedA[i].type != 0 && IsFrontLayerRow(queuedA[i].x, queuedA[i].y)) {
            SpawnMapActor(queuedA[i].type, queuedA[i].x, queuedA[i].y);
            queuedA[i].type = 0;
        }
    }
}

/* 2A902 */
void SpawnQueuedActorsB(void)
{
    int16 i = 0;

    if (numQueuedB > 0) {
        for (; i < numQueuedB; i++) {
            if (queuedB[i].type != 0 && IsBackLayerRow(queuedB[i].x, queuedB[i].y)) {
                SpawnMapActor(queuedB[i].type, queuedB[i].x, queuedB[i].y);
                queuedB[i].type = 0;
                numQueuedB--;
            }
        }
    }
}
