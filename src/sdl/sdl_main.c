/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * WINDOW, INPUT AND TIME
 *
 * SDL3 stands in for the monitor, the keyboard controller, the game port and
 * the 140 Hz side of the timer interrupt. The game spends its waiting time in
 * loops that poll variables its interrupt handlers used to change;
 * PlatformIdle() sits in those loops and does the handlers' work.
 */
#include <SDL3/SDL.h>
#include <limits.h>
#include <unistd.h>
#include "../stryker.h"
#ifdef PLATFORM_WINDOWS
/* windows.h has its own ideas about far, pascal, byte and word */
__declspec(dllimport) int __stdcall AttachConsole(unsigned long pid);
#endif

#define PIT_CLOCK       1193182
#define SCREEN_W        320
#define SCREEN_H        200
#define FRAME_NS        (SDL_NS_PER_SECOND / 70)    /* the EGA's refresh rate */
#define MAX_LAG_NS      (SDL_NS_PER_SECOND / 5)
#define KEY_QUEUE_SIZE  64
#define MAX_WING        128     /* playfield added on each side, at most */

static SDL_Window   *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture  *texture = NULL;
static SDL_Gamepad  *gamepad = NULL;
static int  isGamepadNew = 0;
static int  isFullscreen = 0;
static int  windowScale = 3;
static int  textureW = 0, textureH = 0;
static int  isAspectCorrected = 1;
static int  isWidescreen = 0;
static int  isSmooth = 1;
static int  needsRedraw = 1;

static byte keyQueue[KEY_QUEUE_SIZE];
static unsigned keyHead = 0, keyTail = 0;
static byte keyboardPort = 0;

static Uint64 nextTick = 0, nextFrame = 0;
static Uint64 tickLength = SDL_NS_PER_SECOND / 140, lastTick = 0;
static Uint64 tickCount = 0;
static Uint64 frameLength = FRAME_NS;   /* between two pictures */
static int  hasVSync = 0;

/* Game port: how many more reads each axis bit stays set after a trigger */
static int stickCountX = 0, stickCountY = 0;

#define STICK_MIN    10             /* reads for left/up, centre, right/down */
#define STICK_CENTER 110
#define STICK_MAX    210

/*
 * Keyboard
 */

/* SDL scancode to PC scancode set 1. The game ignores E0h prefixes, so the
   grey keys share codes with the keypad. */
static byte ToPCScancode(SDL_Scancode code)
{
    static const byte letters[26] = {
        0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
        0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c
    };

    if (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_Z) return letters[code - SDL_SCANCODE_A];
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_0) return code - SDL_SCANCODE_1 + 0x02;
    if (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F10) return code - SDL_SCANCODE_F1 + 0x3b;

    switch (code) {
    case SDL_SCANCODE_ESCAPE:       return 0x01;
    case SDL_SCANCODE_MINUS:        return 0x0c;
    case SDL_SCANCODE_EQUALS:       return 0x0d;
    case SDL_SCANCODE_BACKSPACE:    return 0x0e;
    case SDL_SCANCODE_TAB:          return 0x0f;
    case SDL_SCANCODE_LEFTBRACKET:  return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:     return 0x1c;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL:        return 0x1d;
    case SDL_SCANCODE_SEMICOLON:    return 0x27;
    case SDL_SCANCODE_APOSTROPHE:   return 0x28;
    case SDL_SCANCODE_GRAVE:        return 0x29;
    case SDL_SCANCODE_LSHIFT:       return 0x2a;
    case SDL_SCANCODE_BACKSLASH:    return 0x2b;
    case SDL_SCANCODE_COMMA:        return 0x33;
    case SDL_SCANCODE_PERIOD:       return 0x34;
    case SDL_SCANCODE_SLASH:
    case SDL_SCANCODE_KP_DIVIDE:    return 0x35;
    case SDL_SCANCODE_RSHIFT:       return 0x36;
    case SDL_SCANCODE_KP_MULTIPLY:  return 0x37;
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT:         return 0x38;
    case SDL_SCANCODE_SPACE:        return 0x39;
    case SDL_SCANCODE_CAPSLOCK:     return 0x3a;
    case SDL_SCANCODE_NUMLOCKCLEAR: return 0x45;
    case SDL_SCANCODE_SCROLLLOCK:   return 0x46;
    case SDL_SCANCODE_HOME:
    case SDL_SCANCODE_KP_7:         return 0x47;
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_KP_8:         return 0x48;
    case SDL_SCANCODE_PAGEUP:
    case SDL_SCANCODE_KP_9:         return 0x49;
    case SDL_SCANCODE_KP_MINUS:     return 0x4a;
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_KP_4:         return 0x4b;
    case SDL_SCANCODE_KP_5:         return 0x4c;
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_KP_6:         return 0x4d;
    case SDL_SCANCODE_KP_PLUS:      return 0x4e;
    case SDL_SCANCODE_END:
    case SDL_SCANCODE_KP_1:         return 0x4f;
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_KP_2:         return 0x50;
    case SDL_SCANCODE_PAGEDOWN:
    case SDL_SCANCODE_KP_3:         return 0x51;
    case SDL_SCANCODE_INSERT:
    case SDL_SCANCODE_KP_0:         return 0x52;
    case SDL_SCANCODE_DELETE:
    case SDL_SCANCODE_KP_PERIOD:    return 0x53;
    case SDL_SCANCODE_F11:          return 0x57;
    case SDL_SCANCODE_F12:          return 0x58;
    default:                        return 0;
    }
}

