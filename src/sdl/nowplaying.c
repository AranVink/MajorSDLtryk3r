/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * THE SONG'S COVER, TITLE, ARTIST AND ALBUM, for soloist.c
 *
 * Drawn on the window, not in the EGA's memory. With enough room beside the
 * picture (full screen on a wide monitor), they stay there while the song plays.
 * Otherwise they cover a corner of the picture for a few seconds.
 *
 * A thread downloads the cover with the "curl" program, which Windows has too. The
 * text does not wait for it. The last cover is kept, as most songs share one.
 *
 * This follows https://developer.spotify.com/documentation/design: the full logo in
 * green on black, at least 70 pixels wide, with half its height free on all sides; the
 * whole cover, with round corners and nothing on it; and a link to the song. The setup
 * scripts download the logo.
 */
#include <SDL3/SDL.h>
#include "platform_sdl.h"
#define STBI_NO_STDIO
#include "../../third_party/stb/stb_image.h"

#define SHOW_TIME       6000            /* ms, on top of the picture */
#define MAX_DOWNLOAD    (4 * 1024 * 1024)
#define CURSOR_TIME     3000            /* ms, after the mouse has moved */
#define MIN_SIDE        120             /* pixels beside the picture */
#define GLYPH           SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE
#define LINE_HEIGHT     (GLYPH + 3)
#define LOGO_WIDTH      72
#define PADDING         10              /* at least half the logo's height, 72 / 3.66 / 2 */
#define LINK_TEXT       "OPEN SPOTIFY"  /* one of the texts that Spotify allows */
#define COVER_SIZE      64              /* on top of the picture */
#define TEXT_COLUMNS    24
#define MIN_COLUMNS     ((LOGO_WIDTH + PADDING) / GLYPH + 1 + (int)sizeof(LINK_TEXT) - 1)     /* logo and link */

static SDL_Thread    *thread = NULL;
static SDL_Mutex     *lock = NULL;
static SDL_Condition *changed = NULL;
static SDL_AtomicInt  isQuitting;

/* Under `lock` */
static TrackInfo    track;              /* title "": nothing to show */
static int          isPaused = 0;
static Uint64       showEnd = 0;
static int          version = 0;        /* counts changes of all these */
static SDL_Surface *cover = NULL;
static char         coverUrl[sizeof(track.coverUrl)];   /* of `cover` */
static int          coverVersion = 0;
static int          request = 0;        /* counts downloads wanted */

/* Only for the game's thread */
static SDL_Texture *texture = NULL;
static int          textureVersion = 0;
static Uint8       *logo = NULL;        /* RGBA, without its transparent edges */
static int          logoW, logoH;
static SDL_Texture *logoTexture = NULL;
static int          logoTextureW = 0, logoTextureH = 0;
static SDL_FRect    linkArea;           /* in pixels; empty when nothing is shown */
static int          isHovering = 0;
static Uint64       cursorEnd = 0;      /* 0: hidden */
static SDL_Cursor  *handCursor = NULL;

/*
 * The thread
 */

/* Returns NULL on failure. Free the result with SDL_free(). */
static Uint8 *Download(const char *url, int *size)
{
    const char *args[] = {
        "curl", "-q", "--fail", "--silent", "--location", "--proto", "=https", "--proto-redir", "=https",
        "--max-time", "15", "--url", url, NULL
    };
    SDL_PropertiesID props;
    SDL_Process *process;
    SDL_IOStream *io;
    Uint8 *data = SDL_malloc(MAX_DOWNLOAD);
    size_t length = 0;
    int isComplete = 0;

    if (data == NULL) return NULL;
    props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
#ifdef _WIN32
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);    /* no console window */
#endif
    process = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    if (process == NULL) {
        fprintf(stderr, "soloist: cannot run curl for the cover: %s\n", SDL_GetError());
        SDL_free(data);
        return NULL;
    }
    io = SDL_GetProcessOutput(process);
    while (!SDL_GetAtomicInt(&isQuitting) && length < MAX_DOWNLOAD) {
        size_t got = SDL_ReadIO(io, data + length, MAX_DOWNLOAD - length);

        length += got;
        if (got > 0) continue;
        if (SDL_GetIOStatus(io) != SDL_IO_STATUS_NOT_READY) {
            isComplete = 1;
            break;
        }
        SDL_Delay(5);
    }
    if (!isComplete) SDL_KillProcess(process, true);
    SDL_WaitProcess(process, true, NULL);
    SDL_DestroyProcess(process);
    if (!isComplete || length == 0) {
        SDL_free(data);
        return NULL;
    }
    *size = (int)length;
    return data;
}

