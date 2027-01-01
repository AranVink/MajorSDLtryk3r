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
EXPLOSIONS

Starting, updating and drawing explosions.

Included by unit2.c (module 1D47); see there.
*/

/* 160BD [sub_160bd, high]: start an explosion in a free explosions slot */
void NewExplosion(int16 x, int16 y, int16 kind)
{
    register int16 i;

    for (i = 0; i < 50; i++) {
        if (explosions[i].active == 0) {
            explosions[i].x = x;
            explosions[i].y = y;
            explosions[i].active = kind;
            explosions[i].timer = 0;
            SDL_ONLY(SceneNewObject(SCENE_EXPLOSION, i);)
            i = 50;
        }
    }
}

/* 16148 [sub_16148, high]: update and draw the explosions in explosions (active =
   kind; kinds over 100 are delayed: they count down by 100 per frame) */
void UpdateExplosions(void)
{
    register int16 i = 0;
    int16 unused1 = i;
    int16 unused2 = i;

    for (; i < 50; i++) {
        if (explosions[i].active) {
            SDL_ONLY(SceneObject(SCENE_EXPLOSION, i, explosions[i].x, explosions[i].y);)
            switch (explosions[i].active) {
            case 1:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    DrawActorTile(0x59, explosions[i].x, explosions[i].y);
                    explosions[i].y += frontScrollSpeed;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 2:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    DrawActorTile(0x59, explosions[i].x, explosions[i].y);
                    explosions[i].y += 4;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 3:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    DrawActorTile(0x59, explosions[i].x, explosions[i].y);
                    explosions[i].y += 8;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 4:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    DrawActorTile(0x59, explosions[i].x, explosions[i].y);
                    explosions[i].y -= 4;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 5:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    DrawActorTile(0x59, explosions[i].x, explosions[i].y);
                    explosions[i].x--;
                    explosions[i].y += frontScrollSpeed;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 6:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    DrawActorTile(0x59, explosions[i].x, explosions[i].y);
                    explosions[i].x++;
                    explosions[i].y += frontScrollSpeed;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 7:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer < 2) DrawActorTile(0x59, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 2 && explosions[i].timer < 4) DrawActorTile(0x6d, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 4 && explosions[i].timer < 6) DrawActorTile(0x81, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 6 && explosions[i].timer < 8) DrawActorTile(0x95, explosions[i].x, explosions[i].y);
                    explosions[i].y += 8;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 8) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 8:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer == 0) StartSound(7);
                    if (explosions[i].timer < 2) DrawActorTile(0x58, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 2 && explosions[i].timer < 4) DrawActorTile(0x6c, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 4 && explosions[i].timer < 6) DrawActorTile(0x80, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 6 && explosions[i].timer < 8) DrawActorTile(0x94, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 8 && explosions[i].timer < 10) DrawActorTile(0x80, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 10 && explosions[i].timer < 12) DrawActorTile(0x6c, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 12 && explosions[i].timer < 14) DrawActorTile(0x58, explosions[i].x, explosions[i].y);
                    explosions[i].y += frontScrollSpeed;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 14) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 9:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer == 0) NewExplosion(explosions[i].x, explosions[i].y, 8);
                    if (explosions[i].timer == 3) {
                        NewExplosion(explosions[i].x - 2, explosions[i].y - 16, 8);
                        NewExplosion(explosions[i].x + 2, explosions[i].y + 16, 8);
                    }
                    if (explosions[i].timer == 7) {
                        NewExplosion(explosions[i].x - 2, explosions[i].y + 16, 8);
                        NewExplosion(explosions[i].x + 2, explosions[i].y - 16, 8);
                    }
                    if (explosions[i].timer == 11) {
                        NewExplosion(explosions[i].x - 2, explosions[i].y, 8);
                        NewExplosion(explosions[i].x + 2, explosions[i].y, 8);
                    }
                    if (explosions[i].timer == 15) {
                        NewExplosion(explosions[i].x, explosions[i].y + 16, 8);
                        NewExplosion(explosions[i].x, explosions[i].y - 16, 8);
                    }
                    explosions[i].y += frontScrollSpeed;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 16) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 10:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer < 2) DrawActorTile(0x6e, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 2 && explosions[i].timer < 4) DrawActorTile(0x6f, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 4 && explosions[i].timer < 6) DrawActorTile(0x70, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 6 && explosions[i].timer < 8) DrawActorTile(0x71, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 8 && explosions[i].timer < 10) DrawActorTile(0x72, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 10 && explosions[i].timer < 12) DrawActorTile(0x73, explosions[i].x, explosions[i].y);
                    explosions[i].y += frontScrollSpeed;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 12) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 11:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer == 0) StartSound(15);
                    if (explosions[i].timer < 2) DrawActorTile(0x82, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 2 && explosions[i].timer < 4) DrawActorTile(0x83, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 4 && explosions[i].timer < 6) DrawActorTile(0x84, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 6 && explosions[i].timer < 8) DrawActorTile(0x85, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 8 && explosions[i].timer < 10) DrawActorTile(0x86, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 10 && explosions[i].timer < 12) DrawActorTile(0x87, explosions[i].x, explosions[i].y);
                    explosions[i].y += frontScrollSpeed;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 12) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 12:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer == 0) StartSound(0x11);
                    if (explosions[i].timer < 2) DrawSprite(0xa8, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 2 && explosions[i].timer < 4) {
                        DrawSprite(0xa9, explosions[i].x - 1, explosions[i].y);
                        DrawSprite(0xaa, explosions[i].x + 1, explosions[i].y);
                    }
                    if (explosions[i].timer >= 4 && explosions[i].timer < 6) {
                        DrawSprite(0xab, explosions[i].x - 2, explosions[i].y);
                        DrawSprite(0xac, explosions[i].x, explosions[i].y);
                        DrawSprite(0xad, explosions[i].x + 2, explosions[i].y);
                    }
                    if (explosions[i].timer >= 6 && explosions[i].timer < 8) {
                        DrawSprite(0xa9, explosions[i].x - 1, explosions[i].y);
                        DrawSprite(0xaa, explosions[i].x + 1, explosions[i].y);
                    }
                    if (explosions[i].timer >= 8 && explosions[i].timer < 10) DrawSprite(0xa8, explosions[i].x, explosions[i].y);
                    explosions[i].y += frontScrollSpeed;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 10) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 13:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer < 2) DrawActorTile(0x59, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 2 && explosions[i].timer < 4) DrawActorTile(0x6d, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 4 && explosions[i].timer < 6) DrawActorTile(0x81, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 6 && explosions[i].timer < 8) DrawActorTile(0x95, explosions[i].x, explosions[i].y);
                    explosions[i].y -= 8;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 8) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 14:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    DrawSprite(0x39, explosions[i].x, explosions[i].y);
                    DrawSprite(0x3a, explosions[i].x + 2, explosions[i].y);
                    explosions[i].y += frontScrollSpeed;
                    explosions[i].timer++;
                } else {
                    explosions[i].active = 0;
                }
                if (explosions[i].timer >= 3) explosions[i].active = 0;
                break;
            case 15:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer == 0) StartSound(2);
                    if (explosions[i].timer < 2) DrawSprite2(0x241, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 2 && explosions[i].timer < 3) {
                        DrawSprite2(0x254, explosions[i].x - 1, explosions[i].y);
                        DrawSprite2(0x255, explosions[i].x + 1, explosions[i].y);
                    }
                    if (explosions[i].timer >= 3 && explosions[i].timer < 4) {
                        DrawSprite2(0x268, explosions[i].x - 1, explosions[i].y - 8);
                        DrawSprite2(0x269, explosions[i].x + 1, explosions[i].y - 8);
                        DrawSprite2(0x27c, explosions[i].x - 1, explosions[i].y + 8);
                        DrawSprite2(0x27d, explosions[i].x + 1, explosions[i].y + 8);
                    }
                    if (explosions[i].timer >= 4 && explosions[i].timer < 5) {
                        DrawSprite2(0x26a, explosions[i].x - 1, explosions[i].y - 8);
                        DrawSprite2(0x26b, explosions[i].x + 1, explosions[i].y - 8);
                        DrawSprite2(0x27e, explosions[i].x - 1, explosions[i].y + 8);
                        DrawSprite2(0x27f, explosions[i].x + 1, explosions[i].y + 8);
                    }
                    explosions[i].y += frontScrollSpeed;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 5) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 16:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer == 0) StartSound(15);
                    if (explosions[i].timer < 2) DrawSprite2(0x240, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 2 && explosions[i].timer < 3) DrawSprite2(0x241, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 3 && explosions[i].timer < 4) DrawSprite2(0x242, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 4 && explosions[i].timer < 5) DrawSprite2(0x243, explosions[i].x, explosions[i].y);
                    explosions[i].y += frontScrollSpeed;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 5) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 17:
                explosions[i].active = 0;
                NewExplosion(explosions[i].x + 1, explosions[i].y - 8, 0xb);
                NewExplosion(explosions[i].x + 1, explosions[i].y - 12, 0x6f);
                NewExplosion(explosions[i].x - 1, explosions[i].y - 16, 0xd3);
                NewExplosion(explosions[i].x + 1, explosions[i].y + 8, 0x137);
                break;
            case 18:
                if (IsOnScreen(explosions[i].x, explosions[i].y)) {
                    if (explosions[i].timer == 0) StartSound(16);
                    if (explosions[i].timer < 3) DrawSprite2(0x32e, explosions[i].x, explosions[i].y);
                    if (explosions[i].timer >= 3 && explosions[i].timer < 5) {
                        DrawSprite2(0x342, explosions[i].x - 1, explosions[i].y);
                        DrawSprite2(0x343, explosions[i].x + 1, explosions[i].y);
                    }
                    if (explosions[i].timer >= 5 && explosions[i].timer < 7) {
                        DrawSprite2(0x330, explosions[i].x - 1, explosions[i].y - 8);
                        DrawSprite2(0x331, explosions[i].x + 1, explosions[i].y - 8);
                        DrawSprite2(0x344, explosions[i].x - 1, explosions[i].y + 8);
                        DrawSprite2(0x345, explosions[i].x + 1, explosions[i].y + 8);
                    }
                    if (explosions[i].timer >= 7 && explosions[i].timer < 9) {
                        DrawSprite2(0x332, explosions[i].x - 1, explosions[i].y - 8);
                        DrawSprite2(0x333, explosions[i].x + 1, explosions[i].y - 8);
                        DrawSprite2(0x346, explosions[i].x - 1, explosions[i].y + 8);
                        DrawSprite2(0x347, explosions[i].x + 1, explosions[i].y + 8);
                    }
                    explosions[i].y -= 8;
                    explosions[i].timer++;
                    if (explosions[i].timer >= 9) explosions[i].active = 0;
                } else {
                    explosions[i].active = 0;
                }
                break;
            case 0x60:
                explosions[i].active = 0;
                NewExplosion(explosions[i].x, explosions[i].y, 0x12);
                NewExplosion(explosions[i].x - 1, explosions[i].y - 8, 0x13e);
                NewExplosion(explosions[i].x + 1, explosions[i].y - 8, 0x206);
                break;
            case 0x61:
                explosions[i].active = 0;
                NewExplosion(explosions[i].x, explosions[i].y, 0xc);
                NewExplosion(explosions[i].x - 1, explosions[i].y - 8, 0x70);
                NewExplosion(explosions[i].x + 1, explosions[i].y + 8, 0xd4);
                NewExplosion(explosions[i].x - 1, explosions[i].y + 8, 0x138);
                NewExplosion(explosions[i].x + 1, explosions[i].y - 8, 0x19c);
                break;
            case 0x62:
                explosions[i].active = 0;
                NewExplosion(explosions[i].x, explosions[i].y, 0xf);
                NewExplosion(explosions[i].x - 1, explosions[i].y - 8, 0x74);
                NewExplosion(explosions[i].x + 1, explosions[i].y - 8, 0xd8);
                NewExplosion(explosions[i].x - 1, explosions[i].y + 8, 0x13c);
                NewExplosion(explosions[i].x + 1, explosions[i].y + 8, 0x1a0);
                break;
            case 0x63:
                explosions[i].active = 0;
                NewExplosion(explosions[i].x, explosions[i].y, 0xf);
                NewExplosion(explosions[i].x - 2, explosions[i].y - 12, 0x73);
                NewExplosion(explosions[i].x + 2, explosions[i].y - 12, 0xd7);
                NewExplosion(explosions[i].x - 2, explosions[i].y + 12, 0x13b);
                NewExplosion(explosions[i].x + 2, explosions[i].y + 12, 0x19f);
                break;
            }
        }
        if (explosions[i].active > 100) {
            explosions[i].y += frontScrollSpeed;
            explosions[i].active -= 100;
        }
    }
}