static void QueueKey(byte code)
{
    if (QuickKey(code)) return;
    if (code == 0 || (code & 0x7f) == 0 || keyHead - keyTail >= KEY_QUEUE_SIZE) return;
    keyQueue[keyHead++ % KEY_QUEUE_SIZE] = code;
}

/* Let go of every key the game polls, for when the window loses the focus. */
static void ReleaseKeys(void)
{
    int count, i;
    const bool *state = SDL_GetKeyboardState(&count);

    for (i = 0; i < count; i++) {
        byte code = state[i] ? ToPCScancode((SDL_Scancode)i) : 0;

        if (code != 0) QueueKey(code | 0x80);
    }
}

/*
 * Events
 */

static void OpenGamepad(SDL_JoystickID id)
{
    if (gamepad != NULL) return;
    gamepad = SDL_OpenGamepad(id);
    isGamepadNew = gamepad != NULL;
}

/* Enable a newly connected gamepad without the calibration screen: the game
   port model always produces the same range. */
static void SetUpGamepad(void)
{
    isGamepadNew = 0;
    isJoystickReady = true;
    joystickBandLeft[JOYSTICK_A] = joystickBandTop[JOYSTICK_A] = (STICK_MIN + STICK_CENTER) / 2;
    joystickBandRight[JOYSTICK_A] = joystickBandBottom[JOYSTICK_A] = (STICK_CENTER + STICK_MAX) / 2;
}

static void HandleGamepadButton(const SDL_GamepadButtonEvent *event)
{
    byte up = event->down ? 0 : 0x80;

    if (event->button == SDL_GAMEPAD_BUTTON_START) QueueKey(SCANCODE_ENTER | up);
    if (event->button == SDL_GAMEPAD_BUTTON_BACK) QueueKey(SCANCODE_ESC | up);
}

static void SetFrameRate(void);

