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
INPUT, PART 1

Keyboard and joystick configuration, joystick reading and the keyboard
interrupt handler.

Included by unit1.c (module 1135); see there.
*/

/* 02E23 */
void pascal ShowKeyboardConfiguration(int16 unused)
{
    isJoystickReady = false;
    outport(0x3ce, 5);
    DrawTextFrame(20, 24, 14, 160, 2, 4, 0);
    DrawLargeBackedTextLine("KEYBOARD", 12, 40, 0, 0, 0);
    DrawTextLine("#1) UP key is    :", 7, 72, 2, 0);
    DrawTextLine("#2) DOWN key is  :", 7, 80, 2, 0);
    DrawTextLine("#3) LEFT key is  :", 7, 88, 2, 0);
    DrawTextLine("#4) RIGHT key is :", 7, 96, 2, 0);
    DrawTextLine("#5) FIRE key is  :", 7, 104, 2, 0);
    DrawTextLine("#6) BOMB key is  :", 7, 112, 2, 0);
    DrawTextLine(" Select Key # to change or", 7, 152, 2, 0);
    DrawTextLine("    Press ESC to quit", 7, 160, 2, 0);

    for (;;) {
        DrawTextLine("       ", 26, 72, 0, 1);
        DrawTextLine(keyNames[scancodeNorth], 26, 72, 6, 0);
        DrawTextLine("       ", 26, 80, 0, 1);
        DrawTextLine(keyNames[scancodeSouth], 26, 80, 6, 0);
        DrawTextLine("       ", 26, 88, 0, 1);
        DrawTextLine(keyNames[scancodeWest], 26, 88, 6, 0);
        DrawTextLine("       ", 26, 96, 0, 1);
        DrawTextLine(keyNames[scancodeEast], 26, 96, 6, 0);
        DrawTextLine("       ", 26, 104, 0, 1);
        DrawTextLine(keyNames[scancodeFire], 26, 104, 6, 0);
        DrawTextLine("       ", 26, 112, 0, 1);
        DrawTextLine(keyNames[scancodeBomb], 26, 112, 6, 0);

        WaitSpinner(2, 28, 160);

        if (lastScancode == SCANCODE_ESC) break;
        if (lastScancode == SCANCODE_SPACE) break;
        if (lastScancode == SCANCODE_ENTER) break;

        if (lastScancode >= SCANCODE_1 && lastScancode <= SCANCODE_6) {
            DrawTextLine("      Modifying      ", 7, 128, 2, 0);
            DrawTextLine("      Hit new key:   ", 7, 136, 2, 0);

            switch (lastScancode) {
        case SCANCODE_1:
            DrawTextLine("UP.", 23, 128, 6, 0);
            WaitSpinner(2, 25, 136);
            scancodeNorth = lastScancode;
            break;
        case SCANCODE_2:
            DrawTextLine("DOWN.", 23, 128, 6, 0);
            WaitSpinner(2, 25, 136);
            scancodeSouth = lastScancode;
            break;
        case SCANCODE_3:
            DrawTextLine("LEFT.", 23, 128, 6, 0);
            WaitSpinner(2, 25, 136);
            scancodeWest = lastScancode;
            break;
        case SCANCODE_4:
            DrawTextLine("RIGHT.", 23, 128, 6, 0);
            WaitSpinner(2, 25, 136);
            scancodeEast = lastScancode;
            break;
        case SCANCODE_5:
            DrawTextLine("FIRE.", 23, 128, 6, 0);
            WaitSpinner(2, 25, 136);
            scancodeFire = lastScancode;
            break;
        case SCANCODE_6:
            DrawTextLine("BOMB.", 23, 128, 6, 0);
            WaitSpinner(2, 25, 136);
            scancodeBomb = lastScancode;
            break;
            }

            DrawTextLine("                      ", 7, 128, 0, 1);
            DrawTextLine("                      ", 7, 136, 0, 1);
        }
    }
}

/* 03291 [DUKE2, PollJoystickPosition(), which reads joystick A only] */
void pascal ReadJoystickTimes(word stick_num, int16 *x_time, int16 *y_time)
{
    word xmask, ymask;

    if (stick_num == JOYSTICK_A) {
        xmask = 0x0001;
        ymask = 0x0002;
    } else {  /* JOYSTICK_B */
        xmask = 0x0004;
        ymask = 0x0008;
    }

    *x_time = 0;
    *y_time = 0;

    outportb(0x0201, inportb(0x0201));

    do {
        word data = inportb(0x0201);
        int16 xwaiting = (data & xmask) != 0;
        int16 ywaiting = (data & ymask) != 0;

        *x_time += xwaiting;
        *y_time += ywaiting;

        if (xwaiting + ywaiting == 0) break;
    } while (*x_time < 500 && *y_time < 500);
}

