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
MAIN

Demos, the title-screen idle loop, the exit screen, and main().

Included by unit1.c (module 1135); see there.
*/

/* 0CBBC: play the demos (until a key is pressed) */
void RunDemos(void)
{
    byte demo = 0;
    byte savedEpisode;
    byte savedDifficulty;
    byte savedJoystick;
    byte wait = 0;

    if (!IsEpisodeInstalled(episode)) SelectLowestEpisode();
    savedEpisode = episode;
    savedDifficulty = difficulty;
    difficulty = 3;
    savedJoystick = isJoystickReady;
    isJoystickReady = 0;
    demoState = 2;
    PlayIntroAnimation();
    while (demo < 4 && isDemoAborted == 0) {
        LoadDemoData(demo);
        demoInputPos = 0;
        levelNum = demoStartLevel;
        isGameOver = 0;
        isNewGame = 1;
        demoInputBits = demoInput[demoInputPos];
        demoHoldCount = demoInput[demoInputPos + 1] - 1;
        demoState = 2;
        episode = savedEpisode;
        lastScancode = 0;
        isDemoInterrupted = 0;
        GameLoop();
        demoState = 0;
        demo++;
        if (isShareware != 0) {
            if (isDemoAborted == 0) {
                StartMusic("score!.imf");
                ShowPreviews(demo - 1);
            }
            wait = 0;
            while (wait < 80 && isDemoAborted == 0) {
                WaitHard(11);
                wait++;
                if (lastScancode != 0) isDemoAborted = 1;
            }
        }
    }
    StartMusic("rockit.imf");
    demoState = 0;
    isDemoAborted = 0;
    isDemoInterrupted = 0;
    difficulty = savedDifficulty;
    isJoystickReady = savedJoystick;
    episode = savedEpisode;
    isKeyA = isKeyD2 = isKeyG2 = isKeyJ = 0;
    isNorthKeyDown = isSouthKeyDown = isWestKeyDown = isEastKeyDown =
        isBombKeyDown = isFireKeyDown = 0;
}

/* 0CD26: open DEMO<n>.DR<episode>: start level, then the input stream */
#ifdef PLATFORM_DOS
void LoadDemoData(n)   /* old-style: main passes a plain int */
byte n;
#else
void LoadDemoData(byte n)
#endif
{
    FILE *fp;
    char *name = MUTABLE_STRING(10, "DEMO .DR1");

    name[4] = n + '1';
    name[8] = episode + '0';
    fp = OpenGroupEntry(name, "rb");
    demoStartLevel = fgetc(fp);
    fread(demoInput, 1000, 2, fp);
    fclose(fp);
}

/* 0CD9A [sub_0cd9a, medium]: start a new game from the menu */
void StartNewGame(void)
{
    SelectActivePage(drawPageNumber);
    PromptSkillLevel();
    GameLoop();
    titleIdleCount = 10000;
    frameCount = 1;
}

