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
STATUS BAR

Message boxes, the status line and status bar, score, and the game screen
frame.

Included by unit1.c (module 1135); see there.
*/

/* 0ACF2 [sub_0acf2, medium]: message box in the playfield: tile band, then
   text with a number */
void ShowPlayfieldMessage(byte *text, int16 n)
{
    register int16 x;
    register int16 tile = 0;
    int16 row;

    SelectActivePage(drawPageNumber);
    for (row = 5; row < 7; row++) {
        for (x = 2; x < 34; x += 2) {
            DrawSolidTile((tile % 3) * 32 + 0x4ea0, row * 0x280 + x + 40);
            tile++;
        }
    }
    WaitHard(10);
    DrawTextLine("                                ", 2, 82, 8, 1);
    DrawTextLine("                                ", 2, 81, 7, 1);
    DrawLargeBackedTextLine(text, 2, 90, 8, 0, n);
    DrawTextLine("                                ", 2, 105, 0, 1);
}

/* 0ADC1 [sub_0adc1, high]: status-line text on both pages */
void DrawStatusLine(byte *text, int16 color)
{
    SetDrawPage(!drawPageNumber);
    DrawTextLine(text, 0, 192, color, 0);
    SetDrawPage(!drawPageNumber);
    DrawTextLine(text, 0, 192, color, 0);
}

/* 0AE12 [sub_0ae12, high]: clear the status line on both pages */
void ClearStatusLine(void)
{
    SetDrawPage(!drawPageNumber);
    DrawTextLine("                                        ", 0, 192, 0, 1);
    SetDrawPage(!drawPageNumber);
    DrawTextLine("                                        ", 0, 192, 0, 1);
}

/* 0AE5F [sub_0ae5f, medium]: draw the 2x2 status-panel icon at cell (x1, y1)
   of the tile sheet on one page and at (x2, y2) on the other (weapon, portrait
   or the default icon) */
void DrawStatusIcon(byte x1, byte y1, byte x2, byte y2)
{
    if (statusIconKind == 20 || y1 >= 5) {
        SetDrawPage(!drawPageNumber);
        DrawSolidTile(x1 * 32 + y1 * 640 + 0x4b00, 0x17e3);
        DrawSolidTile(x1 * 32 + y1 * 640 + 0x4b20, 0x17e5);
        DrawSolidTile(x1 * 32 + y1 * 640 + 0x4d80, 0x1a63);
        DrawSolidTile(x1 * 32 + y1 * 640 + 0x4da0, 0x1a65);
        SetDrawPage(!drawPageNumber);
        DrawSolidTile(x2 * 32 + y2 * 640 + 0x4b00, 0x17e3);
        DrawSolidTile(x2 * 32 + y2 * 640 + 0x4b20, 0x17e5);
        DrawSolidTile(x2 * 32 + y2 * 640 + 0x4d80, 0x1a63);
        DrawSolidTile(x2 * 32 + y2 * 640 + 0x4da0, 0x1a65);
    }
}

/* 0AFDA [sub_0afda, high]: draw lives, bombs and power level in the status
   bar, both pages */
void DrawLivesBombsPower(void)
{
    byte color = 0;
    register int16 i;

    for (i = 0; i <= 1; i++) {
        if (i == 0) SetDrawPage(!drawPageNumber);
        if (i == 1) SetDrawPage(!drawPageNumber);
        DrawTextLine("  ", 35, 136, 0, 1);
        if (lives == 0) {
            color = 13;
        } else {
            color = 15;
        }
        DrawNumberFlushRight(lives, 36, 136, color, 0);
        DrawTextLine("  ", 35, 128, 0, 1);
        if (bombs == 0) {
            color = 13;
        } else {
            color = 15;
        }
        DrawNumberFlushRight(bombs, 36, 128, color, 0);
        DrawTextLine("  ", 35, 120, 0, 1);
        DrawNumberFlushRight(shotLimit + 1, 36, 120, 15, 0);
    }
}

