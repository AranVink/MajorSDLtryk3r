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
MENUS, PART 1

Drawing on both pages, skill and mission selection, and the level and game
totals.

Included by unit2.c (module 1D47); see there.
*/

/* 0E4A4 [sub_0e4a4, high]: draw on both pages */
void DrawBackedTextBothPages(byte *text, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    DrawBackedTextLine(text, x, y, color, row, col);
    ToggleDrawPage();
    DrawBackedTextLine(text, x, y, color, row, col);
}

/* 0E4E4 [sub_0e4e4, high]: draw on both pages */
void DrawLargeBackedTextBothPages(byte *text, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    DrawLargeBackedTextLine(text, x, y, color, row, col);
    ToggleDrawPage();
    DrawLargeBackedTextLine(text, x, y, color, row, col);
}

/* 0E524 [sub_0e524, high]: draw on both pages */
void DrawLargeTextLineBothPages(byte *text, int16 x, int16 y, int16 color, int16 mode)
{
    DrawLargeTextLine(text, x, y, color, mode);
    ToggleDrawPage();
    DrawLargeTextLine(text, x, y, color, mode);
}

/* 0E55E [sub_0e55e, high]: draw on both pages */
void DrawBackedNumberBothPages(dword value, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    DrawBackedNumberFlushRight(value, x, y, color, row, col);
    ToggleDrawPage();
    DrawBackedNumberFlushRight(value, x, y, color, row, col);
}

/* 0E59E [sub_0e59e, high]: draw on both pages */
void DrawLargeBackedNumberBothPages(dword value, int16 x, int16 y, int16 color, int16 row, int16 col)
{
    DrawLargeBackedNumberFlushRight(value, x, y, color, row, col);
    ToggleDrawPage();
    DrawLargeBackedNumberFlushRight(value, x, y, color, row, col);
}

/* 0E5DE [sub_0e5de, high]: "Please select 'Ordering Info'" box at text row */
void ShowOrderingInfoNotice(byte row)
{
    byte i, color;

    color = 2;
    for (i = 0; i < 2; i++) {
        DrawTextLine("Please select 'Ordering Info' ", 8, row * 8, color, i);
        DrawTextLine("from the Main Menu to find out", 8, (row + 1) * 8, color, i);
        DrawTextLine("how to order this mission from", 8, (row + 2) * 8, color, i);
        DrawTextLine("Apogee Software!              ", 8, (row + 3) * 8, color, i);
        color = 0;
    }
    WaitSpinner(2, 24, (row + 3) * 8);
}