/* 0CDBB: title-screen idle loop: debug level/episode keys, start on a key */
void InnerMain(void)
{
    titleIdleCount = 0;
    demoState = 0;
    while (gameTickCount < 14 && titleIdleCount < 10000) {
        IDLE();
        CheckCheatCodes();
        if (isCheatAllowed && isKeyH && isKeyS && !isKeyA && !isKeyD2 && !isKeyG2 && !isKeyJ) {
            levelNum = 50;
            if (lastScancode >= SCANCODE_F1 && lastScancode <= SCANCODE_F10) {
                levelNum = lastScancode - SCANCODE_F1;
            }
            if (lastScancode == SCANCODE_F11) levelNum = 10;
            if (lastScancode == SCANCODE_F12) levelNum = 11;
            if (levelNum != 50) {
                SelectActivePage(drawPageNumber);
                SetDrawPage(drawPageNumber);
                presetMission = levelNum + 1;
                PromptMissionSelect();
                if (isMissionSelectCancelled == 0) {
                    levelNum += (episode - 1) * 12;
                    InitializeNewGame();
                    GameLoop();
                }
                titleIdleCount = 10000;
                frameCount = 1;
                isMissionSelectCancelled = 0;
                presetMission = 0;
            }
            levelNum = 0;
            if (cheatCodeStep == 10 && lastScancode == 0x6f) {
                ShowDebugMemoryInfo();
                titleIdleCount = 1;
            }
        }
        if (cheatCodeStep == 10) {
            if (lastScancode == 0x17) {
                episode = 1;
                PlayIntroAnimation();
                frameCount = 1;
            }
            if (lastScancode == 0x18) {
                episode = 2;
                PlayIntroAnimation();
                frameCount = 1;
            }
            if (lastScancode == SCANCODE_P) {
                episode = 3;
                PlayIntroAnimation();
                frameCount = 1;
            }
            if (lastScancode == SCANCODE_J) {
                episode = 1;
                FinishEpisode();
                frameCount = 1;
            }
            if (lastScancode == 0x25) {
                episode = 2;
                FinishEpisode();
                frameCount = 1;
            }
            if (lastScancode == 0x26) {
                episode = 3;
                FinishEpisode();
                frameCount = 1;
            }
            if (lastScancode == 0x6f) {
                ShowDebugMemoryInfo();
                titleIdleCount = 1;
            }
        }
        if (frameCount == 1 && titleIdleCount == 10000) {
            frameCount = 0;
            StartMusic("rockit.imf");
        }
        if (isJoystickReady) ReadJoystickFireBomb();
        if (isCheatAllowed != 0) {
            if ((isTitleLoopActive == 1 && frameCount > 1) ||
                (lastScancode != 0 &&
                 (lastScancode < SCANCODE_F1 || lastScancode > SCANCODE_F10) &&
                 lastScancode != SCANCODE_F11 && lastScancode != SCANCODE_F12 &&
                 !(lastScancode & 0x80) && lastScancode > 1 && !isKeyH && !isKeyS)) {
                isTitleLoopActive = 1;
                TitleLoop();
                gameTickCount = 15;
                titleIdleCount = 10000;
            }
        }
        if (isCheatAllowed == 0) {
            if ((isTitleLoopActive == 1 && frameCount > 1) ||
                (lastScancode != 0 && !(lastScancode & 0x80) && lastScancode != 0x14 &&
                 lastScancode > 1) ||
                cmdFire || cmdBomb) {
                isTitleLoopActive = 1;
                TitleLoop();
                gameTickCount = 15;
                titleIdleCount = 10000;
            }
        }
        titleIdleCount++;
    }
    gameTickCount = 0;
}

/* 0D073: the DOS exit screen */
void DrawFullscreenText(void)
{
#ifdef PLATFORM_DOS
    char far *screen = (char far *)0xb8000000L;
#else
    static byte screen[0xf00];
#endif
    byte i;
    FILE *fp;

    fp = OpenGroupEntry("dostext2.dr1", "rb");
    fread(screen, 0xf00, 1, fp);
    fclose(fp);
#ifdef PLATFORM_DOS
    for (i = 0; i < 23; i++) {
        printf("\n");
    }
#else
    (void)i;
    PlatformShowText(screen, 24);
#endif
}

/* 0D0E1 */
#ifdef PLATFORM_DOS
void main(void)
#else
#include <SDL3/SDL_main.h>      /* on Windows, main() is called from WinMain() */

byte isGameReady = false;   /* high scores and settings are loaded */