static void PollEvents(void)
{
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            PlatformQuit();
            break;
        case SDL_EVENT_KEY_DOWN:
            if (event.key.scancode == SDL_SCANCODE_RETURN && (event.key.mod & SDL_KMOD_ALT)) {
                if (!event.key.repeat) {
                    isFullscreen = !isFullscreen;
                    SDL_SetWindowFullscreen(window, isFullscreen);
                }
                break;
            }
            /* Repeats go through too: a PC keyboard sends them. */
            QueueKey(ToPCScancode(event.key.scancode));
            break;
        case SDL_EVENT_KEY_UP:
            QueueKey(ToPCScancode(event.key.scancode) | 0x80);
            break;
        case SDL_EVENT_MOUSE_MOTION:
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            NowPlayingHandleMouse(renderer, &event);
            break;
        case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
            SetFrameRate();
            break;
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            ReleaseKeys();
            break;
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            needsRedraw = 1;
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            OpenGamepad(event.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_REMOVED:
            if (gamepad != NULL && SDL_GetGamepadID(gamepad) == event.gdevice.which) {
                SDL_CloseGamepad(gamepad);
                gamepad = NULL;
                isGamepadNew = 0;
                isJoystickReady = false;
                cmdNorth = cmdSouth = cmdWest = cmdEast = cmdFire = cmdBomb = false;
            }
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        case SDL_EVENT_GAMEPAD_BUTTON_UP:
            HandleGamepadButton(&event.gbutton);
            break;
        }
    }
    /* RunDemos() turns the joystick off and restores it later. */
    if (isGamepadNew && demoState != DEMO_STATE_PLAY) SetUpGamepad();
}

/*
 * Screen
 */

/*
 * The game's 320x200 pixels filled a 4:3 monitor, so each was 1.2 times as high as
 * wide. With the correction on, the picture is the largest 4:3 one that fits, in
 * steps of 8 pixels. With it off, pixels are square, at the largest whole scale.
 * These are RigelEngine's rules for its "Aspect ratio correction" option.
 *
 * A wide picture has `*wing` more pixels on both sides, as many as fit. Without room for
 * any, or with `wing` NULL, it is the usual one.
 */
static SDL_FRect PictureArea(int width, int height, int *wing)
{
    SDL_FRect area;

    if (wing != NULL) {
        float unit;             /* the size of a pixel, sideways */
        int rows;

        if (isAspectCorrected) {
            rows = height - height % 8;
            unit = rows / 240.0f;
        } else {
            unit = SDL_min(width / SCREEN_W, height / SCREEN_H);
            rows = SCREEN_H * unit;
        }
        *wing = unit > 0 ? SDL_clamp(((int)(width / unit) - SCREEN_W) / 2, 0, MAX_WING) : 0;
        if (*wing > 0) {
            area.w = SDL_roundf((SCREEN_W + 2 * *wing) * unit);
            /* Rather a bit wider pixels than thin black bars */
            if (isAspectCorrected && width - area.w < 2 * unit) area.w = width;
            area.h = rows;
            area.x = SDL_floorf((width - area.w) / 2);
            area.y = SDL_floorf((height - area.h) / 2);
            return area;
        }
    }
    if (isAspectCorrected) {
        if (width * 3 > height * 4) {
            area.h = SDL_max(height - height % 8, 1);
            area.w = area.h * 4 / 3;
        } else {
            area.w = SDL_max(width - width % 8, 1);
            area.h = SDL_max(width * 3 / 4 - width * 3 / 4 % 8, 1);
        }
    } else {
        float scale = SDL_min(width / SCREEN_W, height / SCREEN_H);

        /* a window smaller than the picture */
        if (scale < 1) scale = SDL_min((float)width / SCREEN_W, (float)height / SCREEN_H);
        area.w = SCREEN_W * scale;
        area.h = SCREEN_H * scale;
    }
    area.x = SDL_floorf((width - area.w) / 2);
    area.y = SDL_floorf((height - area.h) / 2);
    return area;
}

/* 16:9 or 4:3 */
static int WindowWidth(int height, int isWide) { return isWide ? height * 16 / 9 : height * 4 / 3; }

/* Follow the display for smooth motion. The game itself needs no more than the EGA. */
static void SetFrameRate(void)
{
    const SDL_DisplayMode *display = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    float rate = display != NULL && display->refresh_rate > 0 ? display->refresh_rate : 60;

    hasVSync = SDL_SetRenderVSync(renderer, isSmooth ? 1 : 0) && isSmooth;
    frameLength = isSmooth ? (Uint64)(SDL_NS_PER_SECOND / rate) : FRAME_NS;
}

int PlatformGetAspectCorrection(void) { return isAspectCorrected; }