/* 0E6C0 */
void PromptSkillLevel(void)
{
    byte sel, shown, i, done;

    sel = difficulty;
    shown = 0;
    i = 0;
    done = 0;
    if (!isMissionSelectShown) {
        LoadGroupEntryData("xmsk.dr1", introTiles, 38400);
        LoadFullscreenImage("choose.dr1");
        SetDrawPage(!drawPageNumber);
        RevealFullscreenImageStretched(1);
        FadeOutCustom(0);
    }
    DrawLargeBackedTextLine(" Choose Skill ", 6, 8, 0, 0, 0);
    DrawSpriteBlockClipped(0xb4, 1, 32, 3, 3);
    DrawSpriteBlockClipped(0xb7, 1, 88, 3, 3);
    DrawSpriteBlockClipped(0xc0, 1, 144, 3, 3);
    while (!done) {
        for (i = 0; i < 4; i += 2)
            DrawLargeTextLine("               ", 8, (i + 5) * 8, 0, 1);
        for (i = 0; i < 4; i += 2)
            DrawLargeTextLine("               ", 8, (i + 12) * 8, 0, 1);
        for (i = 0; i < 4; i += 2)
            DrawLargeTextLine("               ", 8, (i + 19) * 8, 0, 1);
        if (sel != 1) DrawLargeTextLine("Beginner       ", 8, 48, 8, 0);
        if (sel != 2) DrawLargeTextLine("Novice         ", 8, 104, 8, 0);
        if (sel != 3) DrawLargeTextLine("Expert         ", 8, 160, 8, 0);
        if (sel == 1) DrawLargeBackedTextLine("Beginner       ", 8, 48, 0, 0, 0);
        if (sel == 2) DrawLargeBackedTextLine("Novice         ", 8, 104, 0, 0, 0);
        if (sel == 3) DrawLargeBackedTextLine("Expert         ", 8, 160, 0, 0, 0);
        if (!shown) {
            CopyPage(!drawPageNumber, 11);
            if (!isMissionSelectShown) FadeInCustom();
            shown = 1;
        }
        SelectActivePage(drawPageNumber);
        WaitSpinner(2, 234, 14);
        if (isNorthKeyDown || cmdNorth) {
            sel--;
            if (sel == 0) sel = 3;
        }
        if (isSouthKeyDown || cmdSouth) {
            sel++;
            if (sel == 4) sel = 1;
        }
        if (lastScancode == SCANCODE_ESC || cmdBomb) {
            isMissionSelectCancelled = 1;
            done = 1;
        }
        if (lastScancode == SCANCODE_ENTER || lastScancode == SCANCODE_SPACE || cmdFire) {
            done = 1;
            difficulty = sel;
        }
        SetDrawPage(!drawPageNumber);
        WaitHard(11);
    }
    isMissionSelectShown = 0;
    lastScancode = 0;
    CopyPage(drawPageNumber, 0);
    if (!isMissionSelectCancelled && !presetMission) PlayIntroAnimation();
}

/* 0E9E4 */
void PromptMissionSelect(void)
{
    byte sel, shown, i, done;

    sel = 1;
    shown = 0;
    i = 0;
    done = 0;
    if (episode) sel = episode;
    FillDrawPage(0, 11);
    SetDrawPage(!drawPageNumber);
    LoadGroupEntryData("xmsk.dr1", introTiles, 38400);
    LoadFullscreenImage("choose.dr1");
    isMissionSelectShown = 1;
    RevealFullscreenImageStretched(1);
    FadeOutCustom(0);
    if (!presetMission) {
        DrawLargeBackedTextLine("Choose Mission", 6, 8, 0, 0, 0);
    } else {
        DrawLargeTextLine("              ", 6, 8, 0, 1);
        DrawTextLine("     Warping to Level       ", 6, 8, 10, 0);
        DrawTextLine("       Choose Mission       ", 6, 16, 2, 0);
        DrawNumberFlushRight(presetMission, 29, 8, 10, 0);
    }
    DrawSpriteBlockClipped(0, 1, 32, 3, 3);
    DrawSpriteBlockClipped(3, 1, 88, 3, 3);
    DrawSpriteBlockClipped(6, 1, 144, 3, 3);
    while (!done) {
        for (i = 0; i < 4; i += 2)
            DrawLargeTextLine("               ", 8, (i + 5) * 8, 0, 1);
        for (i = 0; i < 4; i += 2)
            DrawLargeTextLine("               ", 8, (i + 12) * 8, 0, 1);
        for (i = 0; i < 4; i += 2)
            DrawLargeTextLine("               ", 8, (i + 19) * 8, 0, 1);
        if (sel != 1) DrawLargeTextLine("Lava Planet    ", 8, 48, 8, 0);
        if (sel != 2) DrawLargeTextLine("Arctic Planet  ", 8, 104, 8, 0);
        if (sel != 3) DrawLargeTextLine("Desert Planet ", 8, 160, 8, 0);
        if (sel == 1) DrawLargeBackedTextLine("Lava Planet    ", 8, 48, 0, 0, 0);
        if (sel == 2) DrawLargeBackedTextLine("Arctic Planet  ", 8, 104, 0, 0, 0);
        if (sel == 3) DrawLargeBackedTextLine("Desert Planet ", 8, 160, 0, 0, 0);
        if (!shown) {
            CopyPage(!drawPageNumber, 0);
            FadeInCustom();
            shown = 1;
        }
        SelectActivePage(drawPageNumber);
        WaitSpinner(2, 234, 14);
        if (isNorthKeyDown || cmdNorth) {
            sel--;
            if (sel == 0) sel = 3;
        }
        if (isSouthKeyDown || cmdSouth) {
            sel++;
            if (sel == 4) sel = 1;
        }
        if (lastScancode == SCANCODE_ESC || cmdBomb) {
            isMissionSelectCancelled = 1;
            done = 1;
        }
        if (lastScancode == SCANCODE_ENTER || lastScancode == SCANCODE_SPACE || cmdFire) {
            if (sel == 1) {
                if (FileExists("volume1a.ms1") && FileExists("volume1b.ms1")) {
                    done = 1;
                } else {
                    ShowOrderingInfoNotice(5);
                    WaitHard(11);
                }
            }
            if (sel == 2) {
                if (!isShareware && FileExists("volume2a.ms2") && FileExists("volume2b.ms2")) {
                    done = 1;
                } else {
                    ShowOrderingInfoNotice(12);
                    WaitHard(11);
                }
            }
            if (sel == 3) {
                if (!isShareware && FileExists("volume3a.ms3") && FileExists("volume3b.ms3")) {
                    done = 1;
                } else {
                    ShowOrderingInfoNotice(19);
                    WaitHard(11);
                }
            }
        }
        SetDrawPage(!drawPageNumber);
        WaitHard(11);
    }
    lastScancode = 0;
    selectedEpisode = sel;
    if (!presetMission) levelNum = (selectedEpisode - 1) * 12;
    CopyPage(drawPageNumber, 0);
    if (!isMissionSelectCancelled) {
        episode = selectedEpisode;
        PromptSkillLevel();
    }
}