static SDL_Surface *LoadCover(const char *url)
{
    int size, width, height, channels;
    Uint8 *data = Download(url, &size);
    stbi_uc *pixels;
    SDL_Surface *borrowed, *result = NULL;

    if (data == NULL) return NULL;
    pixels = stbi_load_from_memory(data, size, &width, &height, &channels, 3);
    SDL_free(data);
    if (pixels == NULL) return NULL;
    borrowed = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGB24, pixels, width * 3);
    if (borrowed != NULL) result = SDL_DuplicateSurface(borrowed);
    SDL_DestroySurface(borrowed);
    stbi_image_free(pixels);
    return result;
}

static int SDLCALL CoverThread(void *userdata)
{
    int done = 0;

    (void)userdata;
    for (;;) {
        char url[sizeof(coverUrl)];
        SDL_Surface *surface;

        SDL_LockMutex(lock);
        while (request == done && !SDL_GetAtomicInt(&isQuitting)) SDL_WaitCondition(changed, lock);
        done = request;
        SDL_strlcpy(url, track.coverUrl, sizeof(url));
        SDL_UnlockMutex(lock);
        if (SDL_GetAtomicInt(&isQuitting)) break;
        if (SDL_strncmp(url, "https://", 8) != 0) continue;

        surface = LoadCover(url);
        if (surface == NULL) {
            if (!SDL_GetAtomicInt(&isQuitting)) fprintf(stderr, "soloist: cannot get the cover %s\n", url);
            continue;
        }
        SDL_LockMutex(lock);
        if (request == done) {
            cover = surface;            /* it was NULL since the request */
            SDL_strlcpy(coverUrl, url, sizeof(coverUrl));
            coverVersion++;
            version++;
            showEnd = SDL_GetTicks() + SHOW_TIME;
            surface = NULL;
        }
        SDL_UnlockMutex(lock);
        SDL_DestroySurface(surface);
    }
    return 0;
}

/*
 * Called by soloist.c, on any thread
 */

static void LoadLogo(const char *path)
{
    size_t size;
    void *data = SDL_LoadFile(path, &size);
    int width, height, channels, left, right, top, bottom, x, y;
    stbi_uc *pixels = data != NULL ? stbi_load_from_memory(data, (int)size, &width, &height, &channels, 4) : NULL;

    SDL_free(data);
    if (pixels == NULL) {
        fprintf(stderr, "soloist: no Spotify logo; run the setup script in tools with \"logo\"\n");
        return;
    }
    left = width; top = height; right = bottom = -1;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            if (pixels[(y * width + x) * 4 + 3] == 0) continue;
            left = SDL_min(left, x);
            right = SDL_max(right, x);
            top = SDL_min(top, y);
            bottom = y;
        }
    }
    logoW = right - left + 1;
    logoH = bottom - top + 1;
    if (right >= 0) logo = SDL_malloc((size_t)logoW * logoH * 4);
    for (y = 0; logo != NULL && y < logoH; y++) {
        SDL_memcpy(logo + y * logoW * 4, pixels + ((top + y) * width + left) * 4, logoW * 4);
    }
    stbi_image_free(pixels);
}

void NowPlayingStart(const char *logoPath)
{
    LoadLogo(logoPath);
    lock = SDL_CreateMutex();
    changed = SDL_CreateCondition();
    if (lock != NULL && changed != NULL) thread = SDL_CreateThread(CoverThread, "cover", NULL);
}

void NowPlayingStop(void)
{
    if (thread == NULL) return;
    SDL_LockMutex(lock);
    SDL_SetAtomicInt(&isQuitting, 1);
    SDL_SignalCondition(changed);
    SDL_UnlockMutex(lock);
    SDL_WaitThread(thread, NULL);
    thread = NULL;
    SDL_DestroySurface(cover);
    cover = NULL;
    SDL_free(logo);
    logo = NULL;
    SDL_DestroyCursor(handCursor);
    handCursor = NULL;
}

