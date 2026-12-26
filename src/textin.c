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
TEXT ENTRY

Scancode to character conversion and the text entry field.

Included by unit2.c (module 1D47); see there.
*/

/* 0D8C3: scancode to character (for text entry) */
char ScancodeToChar(int16 scancode)
{
    char c = 0;

    switch (scancode) {
    case 30:
        c = 'a';
        break;
    case 48:
        c = 'b';
        break;
    case 46:
        c = 'c';
        break;
    case 32:
        c = 'd';
        break;
    case 18:
        c = 'e';
        break;
    case 33:
        c = 'f';
        break;
    case 34:
        c = 'g';
        break;
    case 35:
        c = 'h';
        break;
    case 23:
        c = 'i';
        break;
    case 36:
        c = 'j';
        break;
    case 37:
        c = 'k';
        break;
    case 38:
        c = 'l';
        break;
    case 50:
        c = 'm';
        break;
    case 49:
        c = 'n';
        break;
    case 24:
        c = 'o';
        break;
    case 25:
        c = 'p';
        break;
    case 16:
        c = 'q';
        break;
    case 19:
        c = 'r';
        break;
    case 31:
        c = 's';
        break;
    case 20:
        c = 't';
        break;
    case 22:
        c = 'u';
        break;
    case 47:
        c = 'v';
        break;
    case 17:
        c = 'w';
        break;
    case 45:
        c = 'x';
        break;
    case 21:
        c = 'y';
        break;
    case 44:
        c = 'z';
        break;
    case 52:
        c = '.';
        break;
    case 11:
        c = '0';
        break;
    case 57:
        c = ' ';
    }
    if (scancode >= 2 && scancode <= 10) c = scancode + '/';
    if (isShiftDown && c >= 'a' && c <= 'z') c -= 0x20;
    return c;
}

/* 0DA2B [sub_0da2b, high]: text entry field; maxlen >= 100 selects the
   two-layer style */
int16 ReadTextInput(char *text, register int16 x, int16 y, int16 maxlen)
{
    byte c, prev, flag, shiftPrev;
    int16 lastSc;
    register int16 pos;

    c = 0;
    prev = 0;
    flag = 0;
    shiftPrev = 0;
    pos = 0;
    lastSc = pos;
    if (maxlen >= 100) {
        maxlen -= 100;
        flag = 1;
    }
    lastScancode = 0;
    if (flag) {
        DrawTextLine(text, x, y, 8, 1);
        DrawTextLine(text, x, y, 10, 0);
    } else {
        DrawLargeBackedTextLine(text, x, y, 8, 0, 0);
    }
    while (lastScancode != 0x1c) {
        IDLE();
        c = ScancodeToChar(lastScancode);
        if (shiftPrev != isShiftDown && (c <= 'A' || c >= 'Z')) prev = c;
        shiftPrev = isShiftDown;
        if (c != 0 && c != prev) {
            text[pos] = c;
            pos++;
            if (pos > maxlen) pos = maxlen;
            if (flag) {
                DrawTextLine(text, x, y, 8, 1);
                DrawTextLine(text, x, y, 10, 0);
            } else {
                DrawLargeBackedTextLine(text, x, y, 8, 0, 0);
            }
        }
        if (lastScancode == SCANCODE_BACKSPACE && lastScancode != lastSc) {
            text[pos] = ' ';
            pos--;
            if (pos < 0) pos = 0;
            text[pos] = ' ';
            if (flag) {
                DrawTextLine(text, x, y, 8, 1);
                DrawTextLine(text, x, y, 10, 0);
            } else {
                DrawLargeBackedTextLine(text, x, y, 8, 0, 0);
            }
        }
        lastSc = lastScancode;
        prev = c;
    }
    if (pos == 0) {
        if (flag) {
            strcpy(text, "I am Losing         ");
            text[11] = 0;
        } else {
            strcpy(text, "No Comment  ");
            text[10] = 0;
        }
    } else if (pos != maxlen) {
        text[pos] = 0;
    }
    return 1;
}