/* 03320 */
JoystickState ReadJoystickState(word stick_num)
{
    int16 xtime = 0, ytime = 0;
    int16 xmove = 0, ymove = 0;
    JoystickState state;
    word buttons;

    if (!isJoystickReady) return state;

    ReadJoystickTimes(stick_num, &xtime, &ytime);

    if ((xtime > 500) | (ytime > 500)) {
        xtime = joystickBandLeft[stick_num] + 1;
        ytime = joystickBandTop[stick_num] + 1;
    }

    if (xtime > joystickBandRight[stick_num]) {
        xmove = 1;
    } else if (xtime < joystickBandLeft[stick_num]) {
        xmove = -1;
    }

    if (ytime > joystickBandBottom[stick_num]) {
        ymove = 1;
    } else if (ytime < joystickBandTop[stick_num]) {
        ymove = -1;
    }

    switch ((ymove * 3) + xmove) {
    case -4:
        cmdNorth = true;
        cmdWest = true;
        cmdEast = false;
        cmdSouth = false;
        break;
    case -3:
        cmdNorth = true;
        cmdWest = false;
        cmdEast = false;
        cmdSouth = false;
        break;
    case -2:
        cmdNorth = true;
        cmdWest = false;
        cmdEast = true;
        cmdSouth = false;
        break;
    case -1:
        cmdNorth = false;
        cmdWest = true;
        cmdEast = false;
        cmdSouth = false;
        break;
    case 0:
        cmdNorth = false;
        cmdWest = false;
        cmdEast = false;
        cmdSouth = false;
        break;
    case 1:
        cmdNorth = false;
        cmdWest = false;
        cmdEast = true;
        cmdSouth = false;
        break;
    case 2:
        cmdNorth = false;
        cmdWest = true;
        cmdEast = false;
        cmdSouth = true;
        break;
    case 3:
        cmdNorth = false;
        cmdWest = false;
        cmdEast = false;
        cmdSouth = true;
        break;
    case 4:
        cmdNorth = false;
        cmdWest = false;
        cmdEast = true;
        cmdSouth = true;
        break;
    }

    buttons = inportb(0x0201);

    if (stick_num == JOYSTICK_A) {
        state.button1 = ((buttons & 0x0010) == 0);
        state.button2 = ((buttons & 0x0020) == 0);
    } else {
        state.button1 = ((buttons & 0x0040) == 0);
        state.button2 = ((buttons & 0x0080) == 0);
    }

    if (joystickBtn1Bombs) {
        buttons = state.button1;
        state.button1 = state.button2;
        state.button2 = buttons;
    }

    return state;
}

/*
03507: measure the joystick's timing, as in Cosmo (IDLIB CalibrateJoy()).
A keypress (ESC) at any prompt cancels and leaves the joystick disabled.
*/
void ShowJoystickConfiguration(register word stick_num)
{
    int16 xthird, ythird;
    int16 lefttime, toptime, righttime, bottomtime;
    JoystickState state;
    register word junk;  /* in IDLIB, this provided an 8-dir spinning arrow */

    DrawTextFrame(20, 24, 14, 160, 2, 4, 0);
    DrawLargeBackedTextLine("JOYSTICK", 12, 40, 0, 0, 0);
    DrawTextLine("    Press ESC to exit    ", 7, 160, 2, 0);
    isJoystickReady = true;

    /* Wait for all joystick buttons to be released */
    do {
        IDLE();
        state = ReadJoystickState(stick_num);
    } while (state.button1 == true || state.button2 == true);

    DrawTextLine(" Hold the joystick in the", 7, 72, 2, 0);
    DrawTextLine(" UPPER LEFT position and ", 7, 80, 2, 0);
    DrawTextLine(" press the FIRE button.  ", 7, 88, 2, 0);

    while (lastScancode == SCANCODE_J)
        IDLE();  /* VOID */

    junk = 15;
    do {
        if (++junk == 23) junk = 15;

        ReadJoystickTimes(stick_num, &lefttime, &toptime);
        state = ReadJoystickState(stick_num);
        WaitSpinnerRow(2, 30, 88);

        if (lastScancode == SCANCODE_ESC) goto cancel;
    } while (state.button1 != true && state.button2 != true);

    do {
        IDLE();
        state = ReadJoystickState(stick_num);
    } while (state.button1 == true || state.button2 == true);

    DrawTextLine(" Hold the joystick in the", 7, 104, 2, 0);
    DrawTextLine(" BOTTOM RIGHT position and", 7, 112, 2, 0);
    DrawTextLine(" press the FIRE button.", 7, 120, 2, 0);

    do {
        if (++junk == 23) junk = 15;

        ReadJoystickTimes(stick_num, &righttime, &bottomtime);
        state = ReadJoystickState(stick_num);
        WaitSpinnerRow(2, 30, 120);

        if (lastScancode == SCANCODE_ESC) goto cancel;
    } while (state.button1 != true && state.button2 != true);

    do {
        IDLE();
        state = ReadJoystickState(stick_num);
    } while (state.button1 == true || state.button2 == true);

    /* The joystick must be 2/3 of the way to an edge to trigger a move */
    xthird = (righttime - lefttime) / 6;
    ythird = (bottomtime - toptime) / 6;
    joystickBandLeft[stick_num] = lefttime + xthird;
    joystickBandRight[stick_num] = righttime - xthird;
    joystickBandTop[stick_num] = toptime + ythird;
    joystickBandBottom[stick_num] = bottomtime - ythird;

    DrawTextLine(" Should button 1 (S)hoot", 7, 136, 2, 0);
    DrawTextLine(" or (B)omb?             ", 7, 144, 2, 0);
    WaitSpinnerRow(2, 18, 144);

    if (lastScancode == SCANCODE_ESC) goto cancel;

    if (lastScancode == SCANCODE_B) {
        joystickBtn1Bombs = true;
    } else {
        joystickBtn1Bombs = false;
    }

    isJoystickReady = true;
    return;

cancel:
    isJoystickReady = false;
}