/* NULL: no song */
void NowPlayingSet(const TrackInfo *info)
{
    if (thread == NULL) return;
    SDL_LockMutex(lock);
    version++;
    if (info == NULL) {
        track.title[0] = '\0';
    } else {
        track = *info;
        showEnd = SDL_GetTicks() + SHOW_TIME;
        if (SDL_strcmp(track.coverUrl, coverUrl) != 0) {
            SDL_DestroySurface(cover);
            cover = NULL;
            coverUrl[0] = '\0';
            coverVersion++;
            request++;
            SDL_SignalCondition(changed);
        }
    }
    SDL_UnlockMutex(lock);
}

void NowPlayingSetPaused(int paused)
{
    if (thread == NULL) return;
    SDL_LockMutex(lock);
    if (isPaused != paused) version++;
    isPaused = paused;
    SDL_UnlockMutex(lock);
}

/*
 * Drawing, on the game's thread
 */

/* Must the window be drawn again? */
int NowPlayingHasChanged(void)
{
    static int lastVersion = 0, wasNew = 0;
    int isNew, result;

    if (thread == NULL) return 0;
    SDL_LockMutex(lock);
    /* A mouse that lies still is no longer in use. */
    if (cursorEnd != 0 && SDL_GetTicks() >= cursorEnd) {
        SDL_HideCursor();
        cursorEnd = 0;
        if (isHovering) version++;
        isHovering = 0;
    }
    /* Do not take it away from under the mouse. */
    if (isHovering && linkArea.w > 0) showEnd = SDL_max(showEnd, cursorEnd);
    isNew = SDL_GetTicks() < showEnd;
    result = version != lastVersion || isNew != wasNew;
    lastVersion = version;
    wasNew = isNew;
    SDL_UnlockMutex(lock);
    return result;
}

/* Write `text` in lines of at most `columns` characters, broken at spaces where
   possible. Returns the number of lines. Only counts them if `renderer` is NULL. */
static int DrawWrapped(SDL_Renderer *renderer, float x, float y, int columns, const char *text)
{
    int lines = 0;

    while (*text != '\0') {
        const char *p = text, *end = NULL;
        char line[256];
        int count = 0;

        while (*p != '\0' && count < columns) {
            if (*p == ' ') end = p;
            SDL_StepUTF8(&p, NULL);
            count++;
        }
        if (*p == '\0' || *p == ' ' || end == NULL || end == text) end = p;
        if (renderer != NULL) {
            SDL_strlcpy(line, text, SDL_min(sizeof(line), (size_t)(end - text) + 1));
            SDL_RenderDebugText(renderer, x, y + lines * LINE_HEIGHT, line);
        }
        lines++;
        text = end;
        while (*text == ' ') text++;
    }
    return lines;
}

/* Title, artist and album. Returns the height. */
static float DrawDetails(SDL_Renderer *renderer, float x, float y, int columns)
{
    static const Uint8 greys[] = { 255, 200, 150 };
    const char *texts[] = { track.title, track.artist, track.album };
    int lines = 0, i;

    for (i = 0; i < 3; i++) {
        if (renderer != NULL) SDL_SetRenderDrawColor(renderer, greys[i], greys[i], greys[i], 255);
        lines += DrawWrapped(renderer, x, y + lines * LINE_HEIGHT, columns, texts[i]);
    }
    return lines * LINE_HEIGHT;
}

/* The logo on black, at its final size in pixels. The file is some 16 times as large,
   so every pixel is the average of all that it covers. */
