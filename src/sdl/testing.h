/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * TEST HOOKS, included by sdl_main.c when built with -DTESTING.
 *
 * With STRYKORE_SCRIPT set, the game runs on a virtual clock: every idle call is
 * a tick and nothing sleeps, so a run is fast and repeatable. The script has one
 * "TICK COMMAND ARGUMENT" per line, in order:
 *
 *   100 key 1c          press and release a key (PC scancode, hex)
 *   100 down 48         press a key;  100 up 48 releases it
 *   200 shot a.bmp      save the displayed page
 *   200 window b.bmp    save the window's contents, with the aspect ratio applied
 *   200 size 1280x720   resize the window
 *   200 graphics rtx    change the graphics (here to Ray Traced Xplosions)
 *   200 upscaler 1      0 DLSS (Deep Learning Stryker Sampling), 1 FSR, 2 none
 *   200 speed 60        draw a picture in each of the next 60 ticks, and print how long that takes
 *   200 split 1         split the screen, or not
 *   300 quit -          close the window
 *
 * With STRYKORE_AUDIO set too, the sound goes to that file, in step with the
 * virtual clock: raw 16-bit stereo at 49716 Hz.
 */
static FILE *testScript = NULL;
static unsigned long testClock = 0;
static unsigned long testTick;
static char testCommand[16], testArg[256];
static int hasTestLine = 0;

static FILE *testAudio = NULL;

void SoundMix(Sint16 *samples, int count);

/* One tick (1/140 s) of sound. */
static void TestSound(void)
{
    static Sint16 samples[400 * 2];
    static int rest = 0;
    int count = (49716 + rest) / 140;

    rest = (49716 + rest) % 140;
    SoundMix(samples, count);
#undef fwrite
    fwrite(samples, 4, count, testAudio);
}

static void NextTestLine(void)
{
    hasTestLine = fscanf(testScript, "%lu %15s %255s", &testTick, testCommand, testArg) == 3;
}

static void TestStart(void)
{
    const char *name = getenv("STRYKORE_SCRIPT");

    if (name == NULL) return;
#undef fopen
    testScript = fopen(name, "r");
    if (testScript == NULL) { perror(name); exit(1); }
    name = getenv("STRYKORE_AUDIO");
    if (name != NULL && (testAudio = fopen(name, "wb")) == NULL) { perror(name); exit(1); }
    NextTestLine();
}

static void TestShot(const char *name)
{
    static dword pixels[SCREEN_W * SCREEN_H];
    SDL_Surface *surface;

    EgaRender(pixels, 1);
    surface = SDL_CreateSurfaceFrom(SCREEN_W, SCREEN_H, SDL_PIXELFORMAT_XRGB8888, pixels, SCREEN_W * 4);
    if (!SDL_SaveBMP(surface, name)) { fprintf(stderr, "%s: %s\n", name, SDL_GetError()); exit(1); }
    SDL_DestroySurface(surface);
}

static int Present(void);

static void TestWindowShot(const char *name)
{
    SDL_Surface *surface;

    needsRedraw = 1;
    isTestShot = 1;
    Present();
    isTestShot = 0;
    surface = SDL_RenderReadPixels(renderer, NULL);
    SDL_RenderPresent(renderer);
    needsRedraw = 1;
    if (surface == NULL || !SDL_SaveBMP(surface, name)) { fprintf(stderr, "%s: %s\n", name, SDL_GetError()); exit(1); }
    SDL_DestroySurface(surface);
}

/* Time pictures of a level that goes on, and say how long the GPU takes: `speed 300` begins,
   and the next 300 ticks are drawn. */
static int testSpeedCount = 0, testSpeedTotal = 0, testSpeedLate;
static double testSpeedSum, testSpeedWorst;

static void TestSpeed(void)
{
    Uint64 start;
    double ms;

    if (testSpeedCount == 0) return;
    if (isModern) SDL_WaitForGPUIdle(RemasterOpen());
    start = SDL_GetTicksNS();
    needsRedraw = 1;
    Present();
    if (isModern) SDL_WaitForGPUIdle(RemasterOpen());
    ms = (SDL_GetTicksNS() - start) / 1e6;
    if (testSpeedCount <= testSpeedTotal) {     /* not the first: that makes the textures */
        testSpeedSum += ms;
        if (ms > testSpeedWorst) testSpeedWorst = ms;
        testSpeedLate += ms > 1000 / 60.0;
        if (getenv("STRYKORE_SPEED") != NULL) fprintf(stderr, "%.2f\n", ms);
    }
    if (--testSpeedCount == 0) {
        fprintf(stderr, "%s: %.2f ms a picture, at most %.2f, %d of %d too slow for 60 Hz\n", graphicsNames[graphicsSettings.graphics],
            testSpeedSum / testSpeedTotal, testSpeedWorst, testSpeedLate, testSpeedTotal);
    }
}

static int TestIdle(void)
{
    if (testScript == NULL) return 0;
    if (keyHead != keyTail) {
        keyboardPort = keyQueue[keyTail++ % KEY_QUEUE_SIZE];
        KeyboardInterruptService();
        return 1;
    }
    while (hasTestLine && testClock >= testTick) {
        byte code = strtoul(testArg, NULL, 16);

        if (strcmp(testCommand, "quit") == 0) PlatformQuit();
        else if (strcmp(testCommand, "shot") == 0) TestShot(testArg);
        else if (strcmp(testCommand, "window") == 0) TestWindowShot(testArg);
        else if (strcmp(testCommand, "size") == 0) {
            int width = 640, height = 480;

            sscanf(testArg, "%dx%d", &width, &height);
            SDL_SetWindowSize(window, width, height);
            SDL_SyncWindow(window);
        }
        else if (strcmp(testCommand, "graphics") == 0) {
            int i;

            for (i = 0; i <= GRAPHICS_COUNT; i++) if (strcmp(testArg, graphicsNames[i]) == 0) graphicsSettings.graphics = i;
            PlatformSetGraphics();
        }
        else if (strcmp(testCommand, "split") == 0) { graphicsSettings.isSplit = atoi(testArg); PlatformSetGraphics(); }
        else if (strcmp(testCommand, "speed") == 0) {
            testSpeedTotal = atoi(testArg);
            testSpeedCount = testSpeedTotal + 1;
            testSpeedSum = testSpeedWorst = testSpeedLate = 0;
        }
        else if (strcmp(testCommand, "upscaler") == 0) { graphicsSettings.upscaler = atoi(testArg) % UPSCALER_COUNT; PlatformSetGraphics(); }
        else if (strcmp(testCommand, "down") == 0) QueueKey(code);
        else if (strcmp(testCommand, "up") == 0) QueueKey(code | 0x80);
        else if (strcmp(testCommand, "key") == 0) {
            unsigned long release = testClock + 14;     /* 100 ms */

            QueueKey(code);
            strcpy(testCommand, "up");
            testTick = release;
            continue;
        }
        NextTestLine();
    }
    if (!hasTestLine) { fprintf(stderr, "test script ended without quit\n"); exit(2); }
    TestSpeed();
    testClock++;
    if (testAudio != NULL) TestSound();
    gameTickCount++;
    return 1;
}
