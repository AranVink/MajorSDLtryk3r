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
COLLISION

Hit tests between shots, actors and the player.

Included by unit1.c (module 1135); see there.
*/

/* 05A81: did any of the 20 shots at 4F26 hit the box (x, y, w, h)? Consumes the shot. */
int16 IsHitByEnemyBullet(register int16 x, int16 y, int16 w, int16 h)
{
    register int16 i;

    if (isInvincible == 1) {
        isPlayerHit = 0;
        return 0;
    }

    for (i = 0; i < 20; i++) {
        if (enemyBullets[i].active != 0) {
            if ((enemyBullets[i].y > y && enemyBullets[i].y - y < h &&
                    ((enemyBullets[i].x >= x && enemyBullets[i].x - x <= w) ||
                     (enemyBullets[i].x <= x && x - enemyBullets[i].x <= 0))) ||
                (enemyBullets[i].y < y && y - enemyBullets[i].y < 8 &&
                    ((enemyBullets[i].x >= x && enemyBullets[i].x - x <= w) ||
                     (enemyBullets[i].x <= x && x - enemyBullets[i].x <= 0)))) {
                enemyBullets[i].active = 0;
                return 1;
            }
        }
    }

    return 0;
}

/* 05C1F: did any of the 35 objects at 4AB4 hit the box (x, y, w, h)? */
int16 IsHitByPlayerShot(register int16 x, int16 y, int16 w, int16 h)
{
    register int16 i;

    if (bombFlashState == 1) return 3;

    for (i = 0; i < 35; i++) {
        if (playerShots[i].active != 0) {
            if ((playerShots[i].y >= y && playerShots[i].y - y <= h &&
                    ((playerShots[i].x >= x && playerShots[i].x - x <= w) ||
                     (playerShots[i].x <= x && x - playerShots[i].x <= playerShots[i].w))) ||
                (playerShots[i].y <= y && y - playerShots[i].y < playerShots[i].h &&
                    ((playerShots[i].x >= x && playerShots[i].x - x <= w) ||
                     (playerShots[i].x <= x && x - playerShots[i].x <= playerShots[i].w)))) {
                playerShots[i].active = 0;
                playerShotCount--;
                DrawSprite(59, playerShots[i].x, playerShots[i].y - 4);
                return 1;
            }
        }
    }

    return 0;
}

/* 05E4C: like IsHitByPlayerShot, but checks every object and returns the hit count */
int16 CountHitsByPlayerShots(register int16 x, int16 y, int16 w, int16 h)
{
    int16 hits = 0;
    register int16 i;

    if (bombFlashState == 1) return 3;

    for (i = 0; i < 35; i++) {
        if (playerShots[i].active != 0) {
            if ((playerShots[i].y >= y && playerShots[i].y - y <= h &&
                    ((playerShots[i].x >= x && playerShots[i].x - x <= w) ||
                     (playerShots[i].x <= x && x - playerShots[i].x <= playerShots[i].w))) ||
                (playerShots[i].y <= y && y - playerShots[i].y < playerShots[i].h &&
                    ((playerShots[i].x >= x && playerShots[i].x - x <= w) ||
                     (playerShots[i].x <= x && x - playerShots[i].x <= playerShots[i].w)))) {
                playerShots[i].active = 0;
                playerShotCount--;
                hits++;
                DrawSprite(59, playerShots[i].x, playerShots[i].y - 4);
            }
        }
    }

    return hits;
}

/* 06082: does the box (x, y, w, h) touch the player or one of its options? */
int16 IsTouchingPlayer(register int16 x, int16 y, int16 w, int16 h)
{
    register int16 hit = 0;

    if (deathState) return 0;
    if (isInvincible == 1) {
        isPlayerHit = hit;
        return 0;
    }
    if (invulnerableTime > 0) return 0;

    switch (optionType) {
    case 1:
        if (optionHP[0] > 0 && IsTouching(x, y, w, h, optionX[0], optionY[0], 0, 16, 0)) {
            hit = 1;
            optionHP[0]--;
        }
        if (optionHP[1] > 0 && IsTouching(x, y, w, h, optionX[1], optionY[1], 0, 16, 0)) {
            hit = 1;
            optionHP[1]--;
        }
        break;
    case 2:
        if (optionHP[0] > 0 && IsTouching(x, y, w, h, playerX + optionX[0], playerY + optionY[0], 1, 16, 0)) {
            hit = 1;
        }
        if (optionHP[1] > 0 && IsTouching(x, y, w, h, playerX + optionX[1], playerY + optionY[1], 1, 16, 0)) {
            hit = 1;
        }
        break;
    case 3:
        if (optionHP[0] > 0 && IsTouching(x, y, w, h, playerX - 1, playerY - 4, 4, 32, 0)) {
            hit = 1;
        }
        break;
    }

    if (!hit && IsTouching(x, y, w, h, playerX, playerY + 4, playerWidth, playerHeight - 4, 0)) {
        hit = 1;
        isPlayerHit = hit;
    }

    return hit;
}