static SDL_Texture *ScaleLogo(SDL_Renderer *renderer, int width, int height)
{
    SDL_Surface *surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGB24);
    SDL_Texture *result;
    int x, y;

    if (surface == NULL) return NULL;
    for (y = 0; y < height; y++) {
        int top = y * logoH / height, bottom = SDL_max((y + 1) * logoH / height, top + 1);

        for (x = 0; x < width; x++) {
            int left = x * logoW / width, right = SDL_max((x + 1) * logoW / width, left + 1);
            Uint8 *to = (Uint8 *)surface->pixels + y * surface->pitch + x * 3;
            Uint64 sums[3] = { 0, 0, 0 };
            int row, column, i;

            for (row = top; row < bottom; row++) {
                for (column = left; column < right; column++) {
                    const Uint8 *from = logo + (row * logoW + column) * 4;

                    for (i = 0; i < 3; i++) sums[i] += from[i] * from[3];
                }
            }
            for (i = 0; i < 3; i++) to[i] = sums[i] / 255 / ((bottom - top) * (right - left));
        }
    }
    result = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    return result;
}

static float LogoHeight(void) { return logo != NULL ? (float)LOGO_WIDTH * logoH / logoW : GLYPH; }

/* Returns the width. Without the logo's file, its place has the name in plain text. */
static float DrawLogo(SDL_Renderer *renderer, float x, float y, int scale)
{
    int width = LOGO_WIDTH * scale, height = SDL_lroundf(LogoHeight() * scale);
    SDL_FRect rect = { x, y, LOGO_WIDTH, (float)height / scale };

    if (logo != NULL && (logoTextureW != width || logoTextureH != height)) {
        SDL_DestroyTexture(logoTexture);
        logoTexture = ScaleLogo(renderer, width, height);
        logoTextureW = width;
        logoTextureH = height;
    }
    if (logoTexture != NULL) {
        SDL_RenderTexture(renderer, logoTexture, NULL, &rect);
    } else {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDebugText(renderer, x, y, "Spotify");
    }
    return LOGO_WIDTH;
}

static void DrawLink(SDL_Renderer *renderer, float x, float y)
{
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, x, y, LINK_TEXT);
    if (isHovering) SDL_RenderLine(renderer, x, y + GLYPH + 1, x + (sizeof(LINK_TEXT) - 1) * GLYPH - 1, y + GLYPH + 1);
}

/* The whole cover in a square, without changing its shape. The background is black, so
   black pixels make its corners round. */
static void DrawCover(SDL_Renderer *renderer, float x, float y, float size, int scale)
{
    float width, height;
    SDL_FRect rect;
    int radius, i;

    if (texture == NULL) return;
    SDL_GetTextureSize(texture, &width, &height);
    rect.w = size * SDL_min(width / height, 1);
    rect.h = size * SDL_min(height / width, 1);
    rect.x = x + (size - rect.w) / 2;
    rect.y = y + (size - rect.h) / 2;
    SDL_RenderTexture(renderer, texture, NULL, &rect);

    SDL_SetRenderScale(renderer, 1, 1);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    rect = (SDL_FRect){ rect.x * scale, rect.y * scale, rect.w * scale, rect.h * scale };
    radius = scale > 1 ? 8 : 4;         /* small and large screens */
    for (i = 0; i < radius; i++) {
        float rise = radius - i - 0.5f, inset = SDL_roundf(radius - SDL_sqrtf(radius * radius - rise * rise));
        SDL_FRect corners[4] = {
            { rect.x, rect.y + i, inset, 1 }, { rect.x + rect.w - inset, rect.y + i, inset, 1 },
            { rect.x, rect.y + rect.h - 1 - i, inset, 1 }, { rect.x + rect.w - inset, rect.y + rect.h - 1 - i, inset, 1 }
        };

        if (inset > 0) SDL_RenderFillRects(renderer, corners, 4);
    }
    SDL_SetRenderScale(renderer, scale, scale);
}