int main(int argc, char **argv)
#endif
{
    dword mem;
    dword mem2;

#ifdef PLATFORM_SDL
    PlatformStart(argc, argv);
#endif

    printf("Major Stryker v1.4 (Commercial Version)\n");
    mem = coreleft();
    if (mem < 230000L) {
        printf("Error: out of memory. Minimum of 448k needed.\n");
        exit(0);
    }
    if (mem < 270000L) {
        printf("Warning: not enough memory for all Digitized Sounds. Minimum of 488k needed.\n");
        WaitHard(330);
    }
    episode = 0;
    if (isShareware == 0) {
        if (FileExists("volume3a.ms3") && FileExists("volume3b.ms3")) episode = 3;
        if (FileExists("volume2a.ms2") && FileExists("volume2b.ms2")) episode = 2;
    }
    if (FileExists("volume1a.ms1") && FileExists("volume1b.ms1")) episode = 1;
    if (episode == 0) {
        printf("error: VOLUME file missing.\n");
#ifdef PLATFORM_SDL
        PlatformError("No game data found. Put the VOLUMExy.MSx files next to the program,\n"
            "or use --data to name their directory.");
#endif
        exit(0);
    }
    StartSoundBlaster();
    StartAdLib();
    if (AdLibPresent) {
        printf("ADLIB detected.\n");
    } else {
        printf("ADLIB not detected.\n");
    }
    if (SoundBlasterPresent) {
        printf("SOUNDBLASTER detected.\n");
    } else {
        printf("SOUNDBLASTER not detected.\n");
    }
#ifdef PLATFORM_DOS
    WaitHard(330);      /* time to read the messages before the mode changes */
#endif
    LoadConfigurationData();
    if ((musicBuffer = malloc(35000)) == NULL) exit(0);
    InitializeSystem();
    if (isStartupAborted != 1) {
        titleIdleCount = 0;
        frameCount = 1;
        LoadHighScores();
        ReadSaveSlotNames();
        LoadDemoData(0);
        mem2 = coreleft();
#ifdef PLATFORM_SDL
        (void)mem2;
        isGameReady = true;
#endif
#ifdef TRACE
        TraceRun();
#endif
        while (isQuitRequested == 0) {
            if (frameCount != 1) InnerMain();
            if (frameCount == 1 && titleRequest == 0) {
                SetDrawPage(drawPageNumber);
                SelectActivePage(drawPageNumber);
                LoadFullscreenImage("titledr.dr1");
                if (isMenuFromTitle == 1) {
                    RevealFullscreenImageStretched(4);
                    RevealFullscreenImageStretched(2);
                }
                RevealFullscreenImageStretched(1);
                SetDrawPage(!drawPageNumber);
                RevealFullscreenImageStretched(1);
                CopyPage(drawPageNumber, 0);
                ToggleDrawPage2();
            }
            if (frameCount < 100 && frameCount > 0) ToggleDrawPage2();
            if (frameCount == 100 || titleRequest == 1) {
                ShowCredits();
                titleRequest = 0;
            }
            if ((frameCount >= 200 && frameCount < 300) || titleRequest == 2) {
                ShowPowerupInfo();
                titleRequest = 0;
            }
            if (frameCount == 300 || titleRequest == 3) {
                frameCount = 400;
                titleRequest = 0;
            }
            if (frameCount == 400 || titleRequest == 4) {
                RunDemos();
                StartMusic("rockit.imf");
                titleRequest = 0;
                frameCount = 0;
            }
            frameCount++;
            if (frameCount > 400) frameCount = 0;
            if (frameCount > 1 && lastScancode == SCANCODE_ESC && isMenuFromTitle == 1) {
                SelectActivePage(drawPageNumber);
                PromptQuitConfirm();
                frameCount = 0;
            }
            WaitHard(isMenuFromTitle * 11);
        }
    }
    if (SB_IsVocPlaying()) SB_StopSound();
    SB_Shutdown();
    StopAdLibPlayback();
    SaveConfigurationData();
    SaveHighScores();
    textmode(3);
    if (isStartupAborted == 0) DrawFullscreenText();
    StopAdLib();
#ifdef PLATFORM_DOS
    disable();
    setvect(9, savedInt9);
    SilenceSpeaker();
    enable();
#endif
    exit(0);
}

/* ---- functions from later in the module (the rest of the module goes here) */