/* 0B0D9: add points (scaled by difficulty), keep the high score, redraw */
void AddScore(int16 points)
{
    register int16 i;

    kills++;
    if (difficulty == 1) points = points / 4;
    if (difficulty == 2) points = points / 2;
    score += points;
    if (score > hiScore) hiScore = score;
    if (!isHiScoreShown && hiScore == score) {
        outport(0x3ce, 0x105);
        DrawSolidTile(0x4f80, 0x524);
        DrawSolidTile(0x5200, 0x7a4);
        DrawSolidTile(0x5480, 0xa24);
        outport(0x3ce, 5);
        isHiScoreShown = 1;
    }
    for (i = 0; i <= 1; i++) {
        if (i == 0) SetDrawPage(!drawPageNumber);
        if (i == 1) SetDrawPage(!drawPageNumber);
        DrawTextVertical("        ", 37, 8, 0, 1);
        DrawNumberVertical(score, 37, 64, 15, 0);
        if (score == hiScore) {
            DrawTextVertical("        ", 35, 8, 0, 1);
            DrawNumberVertical(hiScore, 35, 64, 15, 0);
        }
    }
}

/* 0B256: draw the whole game screen frame and status bar on both pages */
void DrawGameScreen(void)
{
    register int16 x;
    register int16 y;
    int16 page;
    int16 n = 0;
    byte color = 0;

    for (page = 0; page <= 1; page++) {
        if (page == 0) SetDrawPage(!drawPageNumber);
        if (page == 1) ToggleDrawPage();
        FillDrawPage(0, 0);
        SDL_ONLY(SceneShutters(drawPageNumber, n);)
        outport(0x3ce, 0x105);
        for (y = 0; y < 12; y++) {
            for (x = 0; x < 20; x++) {
                DrawSolidTile(x * 32 + y * 640 + 0x4b00, x * 2 + y * 640);
            }
        }
        for (y = 1; y < 11; y++) {
            for (x = 2; x < 34; x += 2) {
                DrawSolidTile((n % 3) * 32 + 0x4ea0, y * 640 + x);
                n++;
            }
        }
        if (page == 0 && score >= hiScore) {
            outport(0x3ce, 0x105);
            DrawSolidTile(0x4f80, 0x524);
            DrawSolidTile(0x5200, 0x7a4);
            DrawSolidTile(0x5480, 0xa24);
            outport(0x3ce, 5);
            isHiScoreShown = 1;
        }
        outport(0x3ce, 5);
        DrawTextVertical("        ", 37, 8, 0, 1);
        DrawNumberVertical(score, 37, 64, 15, 0);
        DrawTextVertical("        ", 35, 8, 0, 1);
        DrawNumberVertical(hiScore, 35, 64, 15, 0);
        DrawTextLine("  ", 35, 136, 0, 1);
        if (lives == 0) {
            color = 13;
        } else {
            color = 15;
        }
        DrawNumberFlushRight(lives, 36, 136, color, 0);
        DrawTextLine("  ", 35, 128, 0, 1);
        if (bombs == 0) {
            color = 13;
        } else {
            color = 15;
        }
        DrawNumberFlushRight(bombs, 36, 128, color, 0);
        DrawTextLine("  ", 35, 120, 0, 1);
        DrawNumberFlushRight(shotLimit + 1, 36, 120, 15, 0);
        if (powerLevel == 0) {
            DrawActorTile(6, 36, 80);
        } else {
            DrawActorTile(powerLevel + 5, 36, 80);
        }
    }
    SetOption(optionType);
    outport(0x3ce, 0x105);
    DrawStatusIcon(9, 1, 11, 1);
    gameTickCount = 15;
}

/* 0B53F [sub_0b53f, medium]: redraw the game screen and flash it in (after a
   restart) */
void FlashInGameScreen(void)
{
    register int16 i = 0;

    if (powerLevel == 0) {
        powerLevel++;
        DrawGameScreen();
        powerLevel--;
    } else {
        DrawGameScreen();
    }
    SetOption(optionType);
    i = 15;
    while (i != 0) {
        i--;
        while (gameTickCount < 11)
            IDLE();  /* VOID */
        gameTickCount = 0;
        ToggleDrawPage();
    }
    ClearStatusLine();
    DrawStatusIcon(9, 1, 11, 1);
}