/* The choices have their own file: CONFIG.MS keeps the DOS game's format. */
static void SaveDisplaySettings(void)
{
    FILE *fp = fopen("display.ms", "w");

    needsRedraw = 1;
    if (fp == NULL) return;
    fprintf(fp, "aspect_correction %d\r\n", isAspectCorrected);
    fprintf(fp, "widescreen %d\r\n", isWidescreen);
    fprintf(fp, "smooth_motion %d\r\n", isSmooth);
    fclose(fp);
}

void PlatformSetAspectCorrection(int enabled)
{
    isAspectCorrected = enabled;
    SaveDisplaySettings();
}

int PlatformGetWidescreen(void) { return isWidescreen; }

/* A window that still has the shape of the other setting changes with it. */
void PlatformSetWidescreen(int enabled)
{
    int width, height;

    isWidescreen = enabled;
    SaveDisplaySettings();
    if (window == NULL || (SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))) return;
    SDL_GetWindowSize(window, &width, &height);
    if (abs(width - WindowWidth(height, !enabled)) <= 2) SDL_SetWindowSize(window, WindowWidth(height, enabled), height);
}

int PlatformGetSmoothMotion(void) { return isSmooth; }

void PlatformSetSmoothMotion(int enabled)
{
    isSmooth = enabled;
    SaveDisplaySettings();
    SetFrameRate();
}

static void LoadDisplaySettings(void)
{
    FILE *fp = fopen("display.ms", "r");
    char name[32];
    int value;

    if (fp == NULL) return;
    while (fscanf(fp, "%31s %d", name, &value) == 2) {
        if (strcmp(name, "aspect_correction") == 0) isAspectCorrected = value != 0;
        if (strcmp(name, "widescreen") == 0) isWidescreen = value != 0;
        if (strcmp(name, "smooth_motion") == 0) isSmooth = value != 0;
    }
    fclose(fp);
}

/* Make `texture` the right size. */
static int PrepareTexture(int width, int height)
{
    if (texture != NULL && width == textureW && height == textureH) return 1;
    SDL_DestroyTexture(texture);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    if (texture == NULL) return 0;
    textureW = width;
    textureH = height;
#if SDL_VERSION_ATLEAST(3, 4, 0)
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
#else
    SDL_SetTextureScaleMode(texture, width > SCREEN_W + 2 * MAX_WING ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST);
#endif
    return 1;
}

/* Draw a frame of a level, wide or smooth or both, straight into the texture. */
static int DrawScene(int wing, int size)
{
    static dword *pixels = NULL;
    static size_t allocated = 0;
    size_t needed = (size_t)(SCREEN_W + 2 * wing) * SCREEN_H * size * size * sizeof(dword);

    if (needed > allocated) {
        free(pixels);
        pixels = malloc(needed);
        allocated = pixels != NULL ? needed : 0;
        if (pixels == NULL) return 0;
    }
    if (!SceneRender(pixels, wing, size, isSmooth)) return 0;
    if (!PrepareTexture((SCREEN_W + 2 * wing) * size, SCREEN_H * size)) return 0;
    return SDL_UpdateTexture(texture, NULL, pixels, (SCREEN_W + 2 * wing) * size * sizeof(dword));
}

/* Returns false if the picture is the same as before. */
static int Present(void)
{
    static dword pixels[SCREEN_W * SCREEN_H];
    int isScene = SceneIsLevel() && (isWidescreen || isSmooth);

    if (renderer == NULL) return 0;
    if (NowPlayingHasChanged()) needsRedraw = 1;
    if (EgaHasChanged() || (isScene && isSmooth && SceneIsMoving())) needsRedraw = 1;
    if (needsRedraw) {
        SDL_FRect area;
        int width, height, wing = 0;

        SDL_GetRenderOutputSize(renderer, &width, &height);
        area = PictureArea(width, height, isScene && isWidescreen ? &wing : NULL);
        if (isScene && wing == 0 && !isSmooth) isScene = 0;
        if (!isScene || !DrawScene(wing, isSmooth ? SDL_clamp(((int)area.h + SCREEN_H - 1) / SCREEN_H, 2, SCENE_MAX_SCALE) : 1)) {
            area = PictureArea(width, height, NULL);
            EgaRender(pixels, 1);
            if (!PrepareTexture(SCREEN_W, SCREEN_H)) return 0;
            SDL_UpdateTexture(texture, NULL, pixels, SCREEN_W * sizeof(dword));
        }
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, NULL, &area);
        NowPlayingDraw(renderer, &area);
        SDL_RenderPresent(renderer);
        needsRedraw = 0;
        return 1;
    }
    return 0;
}

