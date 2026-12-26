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
SAVED GAMES

Writing and loading saved games.

Included by unit2.c (module 1D47); see there.
*/

/* 0FA67 */
void WriteGameStateData(FILE *fp)
{
    putw(savedPowerLevel, fp);
    putw(savedLives, fp);
    putc(savedOptionType, fp);
    putw(savedShotLimit, fp);
    putw(savedBombs, fp);
    putc(levelNum, fp);
    putc(difficulty, fp);
    putw(savedGameEnemyTotal, fp);
    putw(savedGameKills, fp);
    putw(savedGameMenTotal, fp);
    putw(savedGameMenSaved, fp);
    fprintf(fp, FMT_DWORD, savedScore);
}

/* 0FB92 */
#ifdef PLATFORM_DOS
void SaveGameState(slot)
byte slot;
#else
void SaveGameState(byte slot)
#endif
{
    byte unused;
    FILE *fp;
    byte c;
    char *filename;

    unused = 0;
    filename = MUTABLE_STRING(7, "SR .ms");
    filename[2] = slot + 'a';
    fp = fopen(filename, "wb");
    putc(0, fp);
    WriteGameStateData(fp);
    fclose(fp);
    c = ComputeFileChecksum(filename);
    fp = fopen(filename, "wb");
    putc(c, fp);
    WriteGameStateData(fp);
    fclose(fp);
}

/* 0FC82 [sub_0fc82, high]: true (and restoreSlot = 20) if save slot is missing or
   corrupt */
#ifdef PLATFORM_DOS
int16 IsSaveSlotInvalid(slot)
byte slot;
#else
int16 IsSaveSlotInvalid(byte slot)
#endif
{
    FILE *fp;
    char *filename;

    filename = MUTABLE_STRING(7, "SR .ms");
    filename[2] = slot + 'a';
    fp = fopen(filename, "rb");
    if (fp == NULL) {
        fclose(fp);
        restoreSlot = 20;
        return 1;
    }
    fclose(fp);
    if (!VerifyFileChecksum(filename)) {
        restoreSlot = 20;
        return 1;
    }
    return 0;
}

/* 0FCF5 */
void LoadGameState(byte slot)
{
    byte unused;
    FILE *fp;
    byte c;
    char *filename;

    unused = 0;
    filename = MUTABLE_STRING(7, "SR .ms");
    filename[2] = slot + 'a';
    if (!VerifyFileChecksum(filename)) goto fail;
    fp = fopen(filename, "rb");
    if (fp == NULL) {
fail:
        restoreSlot = 20;
        return;
    }
    isNewGame = 0;
    c = getc(fp);
    powerLevel = getw(fp);
    lives = getw(fp);
    optionType = getc(fp);
    shotLimit = getw(fp);
    bombs = getw(fp);
    levelNum = getc(fp);
    difficulty = getc(fp);
    gameEnemyTotal = getw(fp);
    gameKills = getw(fp);
    gameMenTotal = getw(fp);
    gameMenSaved = getw(fp);
    fscanf(fp, FMT_SCAN_SCORE, &score);
    fclose(fp);
    restoreSlot = 20;
    isGameOver = 0;
    SetDifficultyValues();
}
