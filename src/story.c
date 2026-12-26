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
STORY AND BRIEFINGS

The story, instructions, mission briefings and level start messages.

Included by unit3.c (module 2D41); see there.
*/

/* 1FF59 */
void ShowStory(void)
{
    byte page = 0;

    FillDrawPage(0, 11);
    FadeOutCustom(0);
    LoadGroupEntryData("xintro.dr1", introTiles, 38400);
    LoadTilesetIfChanged("xintrob.dr1");
    DrawTextFrame(20, 0, 0x13, 0xc0, 2, 0, 0);
    while (page < 4 && !isPageSkip) {
        ShowTextFilePage("storya.ms1", page);
        switch (page) {
        case 0:
            DrawIntroTileBlock(0x28, 6, 0x10, 0x0e, 5);
            break;
        case 1:
            DrawIntroTileBlock(0x0e, 0x19, 0x60, 2, 2);
            DrawIntroTileBlock(0x36, 0x1d, 0x60, 1, 2);
            break;
        case 2:
            DrawIntroTileBlock(0x8c, 6, 0x58, 0x0e, 5);
            break;
        case 3:
            DrawIntroSpriteBlock(0x64, 0x0c, 0x7c, 8, 3);
            break;
        }
        WaitForNextPage(2, 0x24, 0xb0);
        if (lastScancode == 0x48 || lastScancode == 0x4b || lastScancode == 0x49) {
            page--;
            if (page < 1) page = 0;
        } else {
            page++;
        }
    }
    lastScancode = 0;
    isPageSkip = 0;
}

/* 200D3 */
void ShowInstructions(void)
{
    byte page = 0;
    register int16 i = 0;

    FillDrawPage(0, 11);
    FadeOutCustom(0);
    LoadActorTileData();
    DrawTextFrame(20, 0, 0x13, 0xc0, 2, 0, 0);
    while (page < 9 && !isPageSkip) {
        ShowTextFilePage("instruca.ms1", page);
        switch (page) {
        case 0:
            DrawSpriteBlockClipped2(0x353, 7, 2, 0x0d, 0x10);
            DrawSolidTileBlock(0x0d, 1, 2, 2, 3, 2);
            DrawSolidTileBlock(0x0d, 1, 2, 2, 0x21, 2);
            break;
        case 1:
            DrawSpriteBlockClipped2(0x372, 1, 1, 3, 0x34);
            DrawSpriteBlockClipped2(0, 2, 2, 3, 0x51);
            DrawSpriteBlockClipped2(0x374, 1, 1, 3, 0x77);
            break;
        case 2:
            DrawSpriteBlockClipped2(0x1c, 2, 1, 6, 0x2c);
            for (i = 0; i < 18; i += 3) {
                DrawSprite(i / 3 + 6, i + 12, 0x2c);
            }
            break;
        case 3:
            DrawSpriteBlockClipped2(0xc8, 2, 2, 2, 0x24);
            DrawSprite(0x0d, 3, 0x44);
            DrawSprite(0x0e, 3, 0x64);
            DrawSprite(0x0f, 3, 0x84);
            break;
        case 4:
            DrawSprite(0x24c, 3, 0x2b);
            DrawSprite(0x274, 3, 0x4b);
            DrawSprite(0x258, 3, 0x6b);
            DrawSprite(0x230, 3, 0x2b);
            DrawSprite(0x230, 3, 0x4b);
            DrawSprite(0x230, 3, 0x6b);
            break;
        case 5:
            DrawSprite(0x260, 3, 0x2b);
            DrawSprite(0x244, 3, 0x43);
            DrawSprite(0x26c, 3, 0x63);
            DrawSprite(0x10, 0x14, 0x35);
            DrawSprite(0x230, 3, 0x2b);
            DrawSprite(0x230, 3, 0x43);
            DrawSprite(0x230, 3, 0x63);
            break;
        case 6:
            DrawSprite(0x20, 5, 0x40);
            DrawSprite(0x0c, 0x0d, 0x40);
            DrawSpriteBlockClipped2(0, 2, 2, 4, 0x5a);
            DrawSpriteBlockClipped2(0, 2, 2, 0x0c, 0x5a);
            DrawSpriteBlockClipped2(0, 2, 2, 0x1a, 0x3a);
            DrawSpriteBlockClipped2(0, 2, 2, 0x1a, 0x7a);
            DrawSpriteBlockClipped2(2, 2, 2, 0x15, 0x5a);
            DrawSpriteBlockClipped2(4, 2, 2, 0x1f, 0x5a);
            DrawTextLine(keyNames[scancodeFire], 4, 0x78, 10, 0);
            DrawTextLine(keyNames[scancodeBomb], 0x0b, 0x78, 10, 0);
            DrawTextLine(keyNames[scancodeNorth], 0x1b, 0x58, 10, 0);
            DrawTextLine(keyNames[scancodeSouth], 0x1a, 0x98, 10, 0);
            DrawTextLine(keyNames[scancodeWest], 0x15, 0x78, 10, 0);
            DrawTextLine(keyNames[scancodeEast], 0x1f, 0x78, 10, 0);
            break;
        }
        WaitForNextPage(2, 0x24, 0xb0);
        if (lastScancode == 0x48 || lastScancode == 0x4b || lastScancode == 0x49) {
            page--;
            if (page < 1) page = 0;
        } else {
            page++;
        }
    }
    lastScancode = 0;
    isPageSkip = 0;
}

