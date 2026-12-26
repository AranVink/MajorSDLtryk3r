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
INPUT, PART 2

Joystick commands and waiting for a key or button.

Included by unit1.c (module 1135); see there.
*/

/* 05872 */
void ReadJoystickCommands(void)
{
    cmdNorth = false;
    cmdWest = false;
    cmdEast = false;
    cmdSouth = false;

    if (isJoystickReady) {
        ReadJoystickState(JOYSTICK_A);
        ReadJoystickFireBomb();
    }
}

/* 0589C: like ReadJoystickCommands, true if anything is pressed */
int16 IsJoystickActive(void)
{
    cmdNorth = false;
    cmdWest = false;
    cmdEast = false;
    cmdSouth = false;

    if (isJoystickReady) {
        ReadJoystickState(JOYSTICK_A);
        ReadJoystickFireBomb();
        if (cmdNorth || cmdWest || cmdEast || cmdSouth || cmdFire || cmdBomb) return true;
    }

    return false;
}

/* 058F7: spinner from tile row `row` at (x, y) until a key or joystick button */
void WaitSpinnerRow(register int16 row, register int16 x, int16 y)
{
    byte button1 = 1, button2 = 1;

    lastScancode = 0;
    button1 = inportb(0x0201) & 0x10;
    button2 = inportb(0x0201) & 0x20;
    row *= 1600;
    outport(0x3ce, 5);

    while (lastScancode == 0 && button1 != 0 && button2 != 0) {
        DrawSpriteTile(fontBackground + row + spinnerFrame, x, y);
        button1 = inportb(0x0201) & 0x10;
        button2 = inportb(0x0201) & 0x20;
        WaitHard(6);

        spinnerFrame += 40;
        if (spinnerFrame > 280) spinnerFrame = 0;

        gameTickCount = 15;
    }

    DrawTextLine(" ", x, y, 0, 1);
}

/* 059B7 */
void WaitForKeyOrButton2(int16 unused1, int16 unused2)
{
    byte button1 = 1, button2 = 1;

    lastScancode = 0;

    do {
        IDLE();
        if (isJoystickReady) {
            button1 = inportb(0x0201) & 0x10;
            button2 = inportb(0x0201) & 0x20;
        }
    } while (lastScancode == 0 && button1 != 0 && button2 != 0);
}

/* 059F7: do two boxes overlap (corner-distance test) */
int16 IsTouching(register int16 x1, int16 y1, int16 w1, int16 h1, register int16 x2, int16 y2,
    int16 w2, int16 h2, byte force)
{
    if (deathState == 0) {
        if (force || invulnerableTime <= 0) {
            if ((y1 <= y2 && y2 - y1 <= h1 &&
                    ((x1 <= x2 && x2 - x1 <= w1) || (x2 <= x1 && x1 - x2 <= w2))) ||
                (y2 <= y1 && y1 - y2 <= h2 &&
                    ((x1 <= x2 && x2 - x1 <= w1) || (x2 <= x1 && x1 - x2 <= w2)))) return true;
        }
    }

    return false;
}
