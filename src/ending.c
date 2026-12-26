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
ENDING

The ending animation and the episode end texts and pictures.

Included by unit3.c (module 2D41); see there.
*/

/* 1F0FA [sub_1f0fa, low]: next ending frame: star field and
   DrawIntroScenery */
void ShowEndingSceneryFrame(int16 t)
{
    NextIntroFrame(t);
    DrawStarField();
    DrawIntroScenery();
}

/* 1F114 [sub_1f114, low]: next ending frame: star field and the 6x6 tile
   object 0x86 */
void ShowEndingFrameBigObject(int16 t)
{
    NextIntroFrame(t);
    DrawStarField();
    DrawIntroTileBlock(0x86, 0x1c, 0x60, 6, 6);
}

/* 1F140 [sub_1f140, medium]: draw a w x h block of masked glyphs from
   introTiles */
void DrawIntroGlyphBlock(int16 off, int16 x, int16 y, int16 w, int16 h, int16 color)
{
    register int16 i, j;

    if (!isIntroSkipped) {
        y = y * 8;
        outport(0x3ce, 5);
        for (j = 0; j < h; j++) {
            for (i = 0; i < w; i++) {
                DrawLargeGlyph(introTiles + off + i * 32 + j * 640, i * 2 + x, j * 16 + y, color);
            }
        }
        outport(0x3ce, 0x105);
    }
}

/* 1F1D1 [sub_1f1d1, medium]: next ending frame: the full 20x12 tile picture */
void ShowEndingPictureFrame(int16 t)
{
    NextIntroFrame(t);
    DrawIntroTileBlock(0, 0, 0, 0x14, 0x0c);
}

/* 1F1F0 [sub_1f1f0, low]: next ending frame: the full tile picture with two
   blocks of large glyphs over it */
void ShowEndingPictureWithText(int16 t)
{
    NextIntroFrame(t);
    DrawIntroTileBlock(0, 0, 0, 0x14, 0x0c);
    DrawIntroGlyphBlock(0x100, 6, 10, 8, 7, 0);
    DrawIntroGlyphBlock(0x12a0, 0x11, 10, 9, 7, 0);
}

