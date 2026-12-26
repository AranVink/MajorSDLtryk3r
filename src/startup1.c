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
STARTUP, PART 1

The Apogee logo and the startup sequence.

Included by unit1.c (module 1135); see there.
*/

/* 03DF4 [sub_03df4, medium]: draw the 11 animated sprites of the Apogee logo,
   shifted up by logoShiftY */
void DrawLogoSprites(void)
{
    byte i = 0;

    for (i = 0; i < 11; i++) {
        DrawSpriteClipped(i % 4 + 226, logoSpriteX[i], logoSpriteY[i] - logoShiftY);
    }
}

/* 03E4D: Apogee logo animation, timed to apogfnf1.imf */
void ShowApogeeLogo(void)
{
    register int16 total;
    register int16 step;

    step = 35;
    total = 580;

    outport(0x3ce, 5);
    SelectActivePage(drawPageNumber);
    SetDrawPage(!drawPageNumber);
    logoShiftY = 19;
    DrawLogoSprites();
    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    StartMusic("apogfnf1.imf");
    gameTickCount = 0;
    CopyPageTimed(!drawPageNumber, 0, 25);
    SetDrawPage(!drawPageNumber);

    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    PageFlipAndWait(total - step * 7);

    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    DrawSpriteBlockClipped(66, 0, 144, 5, 3);
    PageFlipAndWait(total - step * 6);

    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    DrawSpriteBlockClipped(60, 4, 96, 6, 6);
    PageFlipAndWait(total - step * 5);

    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    DrawSpriteBlockClipped(71, 10, 64, 4, 4);
    PageFlipAndWait(total - step * 4);

    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    DrawSpriteBlockClipped(97, 14, 64, 3, 2);
    PageFlipAndWait(total - step * 3);

    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    DrawSpriteBlockClipped(9, 14, 32, 1, 3);
    DrawSpriteBlockClipped(16, 16, 48, 4, 2);
    PageFlipAndWait(total - step * 2);

    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    DrawSpriteBlockClipped(9, 14, 32, 2, 3);
    DrawSpriteBlockClipped(56, 18, 48, 4, 2);
    PageFlipAndWait(total - step);

    DrawSpriteBlockClipped(146, 14, 32, 6, 3);
    DrawSpriteBlockClipped(9, 14, 32, 5, 3);
    DrawSpriteBlockClipped(95, 24, 32, 2, 4);
    PageFlipAndWait(total);

    DrawSpriteBlockClipped(9, 14, 32, 6, 3);
    DrawLogoSprites();
    PageFlip();
}

/* 0416B: allocate buffers, load fonts, title/credits sequence, load actors */
void Startup(void)
{
    register int16 i = 0;

    mapData = farcalloc(16764L, 2L);
    fontTiles = malloc(3582);
    introTiles = malloc(38400U);
    actors2Tiles = malloc(38400U);
    actors3Tiles = malloc(28800U);
    maskedTiles = malloc(38400U);
    fullscreenImage = mapData;
    fontBackground = malloc(4000);

    if (mapData == NULL) exit(0);
    if (fontTiles == NULL) exit(0);
    if (introTiles == NULL) exit(0);
    if (actors2Tiles == NULL) exit(0);
    if (actors3Tiles == NULL) exit(0);
    if (maskedTiles == NULL) exit(0);
    if (fontBackground == NULL) exit(0);

    LoadGroupEntryData2("fontdr.dr1", fontTiles, 3528);
    LoadFontBackground("fontback.dr1");
    LoadDigitizedSounds();
    SetVideoMode(0);
    SelectDrawPage(0);
    SelectActivePage(0);

    if (!IsVideoModeEGA()) {
        textmode(3);
        printf("\nerror: EGA not detected.\n");
        printf("you must have a EGA or VGA card to run this game.\n");
        isStartupAborted = 1;
        return;
    }

    LoadGroupEntryData("xmsk.dr1", introTiles, 38400U);

    DrawLargeBackedTextLine("ATTENTION", 10, 60, 0, 0, 0);
    DrawTextLine("This game is NOT shareware.", 6, 88, 2, 0);
    DrawTextLine("Please do not distribute it.", 6, 96, 2, 0);
    DrawTextLine("Thanks.", 6, 104, 2, 0);
    DrawTextLine("Apogee Software Productions", 6, 124, 10, 0);
    WaitSpinner(2, 133, 124);

    if (isLogoEnabled) ShowApogeeLogo();

    SetDrawPage(!drawPageNumber);
    WaitUntilTick(730);
    DrawLargeBackedTextLine("PRESENTS", 12, 96, 0, 0, 0);
    WaitUntilTick(900);
#ifdef PLATFORM_SDL
    /* The --metal fanfare is longer. Any key skips the rest. */
    lastScancode = 0;
    while (RecordingIsFanfarePlaying() && lastScancode == 0)
        IDLE();
#endif
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 11);
    outport(0x3ce, 5);
    DrawLogoSprites();
    CopyPage(!drawPageNumber, 10);
    SelectActivePage(drawPageNumber);
    WaitHard(33);

    StartMusic("rockit.imf");
    DrawTextLine("A Game by", 15, 56, 10, 0);
    DrawLargeTextLine("ALLEN H.BLUM III", 4, 72, 2, 0);
    DrawTextLine("and", 18, 96, 2, 0);
    DrawLargeTextLine("GARY SIROIS", 8, 112, 2, 0);
    DrawTextLine("and", 18, 136, 2, 0);
    DrawLargeTextLine("ROBERT PRINCE", 6, 152, 2, 0);
    lastScancode = 0;

    for (i = 0; i < 117 && isLogoEnabled == 1 && lastScancode == 0; i++) {
        WaitHard(10);
        if (i == 18) DrawLargeBackedTextLine("ALLEN H.BLUM III", 4, 72, 0, 0, 0);
        if (i == 35) DrawTextLine("and", 18, 96, 10, 0);
        if (i == 72) DrawLargeBackedTextLine("GARY SIROIS", 8, 112, 0, 0, 0);
        if (i == 90) DrawTextLine("and", 18, 136, 10, 0);
        if (i == 108) DrawLargeBackedTextLine("ROBERT PRINCE", 6, 152, 0, 0, 0);
    }

    LoadTilesToEGA("borderp.dr1", 19200, 7680);

    if (episode == 1) {
        LoadGroupEntryData("actors2.dr1", actors2Tiles, 38400U);
        LoadGroupEntryData("actors3.dr1", actors3Tiles, 28800U);
    }
    if (episode == 2) {
        LoadGroupEntryData("actors2.dr2", actors2Tiles, 38400U);
        LoadGroupEntryData("actors3.dr2", actors3Tiles, 28800U);
    }
    if (episode == 3) {
        LoadGroupEntryData("actors2.dr3", actors2Tiles, 38400U);
        LoadGroupEntryData("actors3.dr3", actors3Tiles, 28800U);
    }

    lastScancode = 0;
}
