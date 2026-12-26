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
INFORMATION SCREENS

Ordering and BBS screens, the quit prompt, and page clearing.

Included by unit3.c (module 2D41); see there.
*/

/* 1E195 */
void ShowForeignOrders(void)
{
    byte page = 0;

    FillDrawPage(0, 11);
    FadeOutCustom(0);
    DrawTextFrame(20, 0, 0x13, 0xc0, 2, 0, 0);
    while (page < 14 && !isPageSkip) {
        ShowTextFilePage("foreigna.ms1", page);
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

/* 1E23F */
void ShowPublisherBBS(void)
{
    byte page = 0;

    FillDrawPage(0, 11);
    FadeOutCustom(0);
    DrawTextFrame(20, 0, 0x13, 0xc0, 2, 0, 0);
    while (page < 2 && !isPageSkip) {
        ShowTextFilePage("bbsa.ms1", page);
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

/* 1E2E9 */
void PromptQuitConfirm(void)
{
    DrawTextFrame(20, 0x4c, 0x11, 0x30, 2, 4, 0);
    DrawLargeBackedTextLine(" QUIT GAME Y/N? ", 4, 0x5c, 0, 0, 0);
    while (!(lastScancode & 0x80)) IDLE();
    while (lastScancode & 0x80) { gameTickCount = 15; IDLE(); }
    if (lastScancode == 0x15) {
        isQuitRequested = 1;
        lastScancode = 0;
        FillDrawPage(0, 4);
    } else {
        lastScancode = 0;
    }
}

/* 1E35E */
void ClearDrawPage(void)
{
    EGA_PTR screen = EGA_ADDRESS(0);
    int16 i;

    outport(0x3ce, 5);
    outport(0x3c4, 0x0f02);

    for (i = 0; i < 8000; i++) {
        EGA_WRITE(screen + i + drawPageOffset, 0);
    }

    outport(0x3ce, 0x0105);
}

/* 1E3BC */
void FlipAndClearPage(void)
{
    SelectActivePage(drawPageNumber);
    SetDrawPage(!drawPageNumber);
    ClearDrawPage();
    outport(0x3ce, 5);
}
