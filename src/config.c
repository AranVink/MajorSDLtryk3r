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
CONFIGURATION FILES

Save slot names, high score files and the configuration file.

Included by unit2.c (module 1D47); see there.
*/

/* 0DC2B: read the save slot names from SRN.ms (the fscanf of n passes it by
   value, as the original). Duke II does the same job with its own code.
   [DUKE2, ReadSaveSlotNames()] */
void ReadSaveSlotNames(void)
{
    dword n;
    FILE *fp;
    register int16 i;

    n = 0;
    fp = fopen("SRN.ms", "r");
    if (fp != NULL) {
        for (i = 0; i < 11; i++) {
#ifdef PLATFORM_DOS
            fscanf(fp, FMT_DWORD_SP, n);     /* sic: writes to address 0 */
#else
            fscanf(fp, FMT_DWORD_SP, &n);
#endif
            fscanf(fp, FMT_SCAN_SLOT_NAME, saveSlotNames[i]);
        }
        fclose(fp);
    }
}

/* 0DCAF: write the save slot names to SRN.ms [DUKE2, WriteSaveSlotNames()] */
void WriteSaveSlotNames(void)
{
    dword n;
    FILE *fp;
    register int16 i;

    n = 0;
    fp = fopen("SRN.ms", "w+");
    for (i = 0; i < 11; i++) {
        fprintf(fp, FMT_DWORD_SP, n);
        fprintf(fp, FMT_PRINT_LINE, saveSlotNames[i]);
        n++;
    }
    fclose(fp);
}

/* 0DD37 */
void LoadHighScoreFile(char *filename, dword *scores, char **names)
{
    FILE *fp;
    byte c;
    register int16 i;

    if (!VerifyFileChecksum(filename)) return;
    fp = fopen(filename, "r");
    if (fp == NULL) return;
    c = getc(fp);
    for (i = 0; i < 11; i++) {
        fscanf(fp, FMT_DWORD_SP, &scores[i]);
        fscanf(fp, FMT_SCAN_HS_NAME, names[i]);
    }
    fclose(fp);
    hiScore = scores[0];
}

/* 0DE10 */
void SaveHighScoreFile(char *filename, dword *scores, char **names)
{
    FILE *fp;
    byte c;
    register int16 i;

    fp = fopen(filename, "w+");
    putc(0, fp);
    for (i = 0; i < 11; i++) {
        fprintf(fp, FMT_DWORD_SP, scores[i]);
        fprintf(fp, FMT_PRINT_LINE, names[i]);
    }
    fclose(fp);
    c = ComputeFileChecksum(filename);
    fp = fopen(filename, "w+");
    fputc(c, fp);
    for (i = 0; i < 11; i++) {
        fprintf(fp, FMT_DWORD_SP, scores[i]);
        fprintf(fp, FMT_PRINT_LINE, names[i]);
    }
    fclose(fp);
}

/* 0DF5E */
void LoadHighScores(void)
{
    LoadHighScoreFile("hs.ms1", hsScores1, hsNames1);
    LoadHighScoreFile("hs.ms2", hsScores2, hsNames2);
    LoadHighScoreFile("hs.ms3", hsScores3, hsNames3);
}

/* 0DFA1 */
void SaveHighScores(void)
{
    if (FileExists("volume1a.ms1") && FileExists("volume1b.ms1"))
        SaveHighScoreFile("hs.ms1", hsScores1, hsNames1);
    if (FileExists("volume2a.ms2") && FileExists("volume2b.ms2"))
        SaveHighScoreFile("hs.ms2", hsScores2, hsNames2);
    if (FileExists("volume3a.ms3") && FileExists("volume3b.ms3"))
        SaveHighScoreFile("hs.ms3", hsScores3, hsNames3);
}

/* 0E044 */
void SaveConfigurationData(void)
{
    FILE *fp;
    char *filename;
    register int16 i;

    filename = "config.ms";
    fp = fopen(filename, "wb");
    putc(scancodeNorth, fp);
    putc(scancodeSouth, fp);
    putc(scancodeWest, fp);
    putc(scancodeEast, fp);
    putc(scancodeFire, fp);
    putc(scancodeBomb, fp);
    putc(isJoystickReady, fp);
    putw(joystickBtn1Bombs, fp);
    putw(joystickBandLeft1, fp);
    putw(joystickBandRight1, fp);
    putw(joystickBandTop1, fp);
    putw(joystickBandBottom1, fp);
    putw(isSoundOn, fp);
    putw(musicEnabled, fp);
    putw(soundDevice, fp);
    fclose(fp);
}

/* 0E24A */
void LoadConfigurationData(void)
{
    FILE *fp;
    char *filename;
    register int16 i;

    filename = "config.ms";
    scancodeBomb = SCANCODE_SPACE;
    isJoystickReady = 0;
    isSoundOn = 1;
    if (AdLibPresent) musicEnabled = 1;
    else musicEnabled = 0;
    if (SoundBlasterPresent) soundDevice = 1;
    else soundDevice = 3;
    fp = fopen(filename, "rb");
    if (fp == NULL) {
        if (AdLibPresent) musicEnabled = 1;
        else musicEnabled = 0;
        if (SoundBlasterPresent) {
            isSoundOn = 1;
            soundDevice = 1;
        } else {
            soundDevice = 3;
        }
#ifdef PLATFORM_SDL
        scancodeFire = 0x1d;    /* Ctrl: desktops take Alt+Space, fire and bomb */
#endif
    } else {
        scancodeNorth = getc(fp);
        scancodeSouth = getc(fp);
        scancodeWest = getc(fp);
        scancodeEast = getc(fp);
        scancodeFire = getc(fp);
        scancodeBomb = getc(fp);
        isJoystickReady = getc(fp);
        joystickBtn1Bombs = getw(fp);
        joystickBandLeft1 = getw(fp);
        joystickBandRight1 = getw(fp);
        joystickBandTop1 = getw(fp);
        joystickBandBottom1 = getw(fp);
        isSoundOn = getw(fp);
        musicEnabled = getw(fp);
        soundDevice = getw(fp);
        fclose(fp);
        if (!AdLibPresent) musicEnabled = 0;
        if (!SoundBlasterPresent) soundDevice = 3;
    }
#ifdef PLATFORM_SDL
    isJoystickReady = 0;        /* sdl_main.c turns it on when it finds a gamepad */
#endif
}