/* 0EE5F: end-of-level tally; kind 1 = level complete, 2 = ship destroyed, else game over */
void ShowLevelComplete(byte kind)
{
    dword cnt, acc;
    byte unused, showRatio;
    dword pct;

    cnt = 0;
    acc = 0;
    unused = 0;
    showRatio = 0;
    pct = 0;
    showRatio = levelNum;
    if (showRatio == 2 || showRatio == 5 || showRatio == 8 || showRatio == 14 ||
        showRatio == 17 || showRatio == 20 || showRatio == 26 || showRatio == 29 ||
        showRatio == 32) {
        showRatio = 0;
    } else {
        showRatio = 1;
    }
    FillDrawPage(0, 11);
    SetDrawPage(drawPageNumber);
    FillDrawPage(0, 0);
    SelectActivePage(drawPageNumber);
    LoadFullscreenImage("endlevel.dr1");
    RevealFullscreenImageStretched(1);
    SetDrawPage(!drawPageNumber);
    RevealFullscreenImageStretched(1);
    SelectActivePage(drawPageNumber);
    if (kind == 1) DrawLargeTextLineBothPages("LEVEL COMPLETE!", 5, 8, 2, 0);
    else if (kind == 2) DrawLargeTextLineBothPages("SHIP DESTROYED!", 5, 8, 2, 0);
    else DrawLargeTextLineBothPages("  GAME  OVER!  ", 5, 8, 12, 0);
    DrawLargeTextLineBothPages("SCORE=0000000  ", 5, 32, 2, 0);
    DrawLargeTextLineBothPages("BONUS=0000000  ", 5, 56, 2, 0);
    if (showRatio) {
        DrawLargeTextLineBothPages("KILL RATIO=000%", 5, 80, 2, 0);
        if (kind != 2) DrawLargeTextLineBothPages("MEN SAVED=000% ", 5, 104, 2, 0);
    }
    if (kind == 1) {
        WaitHard(70);
        DrawLargeBackedTextBothPages("LEVEL COMPLETE!", 5, 8, 0, 0, 0);
    } else if (kind == 2) {
        WaitHard(70);
        DrawLargeBackedTextBothPages("SHIP DESTROYED!", 5, 8, 0, 0, 0);
    } else {
        WaitHard(70);
        DrawLargeBackedTextBothPages("  GAME  OVER!  ", 5, 8, 0, 0, 10);
    }
    StartSound(23);
    WaitHard(70);
    DrawLargeBackedTextBothPages("SCORE=0000000  ", 5, 32, 0, 0, 0);
    DrawLargeBackedNumberBothPages(score, 29, 32, 0, 0, 0);
    StartSound(23);
    WaitHard(70);
    DrawLargeBackedTextBothPages("BONUS=0000000  ", 5, 56, 0, 0, 0);
    StartSound(23);
    if (bonusPoints > 0) {
        while (cnt + 100 < bonusPoints) {
            cnt += 100;
            DrawLargeBackedNumberFlushRight(score + cnt, 29, 32, 0, 0, 0);
            StartSound(23);
            DrawLargeBackedNumberFlushRight(cnt, 29, 56, 0, 0, 0);
            ToggleDrawPage();
            WaitHard(6);
        }
    }
    StartSound(23);
    DrawLargeBackedNumberBothPages(bonusPoints, 29, 56, 0, 0, 0);
    score += bonusPoints;
    DrawLargeBackedNumberBothPages(score, 29, 32, 0, 0, 0);
    WaitHard(70);
    if (showRatio) {
        acc = 0;
        DrawLargeBackedTextBothPages("KILL RATIO=000%", 5, 80, 0, 0, 0);
        if (enemyTotal) {
            pct = kills;
            pct = pct * 100;
            pct = pct / enemyTotal;
        } else {
            pct = 0;
        }
        if (pct > 100) pct = 100;
        for (cnt = 0; cnt < pct; cnt++) {
            acc += difficulty * 210;
            DrawLargeBackedNumberFlushRight(score + acc, 29, 32, 0, 0, 0);
            StartSound(23);
            DrawLargeBackedNumberFlushRight(cnt, 31, 80, 0, 0, 0);
            ToggleDrawPage();
            WaitHard(6);
        }
        StartSound(23);
        if (pct == 100) StartSound(19);
        DrawLargeBackedNumberBothPages(pct, 31, 80, 0, 0, 0);
        score += acc;
        DrawLargeBackedNumberBothPages(score, 29, 32, 0, 0, 0);
        WaitHard(70);
        if (kind != 2) {
            acc = 0;
            DrawLargeBackedTextBothPages("MEN SAVED=000% ", 5, 104, 0, 0, 0);
            if (menTotal) {
                pct = menSaved;
                pct = pct * 100;
                pct = pct / menTotal;
            } else {
                pct = 0;
            }
            if (pct > 100) pct = 100;
            for (cnt = 0; cnt < pct; cnt++) {
                acc += difficulty * 210;
                DrawLargeBackedNumberFlushRight(score + acc, 29, 32, 0, 0, 0);
                StartSound(23);
                DrawLargeBackedNumberFlushRight(cnt, 29, 104, 0, 0, 0);
                ToggleDrawPage();
                WaitHard(6);
            }
            StartSound(23);
            if (pct == 100) StartSound(19);
            DrawLargeBackedNumberBothPages(pct, 29, 104, 0, 0, 0);
            score += acc;
            DrawLargeBackedNumberBothPages(score, 29, 32, 0, 0, 0);
        }
    }
    gameEnemyTotal += enemyTotal;
    gameKills += kills;
    gameMenTotal += menTotal;
    gameMenSaved += menSaved;
    DrawTextLine("     Press any key     ", 8, 184, 2, 0);
    if (hiScore < score) {
        hiScore = score;
        isHiScoreShown = 0;
    }
    SelectActivePage(drawPageNumber);
    WaitSpinner(2, 26, 184);
    lastScancode = 0;
}

