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
CHEAT CODES

Cheat code entry.

Included by unit3.c (module 2D41); see there.
*/

/* 1D41C [sub_1d41c, high]: wait for the "CHEAT" key sequence */
void WaitForCheatSequence(void)
{
    byte done = 0;

    while (!done) {
        if (lastScancode != 0 && lastScancode < 0x80) {
            switch (lastScancode) {
            case 0x2e: if (cheatCodeStep == 0) cheatCodeStep++; break;
            case 0x23: if (cheatCodeStep == 1) cheatCodeStep++; break;
            case 0x12: if (cheatCodeStep == 2) cheatCodeStep++; break;
            case 0x1e: if (cheatCodeStep == 3) cheatCodeStep++; break;
            case 0x14: if (cheatCodeStep == 4) { cheatCodeStep++; done = 1; } break;
            default:   cheatCodeStep = 0; done = 1;
            }
        } else {
            printf("in/n");
        }
    }
}

/* 1D4BB [sub_1d4bb, high]: return 0 */
int16 ReturnZero(void)
{
    return 0;
}

/* 1D4BE [sub_1d4be, medium]: cheat code entry (TAB+TECH / CHEAT) */
void CheckCheatCodes(void)
{
    byte tdone = 0;
    byte cdone = 0;

    if (isCheatAllowed != 0) return;
    if (cheatCodeStep == 20) return;

    if (!(lastScancode & 0x80)) {
        if (isKeyTab) {
            tdone = 0;
            if (lastScancode == 0x14) {
                while (!tdone) {
                    if (lastScancode != 0 && lastScancode < 0x80) {
                        switch (lastScancode) {
                        case 0x14: if (cheatCode2Step == 0) cheatCode2Step++; break;
                        case 0x12: if (cheatCode2Step == 1) cheatCode2Step++; break;
                        case 0x2e: if (cheatCode2Step == 2) cheatCode2Step++; break;
                        case 0x23: if (cheatCode2Step == 3) { cheatCode2Step++; tdone = 1; } break;
                        default:   cheatCode2Step = 0; tdone = 1;
                        }
                    }
                }
            }
        } else {
            cdone = 0;
            if (lastScancode == 0x2e) {
                while (!cdone) {
                    if (lastScancode != 0 && lastScancode < 0x80) {
                        switch (lastScancode) {
                        case 0x2e: if (cheatCodeStep == 0) cheatCodeStep++; break;
                        case 0x23: if (cheatCodeStep == 1) cheatCodeStep++; break;
                        case 0x12: if (cheatCodeStep == 2) cheatCodeStep++; break;
                        case 0x1e: if (cheatCodeStep == 3) cheatCodeStep++; break;
                        case 0x14: if (cheatCodeStep == 4) { cheatCodeStep++; cdone = 1; } break;
                        default:   cheatCodeStep = 0; cdone = 1;
                        }
                    }
                }
            }
        }
    }

    if (cheatCodeStep == 5 && isShareware == 0) {
        cheatCodeStep = 20;
        isCheatAllowed = 1;
        SetDrawPage(drawPageNumber);
        SelectActivePage(drawPageNumber);
        DrawTextFrame(20, 0x4c, 0x10, 0x30, 2, 4, 0);
        DrawLargeBackedTextLine(" CHEAT ACTIVE ", 6, 0x5c, 0, 0, 0);
        while (!(lastScancode & 0x80)) IDLE();
        while (lastScancode & 0x80) { gameTickCount = 15; IDLE(); }
        lastScancode = 0;
        frameCount = 0;
        titleIdleCount = 10000;
    }
    if (cheatCode2Step == 4 && isShareware == 0) {
        cheatCodeStep = 10;
        isCheatAllowed = 1;
        SetDrawPage(drawPageNumber);
        SelectActivePage(drawPageNumber);
        DrawTextFrame(20, 0x4c, 0x10, 0x30, 2, 4, 0);
        DrawLargeBackedTextLine(" TECH SUPPORT ", 6, 0x5c, 0, 0, 0);
        while (!(lastScancode & 0x80)) IDLE();
        while (lastScancode & 0x80) { gameTickCount = 15; IDLE(); }
        lastScancode = 0;
        frameCount = 0;
        titleIdleCount = 10000;
    }
}