void PlatformStartVideo(void)
{
    if (window != NULL) return;
    if (!SDL_CreateWindowAndRenderer("Major Stryker", WindowWidth(240 * windowScale, isWidescreen), 240 * windowScale,
            SDL_WINDOW_RESIZABLE | (isFullscreen ? SDL_WINDOW_FULLSCREEN : 0), &window, &renderer)) {
        PlatformError("Cannot open a window.");
        exit(1);
    }
    if (!PrepareTexture(SCREEN_W, SCREEN_H)) {
        PlatformError("Cannot create a texture.");
        exit(1);
    }
    SetFrameRate();
    SDL_HideCursor();
}

/*
 * Time
 */

#ifdef TESTING
#include "testing.h"
#endif

double PlatformTicks(void)
{
#ifdef TESTING
    if (testScript != NULL) return testClock;
#endif
    return tickCount + (double)(SDL_GetTicksNS() - lastTick) / tickLength;
}

void PlatformIdle(void)
{
    Uint64 now;

#ifdef TESTING
    if (TestIdle()) return;
#endif
    PollEvents();

    /* One key at a time, so that a loop polling lastScancode sees each one. */
    if (keyHead != keyTail) {
        keyboardPort = keyQueue[keyTail++ % KEY_QUEUE_SIZE];
        KeyboardInterruptService();
        return;
    }

    /* Ticks before pictures: a picture shows the game at the time it is made. */
    now = SDL_GetTicksNS();
    if (nextTick == 0 || now > nextTick + MAX_LAG_NS) nextTick = now;
    if (now >= nextTick) {
        /* The game's clock runs at a quarter of the timer rate with an AdLib,
           and at the full rate without (see SetInterruptRate()). */
        dword clocks = SoundTimerDivisor() * (AdLibPresent ? adlibInterruptRate / 140 : 1);

        gameTickCount++;
        tickCount++;
        lastTick = nextTick;
        tickLength = clocks * SDL_NS_PER_SECOND / PIT_CLOCK;
        nextTick += tickLength;
        return;
    }
    if (now >= nextFrame) {
        /* With vsync, showing a picture takes until the display is ready for it. Come
           back a bit early for the next one. */
        nextFrame = now + frameLength;
        if (Present() && hasVSync) nextFrame = SDL_GetTicksNS() + frameLength / 2;
        return;
    }
    SDL_DelayNS(SDL_min(nextTick, nextFrame) - now);
}

/*
 * I/O ports
 */

static int StickReads(int axis, SDL_GamepadButton low, SDL_GamepadButton high)
{
    int value = SDL_GetGamepadAxis(gamepad, axis);

    if (SDL_GetGamepadButton(gamepad, low)) return STICK_MIN;
    if (SDL_GetGamepadButton(gamepad, high)) return STICK_MAX;
    return STICK_CENTER + value * (STICK_MAX - STICK_CENTER) / 32768;
}

static void TriggerGamePort(void)
{
    if (gamepad == NULL) return;
    SDL_UpdateGamepads();
    stickCountX = StickReads(SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_BUTTON_DPAD_LEFT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
    stickCountY = StickReads(SDL_GAMEPAD_AXIS_LEFTY, SDL_GAMEPAD_BUTTON_DPAD_UP, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
}

/* Bits 0-3 are the axis timers of sticks A and B, 4-7 their buttons (0 =
   pressed). An axis without a stick never times out. */
static byte ReadGamePort(void)
{
    byte value = 0xfc;

    if (gamepad == NULL) return 0xff;
    if (stickCountX > 0) { stickCountX--; value |= 0x01; }
    if (stickCountY > 0) { stickCountY--; value |= 0x02; }
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_SOUTH) ||
        SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_WEST) ||
        SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)) value &= ~0x10;
    if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_EAST) ||
        SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_NORTH) ||
        SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)) value &= ~0x20;
    return value;
}