/* 20585 [sub_20585, medium]: animate the mission briefing pilot */
void AnimateBriefingPilot(byte n)
{
    byte f = briefingAnimFrame, k = 0;

    outport(0x3ce, 0x105);
    for (k = 0; k < 1; k++) {
        SetDrawPage(!drawPageNumber);
        if (isBriefingPilotExtra) DrawIntroTileBlock2(0x57, 0x15, 0x68, 2, 1);
        else DrawIntroTileBlock2(n * 20 + 0x41, 0x15, 0x68, 2, 1);
        DrawIntroTileBlock2(f * 20 + 0x23, 0x0c, 0x2b, 1, 1);
        DrawIntroTileBlock2(f + 0x43, 0x0e, 0x2b, 1, 1);
        DrawIntroTileBlock2(f + 0x5b, 0x10, 0x1b, 1, 1);
        DrawIntroTileBlock2(f + 0x47, 0x10, 0x2b, 1, 1);
        DrawIntroTileBlock2(f + 0x5b, 0x16, 0x1b, 1, 1);
        DrawIntroTileBlock2(f + 0x43, 0x18, 0x2b, 1, 1);
        DrawIntroTileBlock2(f * 20 + 0x23, 0x1a, 0x2b, 1, 1);
    }
    outport(0x3ce, 5);
    if (drawPageNumber) briefingAnimFrame++;
    if (briefingAnimFrame > 3) briefingAnimFrame = 0;
}

/* defined between the local array templates of 1FCC2 and 20714 */
/* ---- initialized data, DGROUP 3adf-3adf (generated by tools/gendata.py) ---- */
byte briefingAnimFrame = 0;


/* 20714 [sub_20714, high]: mission briefing text */
void ShowMissionBriefing(void)
{
    byte counts[12] = { 4, 3, 1, 3,  3, 1, 2, 2,  3, 2, 2, 2 };
    byte starts[12] = { 0, 4, 7, 8,  0, 3, 4, 6,  0, 3, 5, 7 };
    byte flags[12]  = { 1, 1, 0, 1,  1, 0, 1, 1,  1, 1, 1, 1 };
    char *names[3] = { "mistext.ms1", "mistext.ms2", "mistext.ms3" };
    register int16 i, unused;

    endTextSection = 20;
    switch (levelNum) {
    case 0: case 12: case 24: endTextSection = 0; break;
    case 3: case 15: case 27: endTextSection = 1; break;
    case 6: case 18: case 30: endTextSection = 2; break;
    case 9: case 21: case 33: endTextSection = 3; break;
    }
    if (endTextSection == 20) return;
    if (demoState == 2) return;
    LoadFullscreenImage("mission.dr1");
    RevealFullscreenImage(4);
    RevealFullscreenImage(2);
    RevealFullscreenImage(1);
    SetDrawPage(!drawPageNumber);
    RevealFullscreenImage(1);
    SetDrawPage(drawPageNumber);
    for (i = 0; i < counts[(episode - 1) * 4 + endTextSection]; i++) {
        ShowEndTextSection(names[episode - 1], starts[(episode - 1) * 4 + endTextSection] + i);
        if (counts[(episode - 1) * 4 + endTextSection] - 1 == i && flags[(episode - 1) * 4 + endTextSection] == 1) isBriefingPilotExtra = 1;
        WaitSpinner(2, 0x151, 0xb8);
        gameTickCount = 15;
    }
    isBriefingPilotExtra = 0;
    lastScancode = 0;
    isBombKeyDown = 0;
    cmdBomb = 0;
    SelectActivePage(drawPageNumber);
}

/* 20927 [sub_20927, medium]: draw the portrait of the level-start message
   sender in the status panel */
void DrawMessagePortrait(void)
{
    outport(0x3ce, 0x105);
    DrawStatusIcon(statusIconKind * 4 + 1, episode * 2 + 3, statusIconKind * 4 + 1, episode * 2 + 3);
    outport(0x3ce, 5);
}

/* 2097C [sub_2097c, medium]: level start message */
void ShowLevelStartMessage(void)
{
    statusIconKind = 20;
    switch (levelNum) {
    case 2: case 14: case 26: statusIconKind = 0; break;
    case 5: case 17: case 29: statusIconKind = 1; break;
    case 8: case 20: case 32: statusIconKind = 2; break;
    case 11: case 23: case 35: statusIconKind = 3; break;
    }
    if (statusIconKind != 20) {
        DrawMessagePortrait();
        DrawStatusLine(levelStartMessages[(episode - 1) * 4 + statusIconKind], 4);
        SelectActivePage(drawPageNumber);
        WaitSpinner(2, 0x153, 0xc0);
        ClearStatusLine();
        gameTickCount = 15;
        lastScancode = 0;
        isBombKeyDown = 0;
        cmdBomb = 0;
    }
}