/* A click on any of it opens the song in Spotify. */
void NowPlayingHandleMouse(SDL_Renderer *renderer, const SDL_Event *event)
{
    SDL_Event copy = *event;
    SDL_FPoint point;
    int wasHovering = isHovering;
    char link[sizeof(track.link)];

    if (thread == NULL) return;
    SDL_ConvertEventToRenderCoordinates(renderer, &copy);       /* pixels */
    if (copy.type == SDL_EVENT_MOUSE_MOTION) point = (SDL_FPoint){ copy.motion.x, copy.motion.y };
    else point = (SDL_FPoint){ copy.button.x, copy.button.y };

    SDL_LockMutex(lock);
    SDL_strlcpy(link, track.link, sizeof(link));
    isHovering = link[0] != '\0' && linkArea.w > 0 && SDL_PointInRectFloat(&point, &linkArea);
    if (isHovering != wasHovering) version++;
    SDL_UnlockMutex(lock);

    if (isHovering && handCursor == NULL) handCursor = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
    SDL_SetCursor(isHovering && handCursor != NULL ? handCursor : SDL_GetDefaultCursor());
    if (cursorEnd == 0) SDL_ShowCursor();
    cursorEnd = SDL_GetTicks() + CURSOR_TIME;

    if (isHovering && copy.type == SDL_EVENT_MOUSE_BUTTON_DOWN && copy.button.button == SDL_BUTTON_LEFT &&
        !SDL_OpenURL(link)) fprintf(stderr, "soloist: cannot open %s: %s\n", link, SDL_GetError());
}

/* `picture` is where the game's picture is in the window. The space beside it must
   be black. */
void NowPlayingDraw(SDL_Renderer *renderer, const SDL_FRect *picture)
{
    int side, scale;
    float x, y;

    if (thread == NULL) return;
    SDL_LockMutex(lock);
    if (textureVersion != coverVersion) {
        SDL_DestroyTexture(texture);
        texture = cover != NULL ? SDL_CreateTextureFromSurface(renderer, cover) : NULL;
        textureVersion = coverVersion;
    }
    side = (int)picture->x;
    scale = SDL_max((int)picture->h / 360, 1);
    linkArea = (SDL_FRect){ 0, 0, 0, 0 };
    if (track.title[0] == '\0' || isPaused) {
        /* nothing */
    } else if (side >= MIN_SIDE) {
        float width, size, start;

        /* Everything is in units of `scale` pixels, on whole pixels. */
        scale = SDL_clamp(side / MIN_SIDE, 1, scale);
        width = side / scale - 2 * PADDING;
        size = texture != NULL ? SDL_min(width, (int)picture->h / scale / 2) : 0;
        x = SDL_ceilf((picture->x + picture->w) / scale) + PADDING;
        y = start = SDL_ceilf(picture->y / scale) + PADDING;
        SDL_SetRenderScale(renderer, scale, scale);
        DrawCover(renderer, x, y, size, scale);
        if (size > 0) y += size + PADDING;
        y += DrawDetails(renderer, x, y, (int)width / GLYPH) + PADDING;
        DrawLogo(renderer, x, y, scale);
        y += SDL_ceilf(LogoHeight()) + PADDING;
        DrawLink(renderer, x, y);
        linkArea = (SDL_FRect){ x, start, width, y + GLYPH - start };
    } else if (SDL_GetTicks() < showEnd) {
        float size = texture != NULL ? COVER_SIZE : 0, left = size > 0 ? size + PADDING : 0, height;
        float logoHeight = SDL_ceilf(LogoHeight());
        int columns = SDL_min(TEXT_COLUMNS, (int)((picture->w / scale - left - 4 * PADDING) / GLYPH));

        columns = SDL_max(columns, MIN_COLUMNS);
        height = DrawDetails(NULL, 0, 0, columns) + PADDING + logoHeight;
        x = SDL_ceilf(picture->x / scale) + PADDING;
        y = SDL_ceilf(picture->y / scale) + PADDING;
        linkArea = (SDL_FRect){ x, y, left + columns * GLYPH + 2 * PADDING, SDL_max(size, height) + 2 * PADDING };
        SDL_SetRenderScale(renderer, scale, scale);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderFillRect(renderer, &linkArea);
        DrawCover(renderer, x + PADDING, y + PADDING, size, scale);
        x += PADDING + left;
        y += PADDING;
        y += DrawDetails(renderer, x, y, columns) + PADDING;
        x += DrawLogo(renderer, x, y, scale) + PADDING;
        DrawLink(renderer, x, y + SDL_floorf((logoHeight - GLYPH) / 2));
    }
    linkArea = (SDL_FRect){ linkArea.x * scale, linkArea.y * scale, linkArea.w * scale, linkArea.h * scale };
    SDL_SetRenderScale(renderer, 1, 1);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);     /* for SDL_RenderClear() */
    SDL_UnlockMutex(lock);
}