/* 037E1: which joystick A button is down: 1, 2 or 0 */
int16 ReadJoystickButtons(void)
{
    register word buttons = inportb(0x0201);

    if ((buttons & 0x0010) == 0) return 1;
    if ((buttons & 0x0020) == 0) return 2;
    return 0;
}

/* 03804: joystick buttons to fire/bomb commands */
void ReadJoystickFireBomb(void)
{
    byte buttons = inportb(0x0201);

    if (joystickBtn1Bombs) {
        cmdBomb = !(buttons & 0x10);
        cmdFire = !(buttons & 0x20);
    } else {
        cmdBomb = !(buttons & 0x20);
        cmdFire = !(buttons & 0x10);
    }
}

/* 0385A: INT 9 handler */
#ifdef PLATFORM_DOS
void interrupt KeyboardInterruptService(void)
#else
void KeyboardInterruptService(void)     /* called by PlatformIdle() */
#endif
{
    lastScancode = inportb(0x0060);

    if (demoState == DEMO_STATE_PLAY) {
        /* any key press ends the demo */
        if (lastScancode != 0 && lastScancode < 0x80) isDemoInterrupted = true;
        lastScancode = 0;
    } else {
        if (lastScancode == SCANCODE_LSHIFT || lastScancode == SCANCODE_RSHIFT) isShiftDown = true;
        if (lastScancode == (SCANCODE_LSHIFT | 0x80) || lastScancode == (SCANCODE_RSHIFT | 0x80)) isShiftDown = false;

        if (lastScancode == scancodeNorth) isNorthKeyDown = true;
        if (lastScancode == (scancodeNorth | 0x80)) isNorthKeyDown = false;
        if (lastScancode == scancodeSouth) isSouthKeyDown = true;
        if (lastScancode == (scancodeSouth | 0x80)) isSouthKeyDown = false;
        if (lastScancode == scancodeWest) isWestKeyDown = true;
        if (lastScancode == (scancodeWest | 0x80)) isWestKeyDown = false;
        if (lastScancode == scancodeEast) isEastKeyDown = true;
        if (lastScancode == (scancodeEast | 0x80)) isEastKeyDown = false;
        if (lastScancode == scancodeBomb) isBombKeyDown = true;
        if (lastScancode == (scancodeBomb | 0x80)) isBombKeyDown = false;
        if (lastScancode == scancodeFire) isFireKeyDown = true;
        if (lastScancode == (scancodeFire | 0x80)) isFireKeyDown = false;
        if (lastScancode == 0x22) isKeyG = true;
        if (lastScancode == (0x22 | 0x80)) isKeyG = false;
        if (lastScancode == 0x18) isKeyO = true;
        if (lastScancode == (0x18 | 0x80)) isKeyO = false;
        if (lastScancode == 0x20) isKeyD = true;
        if (lastScancode == (0x20 | 0x80)) isKeyD = false;
        if (lastScancode == 0x0f) isKeyTab = true;
        if (lastScancode == (0x0f | 0x80)) isKeyTab = false;
        if (lastScancode == 0x0e) isKeyBackspace = true;
        if (lastScancode == (0x0e | 0x80)) isKeyBackspace = false;
        if (lastScancode == 0x23) isKeyH = true;
        if (lastScancode == (0x23 | 0x80)) isKeyH = false;
        if (lastScancode == 0x1f) isKeyS = true;
        if (lastScancode == (0x1f | 0x80)) isKeyS = false;
        if (lastScancode == 0x1e) isKeyA = true;
        if (lastScancode == (0x1e | 0x80)) isKeyA = false;
        if (lastScancode == 0x20) isKeyD2 = true;
        if (lastScancode == (0x20 | 0x80)) isKeyD2 = false;
        if (lastScancode == 0x22) isKeyG2 = true;
        if (lastScancode == (0x22 | 0x80)) isKeyG2 = false;
        if (lastScancode == 0x24) isKeyJ = true;
        if (lastScancode == (0x24 | 0x80)) isKeyJ = false;
    }

#ifdef PLATFORM_DOS
    outportb(0x0061, inportb(0x0061) | 0x80);
    outportb(0x0061, inportb(0x0061) & ~0x80);
    outportb(0x0020, 0x20);
#endif
}