/* 1F249 [sub_1f249, medium]: ending animation */
void PlayEndingAnimation(void)
{
    int16 t = 25;
    register int16 i = 0;
    int16 a = 0, b = 0;

    isIntroSkipped = 0;
    lastScancode = 0;
    LoadGroupEntryData("xintro.dr1", introTiles, 38400);
    LoadTilesetIfChanged("xintrob.dr1");
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 6);
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 6);
    PageFlip();

    RandomizeStarField();
    gameTickCount = 0;
    DrawStarField();
    DrawIntroScenery();
    ShowEndingSceneryFrame(100);
    gameTickCount = 0;
    ShowEndingSceneryFrame(t * 2);
    DrawIntroSpriteBlock(0x20, 0x22, 0x80, 1, 1);
    ShowEndingSceneryFrame(t * 3);
    DrawIntroSpriteBlock(0x5b, 0x20, 0x80, 1, 1);
    ShowEndingSceneryFrame(t * 4);
    DrawIntroSpriteBlock(0x0c, 0x1e, 0x80, 2, 1);
    ShowEndingSceneryFrame(t * 5);
    DrawIntroSpriteBlock(0x5a, 0x1e, 0x80, 1, 1);
    ShowEndingSceneryFrame(t * 6);
    DrawIntroSpriteBlock(0x59, 0x1c, 0x80, 1, 1);
    ShowEndingSceneryFrame(t * 7);
    DrawIntroSpriteBlock(0x45, 0x18, 0x80, 3, 1);
    ShowEndingSceneryFrame(t * 8);
    if (!isIntroSkipped) StartSound(0x1c);
    DrawIntroSpriteBlock(0x40, 0x10, 0x80, 5, 2);
    ShowEndingSceneryFrame(t * 9);
    DrawIntroSpriteBlock(4, 2, 0x80, 8, 3);
    ShowEndingSceneryFrame(t * 10);
    DrawIntroSpriteBlock(0, 0, 0x70, 4, 5);
    ShowEndingSceneryFrame(t * 11);
    NextIntroFrame(t * 14);

    RandomizeStarField();
    gameTickCount = 0;
    for (i = 0; i < 49; i++) {
        ScrollStarField(0xff);
        a = !a;
        if (i % 8 == 0 && !isIntroSkipped) StartSound(0x18);
        DrawIntroSpriteBlock(a * 60 + 0x84, b, 0x50, 8, 3);
        NextIntroFrame(i * 12);
        if (a) b++;
    }
    SB_StopSound();

    RandomizeStarField();
    gameTickCount = 0;
    DrawStarField();
    DrawIntroTileBlock(0x86, 0x1c, 0x60, 6, 6);
    ShowEndingFrameBigObject(t * 4);
    if (!isIntroSkipped) StartSound(0x11);
    DrawIntroSpriteBlock(0x80, 0x22, 0x90, 3, 3);
    ShowEndingFrameBigObject(t * 5);
    ShowEndingFrameBigObject(t * 6);
    if (!isIntroSkipped) StartSound(0x11);
    DrawIntroSpriteBlock(0x80, 0x22, 0x90, 3, 3);
    ShowEndingFrameBigObject(t * 7);
    ShowEndingFrameBigObject(t * 8);
    if (!isIntroSkipped) StartSound(0x1d);
    DrawIntroSpriteBlock(0x4a, 0x22, 0x90, 3, 3);
    ShowEndingFrameBigObject(t * 9);
    DrawIntroSpriteBlock(0x0e, 0x1c, 0x80, 5, 3);
    ShowEndingFrameBigObject(t * 10);
    DrawIntroSpriteBlock(0x4d, 0x18, 0x70, 3, 2);
    ShowEndingFrameBigObject(t * 11);
    DrawIntroSpriteBlock(0x48, 0x14, 0x60, 2, 2);
    ShowEndingFrameBigObject(t * 12);
    DrawIntroSpriteBlock(0x76, 0x12, 0x60, 2, 1);
    ShowEndingFrameBigObject(t * 13);
    DrawIntroSpriteBlock(0x13, 0x12, 0x60, 1, 1);
    ShowEndingFrameBigObject(t * 14);
    for (i = 0; i < 14; i++) {
        DrawIntroSpriteBlock(i % 4 + 0xe0, i / 4 + 0x12, 100 - i / 2, 1, 1);
        ShowEndingFrameBigObject((i + 14) * t);
    }

    if (!isIntroSkipped) {
        LoadGroupEntryData("kiss.dr3", introTiles, 0x2300);
        LoadTilesetIfChanged("finalpic.dr3");
        ClearDrawPage();
        DrawIntroTileBlock(0, 0, 0, 0x14, 0x0c);
        a = 1;
        b = 0;
        gameTickCount = 0;
        DrawIntroGlyphBlock(0, b + 1, 10, 8, 7, 0);
        DrawIntroGlyphBlock(0x1180, 0x16 - b, 10, 9, 7, 0);
        ShowEndingPictureFrame(t * 12);
        gameTickCount = 0;
        for (i = 0; i < 12; i++) {
            a = !a;
            DrawIntroGlyphBlock(a * 256, b + 1, 10, 8, 7, 0);
            DrawIntroGlyphBlock(a * 288 + 0x1180, 0x16 - b, 10, 9, 7, 0);
            if (a) b++;
            ShowEndingPictureFrame(i * 35);
        }
        gameTickCount = 0;
        DrawIntroGlyphBlock(0x100, 6, 10, 8, 7, 0);
        DrawIntroGlyphBlock(0x12a0, 0x11, 10, 9, 7, 0);
        DrawIntroGlyphBlock(0x200, 0x13, 0x13, 1, 1, 7);
        ShowEndingPictureWithText(t);
        DrawIntroGlyphBlock(0x480, 0x12, 0x12, 2, 2, 7);
        ShowEndingPictureWithText(t * 2);
        DrawIntroGlyphBlock(0x980, 0x12, 0x12, 2, 2, 0x0f);
        ShowEndingPictureWithText(t * 3);
        DrawIntroGlyphBlock(0xe80, 0x12, 0x12, 2, 2, 0x0f);
        ShowEndingPictureWithText(t * 4);
        DrawIntroGlyphBlock(0xec0, 0x12, 0x12, 2, 2, 0x0f);
        ShowEndingPictureWithText(t * 5);
        DrawIntroGlyphBlock(0x9c0, 0x12, 0x12, 2, 2, 0x0f);
        ShowEndingPictureWithText(t * 6);
        DrawIntroGlyphBlock(0x4c0, 0x12, 0x12, 2, 2, 0x0f);
        ShowEndingPictureWithText(t * 7);
        DrawIntroGlyphBlock(0x220, 0x13, 0x13, 1, 1, 7);
        ShowEndingPictureWithText(t * 8);
        DrawIntroGlyphBlock(0x200, 0x13, 0x13, 1, 1, 7);
        ShowEndingPictureWithText(t * 9);
        ShowEndingPictureWithText(t * 20);
        SetDrawPage(!drawPageNumber);
        FillDrawPage(0, 6);
        SetDrawPage(!drawPageNumber);
        FillDrawPage(0, 6);
        lastScancode = 0;
    }
    isIntroSkipped = 0;
}

/* 1FA0F [sub_1fa0f, medium]: show an end text section on both pages */
void ShowEndTextSection(char *name, byte section)
{
    byte j, k;

    for (k = 0; k < 2; k++) {
        SetDrawPage(!drawPageNumber);
        for (j = 0; j < 6; j++) {
            DrawTextLine("                                    ", 2, (j + 18) * 8, 0, 1);
        }
        DrawTextFileSection(name, section);
    }
}