/* 0F586: totals over the whole game */
void ShowGameTotals(void)
{
    dword cnt, acc;
    byte unused;
    dword pct;

    cnt = 0;
    acc = 0;
    unused = 0;
    pct = 0;
    FillDrawPage(0, 11);
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 0);
    SelectActivePage(drawPageNumber);
    LoadFullscreenImage("endlevel.dr1");
    RevealFullscreenImageStretched(1);
    SetDrawPage(!drawPageNumber);
    RevealFullscreenImageStretched(1);
    SelectActivePage(drawPageNumber);
    DrawLargeTextLineBothPages("  GAME TOTALS  ", 5, 8, 2, 0);
    DrawLargeTextLineBothPages("SCORE=0000000  ", 5, 32, 2, 0);
    DrawLargeTextLineBothPages("KILL RATIO=000%", 5, 80, 2, 0);
    DrawLargeTextLineBothPages("MEN SAVED=000% ", 5, 104, 2, 0);
    WaitHard(70);
    DrawLargeBackedTextBothPages("  GAME TOTALS  ", 5, 8, 0, 0, 0);
    StartSound(23);
    WaitHard(70);
    DrawLargeBackedTextBothPages("SCORE=0000000  ", 5, 32, 0, 0, 0);
    StartSound(23);
    DrawLargeBackedNumberBothPages(score, 29, 32, 0, 0, 0);
    acc = 0;
    WaitHard(70);
    DrawLargeBackedTextBothPages("KILL RATIO=000%", 5, 80, 0, 0, 0);
    if (gameEnemyTotal) {
        pct = gameKills;
        pct = pct * 100;
        pct = pct / gameEnemyTotal;
    } else {
        pct = 0;
    }
    if (pct > 100) pct = 100;
    for (cnt = 0; cnt < pct; cnt++) {
        acc += difficulty * 210;
        DrawLargeBackedNumberFlushRight(score + acc, 29, 32, 0, 0, 0);
        StartSound(23);
        DrawLargeBackedNumberFlushRight(cnt, 31, 80, 0, 0, 0);
        ToggleDrawPage();
        WaitHard(6);
    }
    StartSound(23);
    if (pct == 100) StartSound(19);
    DrawLargeBackedNumberBothPages(pct, 31, 80, 0, 0, 0);
    score += acc;
    DrawLargeBackedNumberBothPages(score, 29, 32, 0, 0, 0);
    acc = 0;
    WaitHard(70);
    DrawLargeBackedTextBothPages("MEN SAVED=000% ", 5, 104, 0, 0, 0);
    if (gameMenTotal) {
        pct = gameMenSaved;
        pct = pct * 100;
        pct = pct / gameMenTotal;
    } else {
        pct = 0;
    }
    if (pct > 100) pct = 100;
    for (cnt = 0; cnt < pct; cnt++) {
        acc += difficulty * 210;
        DrawLargeBackedNumberFlushRight(score + acc, 29, 32, 0, 0, 0);
        StartSound(23);
        DrawLargeBackedNumberFlushRight(cnt, 29, 104, 0, 0, 0);
        ToggleDrawPage();
        WaitHard(6);
    }
    StartSound(23);
    if (pct == 100) StartSound(19);
    DrawLargeBackedNumberBothPages(pct, 29, 104, 0, 0, 0);
    score += acc;
    DrawLargeBackedNumberBothPages(score, 29, 32, 0, 0, 0);
    DrawTextLine("     Press any key     ", 8, 184, 2, 0);
    if (hiScore < score) {
        hiScore = score;
        isHiScoreShown = 0;
    }
    SelectActivePage(drawPageNumber);
    WaitSpinner(2, 26, 184);
    lastScancode = 0;
}
