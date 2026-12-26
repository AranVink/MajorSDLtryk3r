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
STARTUP, PART 2

System initialization, PC speaker sound loading, and two small helpers.

Included by unit1.c (module 1135); see there.
*/

/* 04FA5: hook the keyboard, load sounds, then Startup */
void InitializeSystem(void)
{
#ifdef PLATFORM_DOS
    disable();
    savedInt9 = getvect(9);
    setvect(9, KeyboardInterruptService);
    enable();
#endif

    LoadSoundData("drsound.snd");
    LoadSoundData2("drsound2.snd");
    InitializeSpeaker();
    Startup();
}

/* 04FE7: wait for a key or a joystick button (x, y unused) */
void pascal WaitForKeyOrButton(int16 x, int16 y)
{
    byte button1, button2;

    lastScancode = 0;

    do {
        IDLE();
        button1 = inportb(0x0201) & 0x10;
        button2 = inportb(0x0201) & 0x20;
    } while (lastScancode == 0 && button1 != 0 && button2 != 0);
}

/* 0501A: text in 8x8 status-bar tiles */
void pascal DrawStatusText(byte *text, register int16 x, int16 y)
{
    register int16 i = 0;

    outport(0x3ce, 5);

    while (text[i] != '\0') {
        if (text[i] >= 'a') {
            DrawSpriteTile(statusFontTiles + (text[i] - 'a') * 40 + 2760, x + i, y << 3);
        } else {
            DrawSpriteTile(statusFontTiles + (text[i] - ' ') * 40 + 400, x + i, y << 3);
        }
        i++;
    }
}

/* 050BF: drsound.snd, PC speaker sounds 0..22 */
void pascal LoadSoundData(char *entry_name)
{
    FILE *fp = OpenGroupEntry(entry_name, "rb");
    register int16 i;

    soundData1 = malloc(groupEntryLength);
    fread(soundData1, groupEntryLength, 1, fp);
    fclose(fp);

    for (i = 0; i < 23; i++) {
        soundDataPtr[i] = soundData1 + (*(soundData1 + (i * 8) + 8) >> 1);
        soundFilePriority[i] = (byte)*(soundData1 + (i * 8) + 8);
    }
}

/* 05177: drsound2.snd, PC speaker sounds 23..45 */
void pascal LoadSoundData2(char *entry_name)
{
    FILE *fp = OpenGroupEntry(entry_name, "rb");
    register int16 i;

    soundData2 = malloc(groupEntryLength);
    fread(soundData2, groupEntryLength, 1, fp);
    fclose(fp);

    for (i = 0; i < 23; i++) {
        soundDataPtr[i + 23] = soundData2 + (*(soundData2 + (i * 8) + 8) >> 1);
        soundFilePriority[i + 23] = (byte)*(soundData2 + (i * 8) + 8);
    }
}

/* 05232 */
#ifdef PLATFORM_DOS
void ToggleDrawPage()   /* GameLoop passes it drawPageNumber */
#else
void ToggleDrawPage(void)
#endif
{
    drawPageNumber = !drawPageNumber;
    SelectDrawPage(drawPageNumber);
    drawPageOffset = drawPageNumber << 13;
    SelectActivePage(!drawPageNumber);
}