/* 1FA7F [sub_1fa7f, high]: episode end text */
void ShowEpisodeEndText(void)
{
    char *names[3] = { "endtext.ms1", "endtext.ms2", "endtext.ms3" };
    byte pad, count = 0, i = 0, flag = 0;

    endTextSection = 0;
    switch (episode) {
    case 1: count = 3; flag = 1; break;
    case 2: count = 3; flag = 0; break;
    case 3: count = 2; flag = 1; break;
    }
    if (demoState != 2) {
        LoadFullscreenImage("mission.dr1");
        RevealFullscreenImage(4);
        RevealFullscreenImage(2);
        RevealFullscreenImage(1);
        SetDrawPage(!drawPageNumber);
        RevealFullscreenImage(1);
        SelectActivePage(drawPageNumber);
        for (i = 0; i < count; i++) {
            ShowEndTextSection(names[episode - 1], i);
            if (i == count - 1 && flag == 1) isBriefingPilotExtra = 1;
            WaitSpinner(2, 0x151, 0xb8);
            gameTickCount = 15;
        }
        isBriefingPilotExtra = 0;
        lastScancode = 0;
        isBombKeyDown = 0;
        cmdBomb = 0;
        SelectActivePage(drawPageNumber);
        endTextSection = 20;
    }
}

/* 1FBBB [sub_1fbbb, medium]: episode finished */
void FinishEpisode(void)
{
    byte ep = episode;

    isGameOver = 1;
    isEndingIntro = 1;
    SelectActivePage(drawPageNumber);
    SetDrawPage(drawPageNumber);
    FillDrawPage(0, 11);
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 11);
    SelectActivePage(drawPageNumber);
    ShowFinalPicture();
    ShowEpisodeEndText();
    finishedEpisode = episode;
    if (episode != 3) {
        finishedEpisode = episode;
        PlayIntroAnimation();
        finishedEpisode = 0;
    } else {
        PlayEndingAnimation();
    }
    finishedEpisode = 0;
    ShowLevelComplete(2);
#ifdef PLATFORM_DOS
    ShowGameTotals(0);      /* sic: no parameters */
#else
    ShowGameTotals();
#endif
    FillDrawPage(0, 11);
    SetDrawPage(drawPageNumber);
    FillDrawPage(0, 0);
    SelectActivePage(drawPageNumber);
    CheckHighScoreAndShow();
    episode = ep;
    isGameOver = 0;
    isEndingIntro = 0;
}

/* 1FCA3 [sub_1fca3, medium]: next frame of the final picture: the full 20x12
   tile picture */
void ShowFinalPictureFrame(int16 t)
{
    NextIntroFrame(t);
    DrawIntroTileBlock(0, 0, 0, 0x14, 0x0c);
}

/* 1FCC2 [sub_1fcc2, medium]: episode final picture (int: FinishEpisode calls
   it undeclared) */
int16 ShowFinalPicture(void)
{
    register int16 t = 25;
    char *names[3] = { "final1.dr1", "final2.dr2", "final3.dr3" };

    isIntroSkipped = 0;
    lastScancode = 0;
    LoadGroupEntryData("xintro.dr1", introTiles, 38400);
    LoadTilesetIfChanged(names[episode - 1]);
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 6);
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 6);
    PageFlip();
    gameTickCount = 0;
    DrawIntroTileBlock(0, 0, 0, 0x14, 0x0c);
    if (!isIntroSkipped) StartSound(0x1a);
    ShowFinalPictureFrame(125);
    gameTickCount = 0;
    DrawIntroSpriteBlock(0x20, 0x22, 0x80, 1, 1);
    ShowFinalPictureFrame(t);
    if (!isIntroSkipped) StartSound(0x1a);
    DrawIntroSpriteBlock(0x5b, 0x20, 0x80, 1, 1);
    ShowFinalPictureFrame(t * 2);
    DrawIntroSpriteBlock(0x0c, 0x1e, 0x80, 2, 1);
    ShowFinalPictureFrame(t * 3);
    if (!isIntroSkipped) StartSound(0x1a);
    DrawIntroSpriteBlock(0x5a, 0x1e, 0x80, 1, 1);
    ShowFinalPictureFrame(t * 4);
    if (!isIntroSkipped) StartSound(0x1a);
    DrawIntroSpriteBlock(0x59, 0x1c, 0x80, 1, 1);
    ShowFinalPictureFrame(t * 5);
    DrawIntroSpriteBlock(0x45, 0x18, 0x80, 3, 1);
    ShowFinalPictureFrame(t * 6);
    if (!isIntroSkipped) StartSound(0x1c);
    DrawIntroSpriteBlock(0x40, 0x10, 0x80, 5, 2);
    ShowFinalPictureFrame(t * 7);
    DrawIntroSpriteBlock(4, 2, 0x80, 8, 3);
    ShowFinalPictureFrame(t * 8);
    DrawIntroSpriteBlock(0, 0, 0x70, 4, 5);
    ShowFinalPictureFrame(t * 9);
    if (!isIntroSkipped) StartSound(0x1a);
    NextIntroFrame(t * 14);
}