void outport(word port, word value)
{
    EgaWritePort(port, value);
}

void outportb(word port, byte value)
{
    if (port == 0x201) TriggerGamePort();
    else if (port == 0x42 || port == 0x43 || port == 0x61) SoundWriteSpeakerPort(port, value);
}

byte inportb(word port)
{
    if (port == 0x60) return keyboardPort;
    if (port == 0x61) return SoundReadSpeakerPort();
    if (port == 0x201) return ReadGamePort();
    return 0xff;
}

/*
 * Startup and exit
 */

/* A Windows program that is not a console program has nowhere to print, unless
   the console it was started from lends its own. */
static void OpenConsole(void)
{
#ifdef PLATFORM_WINDOWS
    if (_fileno(stdout) < 0 && AttachConsole((unsigned long)-1)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
#endif
}

void PlatformError(const char *message)
{
    char text[512];

    snprintf(text, sizeof(text), "%s\n%s", message, SDL_GetError());
    fprintf(stderr, "error: %s\n", text);
#ifdef PLATFORM_WINDOWS
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Major Stryker", text, NULL);
#endif
}

static void Usage(void)
{
    printf(
        "usage: strykore [options]\n"
        "  --data DIR      directory with the VOLUMExy.MSx files\n"
        "  --save DIR      directory for high scores, saved games and settings\n"
        "  --fullscreen    start in full screen (Alt+Enter switches)\n"
        "  --scale N       window height, N x 240 (default 3)\n"
        "  --music [DIR]   music from your own audio files (see docs/music.md)\n"
        "  --soloist       music from Spotify Soloist (see docs/music.md, also for its terms)\n"
        "  --metal         metal versions of the title song and fanfare; with --music, or\n"
        "                  else from Soloist\n"
        "  --help          show this help\n");
}

/* Look for volume1a..3a in the usual places. */
static int FindDataDir(char *result, size_t size)
{
    const char *base = SDL_GetBasePath(), *env = getenv("STRYKORE_DATA");
    int i, ep;

    if (base == NULL) base = "";
    for (i = 0; i < 4; i++) {
        if (i == 0) snprintf(result, size, "%s", env != NULL ? env : ".");
        if (i == 1) snprintf(result, size, ".");
        if (i == 2) snprintf(result, size, "%s.", base);
        if (i == 3) snprintf(result, size, "%sdata", base);
        DosSetPaths(result, ".");
        for (ep = 1; ep <= 3; ep++) {
            char name[16];

            snprintf(name, sizeof(name), "volume%da.ms%d", ep, ep);
            if (DosFindData(name)) return 1;
        }
    }
    snprintf(result, size, ".");
    return 0;
}

static void Cleanup(void)
{
    RecordingStop();
    SoundClose();
    SDL_Quit();
}

/* Called first thing in main(). */
int PlatformStart(int argc, char **argv)
{
    char dataDir[PATH_MAX] = "", saveDir[PATH_MAX] = "";
    const char *musicDir = NULL;
    int i, useMusic = 0, useSoloist = 0, useMetal = 0;

    OpenConsole();
    for (i = 1; i < argc; i++) {
        const char *next = i + 1 < argc ? argv[i + 1] : NULL;

        if (strcmp(argv[i], "--data") == 0 && next) { snprintf(dataDir, sizeof(dataDir), "%s", next); i++; }
        else if (strcmp(argv[i], "--save") == 0 && next) { snprintf(saveDir, sizeof(saveDir), "%s", next); i++; }
        else if (strcmp(argv[i], "--scale") == 0 && next) { windowScale = SDL_clamp(atoi(next), 1, 16); i++; }
        else if (strcmp(argv[i], "--fullscreen") == 0) isFullscreen = 1;
        else if (strcmp(argv[i], "--soloist") == 0) useSoloist = 1;
        else if (strcmp(argv[i], "--metal") == 0) useMetal = 1;
        else if (strcmp(argv[i], "--music") == 0) {
            useMusic = 1;
            if (next != NULL && strncmp(next, "--", 2) != 0) { musicDir = next; i++; }
        }
        else {
            Usage();
            exit(strcmp(argv[i], "--help") == 0 ? 0 : 1);
        }
    }

    if (useMusic && useSoloist) {
        fprintf(stderr, "error: choose one of --music and --soloist\n");
        exit(1);
    }
    if (useMetal && !useMusic) useSoloist = 1;

    SDL_SetAppMetadata("Major Stryker (Strykore SDL3)", "1.4", NULL);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        PlatformError("Cannot start SDL.");
        exit(1);
    }
    atexit(Cleanup);

    if (dataDir[0] == '\0') FindDataDir(dataDir, sizeof(dataDir));
    if (saveDir[0] == '\0') {
        char *pref = SDL_GetPrefPath(NULL, "strykore");     /* creates it */

        snprintf(saveDir, sizeof(saveDir), "%s", pref != NULL ? pref : ".");
        SDL_free(pref);
    }
    DosSetPaths(dataDir, saveDir);
    LoadDisplaySettings();
    /* The recordings are louder than the AdLib. A saved choice replaces this default. */
    if (useMusic || useSoloist) SoundSetVolume(VOLUME_MUSIC, VOLUME_MAX * 8 / 10);
    SoundLoadVolumes();
    if (useMusic) RecordingStartFiles(musicDir, saveDir, useMetal);
    if (useSoloist) RecordingStartSoloist(useMetal);
#ifdef TESTING
    TestStart();
#endif
    return 1;
}

