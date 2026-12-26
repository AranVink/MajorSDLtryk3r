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
INTRO

Block drawing helpers, the star field and the intro animation.

Included by unit3.c (module 2D41); see there.
*/

/* 1E3EC [sub_1e3ec, medium]: draw a w x h block of sprite tiles (20 per
   row) */
void DrawIntroSpriteBlock(int16 base, int16 x, int16 y, int16 w, int16 h)
{
    register int16 i, j;

    if (!isIntroSkipped) {
        for (j = 0; j < h; j++) {
            for (i = 0; i < w; i++) {
                DrawSpriteClipped(base + i + j * 20, i * 2 + x, j * 16 + y);
            }
        }
    }
}

/* 1E439 [sub_1e439, medium]: copy a w x h block of solid tiles */
void DrawIntroTileBlock(int16 src, int16 x, int16 y, byte w, byte h)
{
    register int16 i, j;

    if (!isIntroSkipped) {
        src = src << 5;
        outport(0x3ce, 0x105);
        for (j = 0; j < h; j++) {
            for (i = 0; i < w; i++) {
                DrawSolidTile(i * 32 + src + j * 640, i * 2 + x + y * 40 + j * 640);
            }
        }
        outport(0x3ce, 5);
    }
}

/* 1E4CD [sub_1e4cd, medium]: as DrawIntroTileBlock, from the second tile
   page */
void DrawIntroTileBlock2(int16 src, int16 x, int16 y, byte w, byte h)
{
    register int16 i, j;

    if (!isIntroSkipped) {
        src = src << 5;
        outport(0x3ce, 0x105);
        for (j = 0; j < h; j++) {
            for (i = 0; i < w; i++) {
                DrawSolidTile(i * 32 + src + j * 640 + 0x4b00, i * 2 + x + y * 40 + j * 640);
            }
        }
        outport(0x3ce, 5);
    }
}

/* 1E565 [sub_1e565, high]: draw the star field */
void DrawStarField(void)
{
    register int16 i = 0;

    if (!isIntroSkipped) {
        outport(0x3ce, 0x105);
        for (i = 0; i < 25; i++) {
            DrawSolidTile(starKind[i] * 32 + 0x2c0, starY[i] * 40 + starX[i]);
        }
        outport(0x3ce, 5);
    }
}

/* 1E5C5 [sub_1e5c5, high]: randomize the star field */
void RandomizeStarField(void)
{
    register int16 i = 0;
    byte k = 0;

    for (; i < 25; i++) {
        starX[i] = rand() % 39;
        starY[i] = rand() % 170;
        starKind[i] = k;
        k++;
        if (k == 3) k = 0;
    }
}

/* 1E611 [sub_1e611, high]: scroll the star field */
void ScrollStarField(byte dir)
{
    register int16 i = 0, off = 0;
    byte speed = 2;

    if (!isIntroSkipped) {
        if (!dir && isEndingIntro) {
            speed = 1;
            off = 640;
        }
        outport(0x3ce, 0x105);
        for (i = 0; i < 25; i++) {
            if (dir) starX[i] -= speed;
            else starX[i] += speed;
            if (dir && starX[i] < 1) {
                starX[i] = 38;
                starY[i] = rand() % 170;
            }
            if (!dir && starX[i] > 38) {
                starX[i] = 0;
                starY[i] = rand() % 170;
            }
            DrawSolidTile(starKind[i] * 32 + off + 0x40, starY[i] * 40 + starX[i]);
        }
        outport(0x3ce, 5);
    }
}

/* 1E6F7 [sub_1e6f7, medium]: show the page once gameTickCount reaches t */
void NextIntroFrame(register int16 t)
{
    if (!isIntroSkipped) {
        if (lastScancode != 0 && lastScancode < 0x78 && demoState != 2) isIntroSkipped = 1;
        if (demoState == 2 && isDemoInterrupted == 1) isIntroSkipped = 1;
        SelectActivePage(drawPageNumber);
        while (gameTickCount < t) IDLE();
        SetDrawPage(!drawPageNumber);
        ClearDrawPage();
        outport(0x3ce, 5);
    }
}

/* 1E76B [sub_1e76b, low]: next intro frame: star field and the 6x6 tile object
   0x86 */
void ShowIntroFrameBigObject(int16 t)
{
    NextIntroFrame(t);
    DrawStarField();
    DrawIntroTileBlock(0x86, 0x1c, 0x60, 6, 6);
}

/* 1E797 [sub_1e797, low]: next intro frame: star field and the 2x2 tile object
   0x0C */
