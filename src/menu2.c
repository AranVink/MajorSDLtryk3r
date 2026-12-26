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
MENUS, PART 2

Menu helpers and the spinner wait.

Included by unit2.c (module 1D47); see there.
*/

/* 0FEAA [sub_0feaa, medium]: draw talking frame n of the level-message
   portrait in the status panel */
void DrawTalkingPortrait(byte n)
{
    outport(0x3ce, 0x105);
    DrawStatusIcon(n * 2 + statusIconKind * 4 + 1, episode * 2 + 3, n * 2 + statusIconKind * 4 + 1, episode * 2 + 3);
    outport(0x3ce, 5);
}

/* 0FF08 [sub_0ff08, medium]: spinner callback: animate the talking portrait,
   or the briefing pilot during a mission briefing */
void AnimateSpeaker(byte n)
{
    if (endTextSection == 20) DrawTalkingPortrait(n);
    else AnimateBriefingPilot(n);
}

/* 0FF2C [sub_0ff2c, medium]: fade in and wait for a key with the spinner; Esc
   or bomb skips the remaining pages (isPageSkip) */
void WaitForNextPage(int16 a, int16 b, int16 c)
{
    int16 unused;

    unused = 0;
    if (!isPageSkip) {
        FadeInCustom();
        WaitSpinner(a, b, c);
        if (lastScancode == SCANCODE_ESC || cmdBomb) isPageSkip = 1;
    }
}

/* 0FF6B: spinner wait for a key or button; x > 100/200/300/400 select options */
byte WaitSpinner(int16 kind, register int16 x, int16 y)
{
    int16 noSprite, joy;
    byte mode, blink, doPal, b1, b2;
    register int16 count;

    noSprite = 0;
    joy = 0;
    count = 0;
    mode = 0;
    blink = 0;
    doPal = 1;
    b1 = 1;
    b2 = 1;
    if (x > 400) {
        x -= 400;
        count = 4;
        doPal = 0;
        SetPaletteRegister(13, 21);
    }
    if (x > 300) {
        x -= 300;
        mode = 1;
    }
    if (x > 200) {
        x -= 200;
        noSprite = 1;
    }
    if (x > 100) {
        x -= 100;
        count = 4;
    }
    if (isJoystickReady) {
        b1 = (inportb)(0x201) & 0x10;
        b2 = (inportb)(0x201) & 0x20;
    }
    kind *= 1600;
    outport(0x3ce, 5);
    if (count == 0) {
        while ((lastScancode && !(lastScancode & 0x80)) || !b1 || !b2) {
            if (mode) DrawTextLine(" ", x, y, 0, 1);
            if (!noSprite) DrawSpriteTile(fontBackground + kind + spinnerFrame, x, y);
            if (isJoystickReady) {
                b1 = (inportb)(0x201) & 0x10;
                b2 = (inportb)(0x201) & 0x20;
            }
            if (mode == 1) {
                ToggleDrawPage();
                mode = 2;
            } else if (mode == 2) {
                mode = 1;
                SelectActivePage(drawPageNumber);
            }
            if (mode) {
                if (speakerTalkCount <= 1) {
                    speakerMouthOpen = !speakerMouthOpen;
                    speakerTalkCount = rand() % 10 + 2;
                }
                AnimateSpeaker(speakerMouthOpen);
                speakerTalkCount--;
            }
            if (blink && doPal) {
                SetPaletteRegister(13, paletteCycleColors[paletteCycleIndex]);
                paletteCycleIndex++;
                if (paletteCycleIndex > 15) paletteCycleIndex = 0;
            }
            WaitHard(6);
            spinnerFrame += 40;
            if (spinnerFrame > 280) spinnerFrame = 0;
            blink = !blink;
        }
    }
    lastScancode = 0x80;
    while (((lastScancode & 0x80) && b1 && b2 && !joy) || count > 0) {
        if (mode) DrawTextLine(" ", x, y, 0, 1);
        if (!noSprite) DrawSpriteTile(fontBackground + kind + spinnerFrame, x, y);
        if (isJoystickReady) {
            b1 = (inportb)(0x201) & 0x10;
            b2 = (inportb)(0x201) & 0x20;
        }
        joy = IsJoystickActive();
        if (count > 0) count--;
        if (mode == 1) {
            ToggleDrawPage();
            mode = 2;
        } else if (mode == 2) {
            mode = 1;
            SelectActivePage(drawPageNumber);
        }
        if (mode) {
            if (speakerTalkCount <= 1) {
                speakerMouthOpen = !speakerMouthOpen;
                speakerTalkCount = rand() % 10 + 2;
            }
            AnimateSpeaker(speakerMouthOpen);
            speakerTalkCount--;
        }
        if (blink && doPal) {
            SetPaletteRegister(13, paletteCycleColors[paletteCycleIndex]);
            paletteCycleIndex++;
            if (paletteCycleIndex > 15) paletteCycleIndex = 0;
        }
        WaitHard(6);
        spinnerFrame += 40;
        if (spinnerFrame > 280) spinnerFrame = 0;
        blink = !blink;
        gameTickCount = 15;
    }
    DrawTextLine(" ", x, y, 0, 1);
    if (mode) AnimateSpeaker(0);
}