/* The window was closed: save what a normal exit saves, and leave. */
void PlatformQuit(void)
{
    if (isGameReady) {
        if (demoState != DEMO_STATE_PLAY) SaveConfigurationData();
        SaveHighScores();
    }
    exit(0);
}

/* Print an 80-column text screen (character, attribute) on the terminal. */
void PlatformShowText(const byte *cells, int rows)
{
    static const char *const high[128] = {
        "Ç","ü","é","â","ä","à","å","ç","ê","ë","è","ï","î","ì","Ä","Å",
        "É","æ","Æ","ô","ö","ò","û","ù","ÿ","Ö","Ü","¢","£","¥","₧","ƒ",
        "á","í","ó","ú","ñ","Ñ","ª","º","¿","⌐","¬","½","¼","¡","«","»",
        "░","▒","▓","│","┤","╡","╢","╖","╕","╣","║","╗","╝","╜","╛","┐",
        "└","┴","┬","├","─","┼","╞","╟","╚","╔","╩","╦","╠","═","╬","╧",
        "╨","╤","╥","╙","╘","╒","╓","╫","╪","┘","┌","█","▄","▌","▐","▀",
        "α","ß","Γ","π","Σ","σ","µ","τ","Φ","Θ","Ω","δ","∞","φ","ε","∩",
        "≡","±","≥","≤","⌠","⌡","÷","≈","°","∙","·","√","ⁿ","²","■"," "
    };
    static const char ansi[9] = "04261537";     /* PC colour order to ANSI */
    int row, col;

#ifdef PLATFORM_WINDOWS
    return;             /* no console of its own */
#endif
    if (!isatty(STDOUT_FILENO)) return;
    for (row = 0; row < rows; row++) {
        for (col = 0; col < 80; col++) {
            byte ch = *cells++, attr = *cells++;

            printf("\033[%c;3%c;4%cm", (attr & 8) ? '1' : '0', ansi[attr & 7], ansi[(attr >> 4) & 7]);
            if (ch >= 0x80) fputs(high[ch - 0x80], stdout);
            else putchar(ch < 0x20 ? ' ' : ch);
        }
        printf("\033[0m\n");
    }
}