void ShowIntroFrameSmallObject(int16 t)
{
    NextIntroFrame(t);
    DrawStarField();
    DrawIntroTileBlock(0x0c, 0x0e, 0x40, 2, 2);
}

/* 1E7C3 [sub_1e7c3, low]: draw the episode-dependent tile objects of the intro
   and ending scenes */
void DrawIntroScenery(void)
{
    if (episode < 2) DrawIntroTileBlock(9, 4, 0x54, 3, 2);
    else DrawIntroTileBlock(0x10, 2, 0x44, 4, 3);
    if (episode < 3) DrawIntroTileBlock(5, 0x0e, 0x44, 1, 1);
    else DrawIntroTileBlock(0, 0x0d, 0x3c, 2, 2);
    if (finishedEpisode != 3) DrawIntroTileBlock(6, 0x18, 0x30, 3, 2);
    else DrawIntroTileBlock(0x4c, 0x16, 0x28, 4, 3);
}

/* 1E874 [sub_1e874, low]: next intro frame: star field and DrawIntroScenery */
void ShowIntroSceneryFrame(int16 t)
{
    NextIntroFrame(t);
    DrawStarField();
    DrawIntroScenery();
}

/* 1E88E [sub_1e88e, medium]: intro animation (ship launch) */
void PlayIntroAnimation(void)
{
    int16 t = 25;
    register int16 i = 0;
    int16 a = 0, b = 0;

    isIntroSkipped = 0;
    lastScancode = 0;
    LoadGroupEntryData("xintro.dr1", introTiles, 38400);
    LoadTilesetIfChanged("xintrob.dr1");
    if (finishedEpisode != 0 && finishedEpisode != 3) episode++;
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 6);
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 6);
    PageFlip();

    if (!isEndingIntro) {
        RandomizeStarField();
        gameTickCount = 0;
        DrawStarField();
        DrawIntroTileBlock(0x86, 0x1c, 0x60, 6, 6);
        ShowIntroFrameBigObject(100);
        gameTickCount = 0;
        if (!isIntroSkipped) StartSound(0x11);
        DrawIntroSpriteBlock(0x35, 0x22, 0x80, 1, 1);
        ShowIntroFrameBigObject(t);
        DrawIntroSpriteBlock(0x34, 0x22, 0x80, 1, 1);
        ShowIntroFrameBigObject(t);
        DrawIntroSpriteBlock(0x21, 0x22, 0x80, 1, 1);
        ShowIntroFrameBigObject(t * 2);
        DrawIntroSpriteBlock(0x20, 0x22, 0x80, 1, 1);
        ShowIntroFrameBigObject(t * 3);
        DrawIntroSpriteBlock(0x5b, 0x20, 0x80, 1, 1);
        ShowIntroFrameBigObject(t * 4);
        DrawIntroSpriteBlock(0x0c, 0x1e, 0x80, 2, 1);
        ShowIntroFrameBigObject(t * 5);
        DrawIntroSpriteBlock(0x5a, 0x1e, 0x80, 1, 1);
        ShowIntroFrameBigObject(t * 6);
        DrawIntroSpriteBlock(0x59, 0x1c, 0x80, 1, 1);
        ShowIntroFrameBigObject(t * 7);
        DrawIntroSpriteBlock(0x45, 0x18, 0x80, 3, 1);
        ShowIntroFrameBigObject(t * 8);
        if (!isIntroSkipped) StartSound(0x1c);
        DrawIntroSpriteBlock(0x40, 0x10, 0x80, 5, 2);
        ShowIntroFrameBigObject(t * 9);
        DrawIntroSpriteBlock(4, 2, 0x80, 8, 3);
        ShowIntroFrameBigObject(t * 10);
        DrawIntroSpriteBlock(0, 0, 0x70, 4, 5);
        ShowIntroFrameBigObject(t * 11);
        NextIntroFrame(t * 14);

        RandomizeStarField();
        gameTickCount = 0;
        DrawStarField();
        DrawIntroTileBlock(0x0c, 0x0e, 0x40, 2, 2);
        ShowIntroFrameSmallObject(t);
        if (!isIntroSkipped) StartSound(0x1d);
        DrawIntroSpriteBlock(0x4a, 0x22, 0x80, 3, 3);
        ShowIntroFrameSmallObject(t);
        DrawIntroSpriteBlock(0x0e, 0x1c, 0x70, 5, 3);
        ShowIntroFrameSmallObject(t * 2);
        DrawIntroSpriteBlock(0x4d, 0x18, 0x60, 3, 2);
        ShowIntroFrameSmallObject(t * 3);
        DrawIntroSpriteBlock(0x48, 0x14, 0x50, 2, 2);
        ShowIntroFrameSmallObject(t * 4);
        DrawIntroSpriteBlock(0x76, 0x12, 0x50, 2, 1);
        ShowIntroFrameSmallObject(t * 5);
        DrawIntroSpriteBlock(0x13, 0x12, 0x50, 1, 1);
        ShowIntroFrameSmallObject(t * 6);
        DrawIntroSpriteBlock(0x27, 0x10, 0x50, 1, 1);
        ShowIntroFrameSmallObject(t * 7);
        DrawIntroSpriteBlock(0x3b, 0x10, 0x50, 1, 1);
        ShowIntroFrameSmallObject(t * 8);
        DrawIntroSpriteBlock(0x6e, 0x10, 0x50, 1, 1);
        ShowIntroFrameSmallObject(t * 9);
        if (!isIntroSkipped) StartSound(2);
        DrawIntroSpriteBlock(0x6f, 0x10, 0x50, 1, 1);
        ShowIntroFrameSmallObject(t * 10);
        DrawIntroSpriteBlock(0x70, 0x10, 0x50, 1, 1);
        ShowIntroFrameSmallObject(t * 11);
        DrawIntroSpriteBlock(0x71, 0x10, 0x50, 1, 1);
        ShowIntroFrameSmallObject(t * 12);
        NextIntroFrame(t * 14);
    }

    RandomizeStarField();
    gameTickCount = 0;
    for (i = 0; i < 49; i++) {
        ScrollStarField(0);
        a = !a;
        if (i % 8 == 0 && !isIntroSkipped) StartSound(0x18);
        DrawIntroSpriteBlock(a * 60 + 100, 0x18 - b, 0x50, 8, 3);
        NextIntroFrame(i * 12);
        if (a) b++;
    }
    SB_StopSound();

    RandomizeStarField();
    gameTickCount = 0;
    DrawStarField();
    DrawIntroScenery();
    if (isEndingIntro) {
        gameTickCount = 0xaf;
    } else {
        ShowIntroSceneryFrame(t * 4);
        if (!isIntroSkipped) StartSound(0x11);
        DrawIntroSpriteBlock(0x80, 0x22, 0x80, 3, 3);
        ShowIntroSceneryFrame(t * 5);
        ShowIntroSceneryFrame(t * 6);
        if (!isIntroSkipped) StartSound(0x11);
        DrawIntroSpriteBlock(0x80, 0x22, 0x80, 3, 3);
        ShowIntroSceneryFrame(t * 7);
    }
    ShowIntroSceneryFrame(t * 8);
    if (!isIntroSkipped) StartSound(0x1d);
    DrawIntroSpriteBlock(0x4a, 0x22, 0x80, 3, 3);
    ShowIntroSceneryFrame(t * 9);
    DrawIntroSpriteBlock(0x0e, 0x1c, 0x70, 5, 3);
    ShowIntroSceneryFrame(t * 10);
    DrawIntroSpriteBlock(0x4d, 0x18, 0x60, 3, 2);
    ShowIntroSceneryFrame(t * 11);
    DrawIntroSpriteBlock(0x48, 0x14, 0x50, 2, 2);
    ShowIntroSceneryFrame(t * 12);
    DrawIntroSpriteBlock(0x76, 0x12, 0x50, 2, 1);
    ShowIntroSceneryFrame(t * 13);
    DrawIntroSpriteBlock(0x13, 0x12, 0x50, 1, 1);
    ShowIntroSceneryFrame(t * 14);
    if (episode == 1) {
        for (i = 0; i < 23; i++) {
            DrawIntroSpriteBlock(i % 2 * 2 + 0xdc, 0x11 - i / 2, i / 2 + 0x54, 1, 1);
            ShowIntroSceneryFrame((i + 14) * t);
        }
    }
    if (episode == 2) {
        DrawIntroSpriteBlock(0x27, 0x10, 0x50, 1, 1);
        ShowIntroSceneryFrame(t * 15);
        DrawIntroSpriteBlock(0x3b, 0x10, 0x50, 1, 1);
        ShowIntroSceneryFrame(t * 16);
        DrawIntroSpriteBlock(0x6e, 0x10, 0x50, 1, 1);
        ShowIntroSceneryFrame(t * 17);
    }
    if (episode == 3) {
        for (i = 0; i < 28; i++) {
            DrawIntroSpriteBlock(i % 4 + 0xe0, i / 4 + 0x12, 0x54 - i / 2, 1, 1);
            ShowIntroSceneryFrame((i + 14) * t);
        }
    }
    if (finishedEpisode) episode = finishedEpisode;
    if (demoState == 2 && isIntroSkipped) isDemoAborted = 1;
    isIntroSkipped = 0;
}
