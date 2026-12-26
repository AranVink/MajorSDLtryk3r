/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * RECORDINGS INSTEAD OF THE ADLIB MUSIC
 *
 * music.c says what should play, and one of these plays it:
 *
 *   --music    the player's own audio files: this file
 *   --soloist  Spotify Soloist: soloist.c
 *
 * The IMF player keeps running all the time; SoundMix() leaves the OPL out while
 * RecordingIsMuting(). So the AdLib music is there for every song without a
 * recording.
 *
 * Files are found by their song's title. A thread decodes them, with the "ffmpeg"
 * program or, on Windows, with Media Foundation (mfdecode.c). A song starts as soon
 * as its first samples are there, and stays in memory to repeat without a gap.
 */
#include <SDL3/SDL.h>
#include "platform_sdl.h"

#define SAMPLE_RATE     49716           /* as sdl_sound.c */
#define CHUNK_FRAMES    SAMPLE_RATE     /* one second */
#define MAX_CHUNKS      1200            /* 20 minutes; the rest is cut off */
#define LOGO_MARGIN     (SAMPLE_RATE * 3 / 10)  /* what Startup() does before the next song */
#define FANFARE_IMF     "apogfnf1.imf"

typedef struct {
    const char *imf, *title;
    char *path;                         /* NULL: no file */
} Song;

/* The titles of the album "music from Major Stryker" by Bobby Prince. */
static Song songs[] = {
    { "rockit.imf",   "Rock-it In Space", NULL },
    { "cruising.imf", "Cruising With Stryker", NULL },
    { "strykrs.imf",  "Major Stryker", NULL },
    { "dizzy.imf",    "Soaring To Dizzying Heights", NULL },
    { "spaceway.imf", "Funky, Funky Spaceway", NULL },
    { "wrong.imf",    "Something's Wrong", NULL },
    { "tomsome.imf",  "Tom Is a Handsome Guy", NULL },
    { "wierd.imf",    "Weird", NULL },
    { "shooting.imf", "Shooting Star", NULL },
    { "torpedo.imf",  "Torpedo", NULL },
    { "so_sad.imf",   "So Sad, You're Dead!", NULL },
    { "kiss.imf",     "Kiss My Contrail", NULL },
    { "dodging.imf",  "Dodging the Meteors", NULL },
    { "score!.imf",   "High Flyer", NULL },
    { "seg3.imf",     "Segueway", NULL },
    { "pressure.imf", "Pressure's On", NULL },
    { "supersnc.imf", "Super Sonic", NULL },
    { "suprnova.imf", "Super Nova", NULL },
    { "riding.imf",   "Riding the Light Waves", NULL },
    { "lightyrs.imf", "Light Years Per Hour", NULL },
};

/* --metal, by Andrew Hulshult */
static Song metalSongs[] = {
    { "rockit.imf",   "Major Stryker Medley", NULL },
    { FANFARE_IMF,    "Apogee Fanfare", NULL },
};

/* Decoded sound. The thread adds to the end, under disable(). */
typedef struct {
    const char *path;
    Sint16 *chunks[MAX_CHUNKS];
    int frames;
    int isDone;
} Sound;

static enum { SOURCE_NONE, SOURCE_FILES, SOURCE_SOLOIST } source = SOURCE_NONE;
static int isMetal = 0, isJukebox = 0, isFanfare = 0;   /* only for the game's thread */

/* Under disable(): SoundMix() runs on the audio thread. */
static Sound *playing = NULL;           /* NULL while the thread loads the song */
static int    position = 0;
static int    isActive = 0, isPaused = 0;
static int    isLooped = 0;             /* played to the end at least once */

/* The thread */
static SDL_Thread    *thread = NULL;
static SDL_Mutex     *lock = NULL;
static SDL_Condition *changed = NULL;
static const char    *wantedPath = NULL;        /* under `lock` */
static SDL_AtomicInt request;                   /* counts songs; a new one stops the decoder */
static SDL_AtomicInt isQuitting;
static Sound         *loaded = NULL;            /* only for the thread */

/*
 * Finding the files
 */

/* Keep only a-z and 0-9: file names lack some characters, and capitals vary. `origin`,
   if not NULL, gets where each character came from. Returns the length. */
static size_t MakeKey(char *key, const char **origin, size_t size, const char *text, const char *end)
{
    size_t length = 0;

    for (; text < end && length < size - 1; text++) {
        if (!SDL_isalnum((unsigned char)*text)) continue;
        if (origin != NULL) origin[length] = text;
        key[length++] = SDL_tolower((unsigned char)*text);
    }
    key[length] = '\0';
    return length;
}

/* May a title start at `start`? Yes in "01 Super Nova" and "Artist - Super Nova", but not
   in "Champagne Supernova". */
static int IsTitleStart(const char *base, const char *start)
{
    while (start > base && start[-1] == ' ') start--;
    return start == base || !(SDL_isalpha((unsigned char)start[-1]) || (start[-1] & 0x80));
}

/* Match the end of the name, so that "01 Rock-it In Space.m4a" and "Bobby Prince -
   Rock-it In Space.mp3" both work. The longest title wins. */
static void AddFile(const char *dir, const char *name)
{
    static const char *const types[] = { ".m4a", ".mp3", ".flac", ".ogg", ".opus", ".wav" };
    const char *base = name, *dot = SDL_strrchr(name, '.'), *p;
    char key[256];
    const char *origin[256];            /* where each character of `key` came from */
    size_t length, bestLength = 0, i;
    int isAudio = 0;
    Song *best = NULL;

    for (i = 0; dot != NULL && i < SDL_arraysize(types); i++) isAudio |= SDL_strcasecmp(dot, types[i]) == 0;
    if (!isAudio) return;
    for (p = name; *p; p++) if (*p == '/' || *p == '\\') base = p + 1;
    if (base[0] == '.') return;                 /* macOS's "._" files */
    length = MakeKey(key, origin, sizeof(key), base, dot);

    for (i = 0; i < SDL_arraysize(songs) + SDL_arraysize(metalSongs); i++) {
        Song *song = i < SDL_arraysize(songs) ? &songs[i] : &metalSongs[i - SDL_arraysize(songs)];
        char title[64];
        size_t titleLength = MakeKey(title, NULL, sizeof(title), song->title, song->title + SDL_strlen(song->title));

        if (titleLength > bestLength && titleLength <= length &&
            SDL_strcmp(key + length - titleLength, title) == 0 &&
            IsTitleStart(base, origin[length - titleLength])) {
            best = song;
            bestLength = titleLength;
        }
    }
    if (best != NULL && best->path == NULL) SDL_asprintf(&best->path, "%s/%s", dir, name);
}

static int CountFiles(const Song *list, int count)
{
    int i, found = 0;

    for (i = 0; i < count; i++) {
        if (list[i].path != NULL) found++;
        else fprintf(stderr, "music: no file for \"%s\"\n", list[i].title);
    }
    return found;
}

/*
 * The thread
 */

static void FreeSound(Sound *sound)
{
    int i;

    if (sound == NULL) return;
    for (i = 0; i < MAX_CHUNKS; i++) SDL_free(sound->chunks[i]);
    SDL_free(sound);
}

static int IsStale(int number)
{
    return SDL_GetAtomicInt(&request) != number || SDL_GetAtomicInt(&isQuitting);
}

/* Append stereo frames. Returns false when the sound is full. */
static int AddFrames(Sound *sound, const Sint16 *data, int count)
{
    while (count > 0) {
        int chunk = sound->frames / CHUNK_FRAMES, offset = sound->frames % CHUNK_FRAMES;
        int part = SDL_min(count, CHUNK_FRAMES - offset);

        if (chunk >= MAX_CHUNKS) return 0;
        if (sound->chunks[chunk] == NULL &&
            (sound->chunks[chunk] = SDL_malloc(CHUNK_FRAMES * 4)) == NULL) return 0;
        SDL_memcpy(sound->chunks[chunk] + offset * 2, data, part * 4);
        disable();
        sound->frames += part;
        enable();
        data += part * 2;
        count -= part;
    }
    return 1;
}

static void DecodeWithFfmpeg(Sound *sound, int number)
{
    char *input;
    const char *args[] = {
        "ffmpeg", "-nostdin", "-v", "error", "-i", NULL, "-map", "0:a:0",
        "-f", "s16le", "-ac", "2", "-ar", "49716", "-", NULL
    };
    SDL_PropertiesID props;
    SDL_Process *process;
    SDL_IOStream *io;
    Sint16 buffer[8192];
    size_t rest = 0;                    /* bytes of an incomplete frame */

    /* "file:", so that no part of the name is taken for a protocol */
    if (SDL_asprintf(&input, "file:%s", sound->path) < 0) return;
    args[5] = input;
    props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
    SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
#ifdef _WIN32
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);    /* no console window */
#endif
    process = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    SDL_free(input);
    if (process == NULL) {
        fprintf(stderr, "music: cannot run ffmpeg: %s\n", SDL_GetError());
        return;
    }
    io = SDL_GetProcessOutput(process);
    while (!IsStale(number)) {
        size_t got = SDL_ReadIO(io, (char *)buffer + rest, sizeof(buffer) - rest);

        if (got > 0) {
            got += rest;
            rest = got % 4;
            if (!AddFrames(sound, buffer, got / 4)) break;
            SDL_memmove(buffer, (char *)buffer + got - rest, rest);
        } else if (SDL_GetIOStatus(io) == SDL_IO_STATUS_NOT_READY) {
            SDL_Delay(2);
        } else {
            break;
        }
    }
    SDL_KillProcess(process, true);     /* does nothing if it has finished */
    SDL_WaitProcess(process, true, NULL);
    SDL_DestroyProcess(process);
}

#ifdef _WIN32
/* mfdecode.c. `add` gets 16-bit samples, and returns false to stop. */
int MediaFoundationDecode(const char *path,
    int (*add)(void *user, const void *data, int size, int channels, int rate), void *user);

typedef struct {
    Sound *sound;
    int number;
    SDL_AudioStream *stream;
} Converter;

static int AddConverted(void *user, const void *data, int size, int channels, int rate)
{
    Converter *converter = user;
    Sint16 buffer[8192];
    int got;

    if (converter->stream == NULL) {
        SDL_AudioSpec from = { SDL_AUDIO_S16, channels, rate }, to = { SDL_AUDIO_S16, 2, SAMPLE_RATE };

        converter->stream = SDL_CreateAudioStream(&from, &to);
        if (converter->stream == NULL) return 0;
    }
    if (data != NULL) SDL_PutAudioStreamData(converter->stream, data, size);
    else SDL_FlushAudioStream(converter->stream);
    while ((got = SDL_GetAudioStreamData(converter->stream, buffer, sizeof(buffer))) > 0) {
        if (!AddFrames(converter->sound, buffer, got / 4)) return 0;
    }
    return !IsStale(converter->number);
}
#endif

static void Decode(Sound *sound, int number)
{
#ifdef _WIN32
    Converter converter = { sound, number, NULL };
    int isDecoded = MediaFoundationDecode(sound->path, AddConverted, &converter);

    if (converter.stream != NULL) SDL_DestroyAudioStream(converter.stream);
    if (isDecoded || sound->frames > 0) return;
#endif
    DecodeWithFfmpeg(sound, number);
}

static int SDLCALL DecoderThread(void *userdata)
{
    int done = 0;

    (void)userdata;
    for (;;) {
        const char *path;
        Sound *sound;
        int number, isNew = 0;

        SDL_LockMutex(lock);
        while (SDL_GetAtomicInt(&request) == done && !SDL_GetAtomicInt(&isQuitting)) SDL_WaitCondition(changed, lock);
        number = done = SDL_GetAtomicInt(&request);
        path = wantedPath;
        SDL_UnlockMutex(lock);
        if (SDL_GetAtomicInt(&isQuitting)) break;
        if (path == NULL) continue;

        /* Many songs start again right after they stop. */
        if (loaded == NULL || loaded->path != path || !loaded->isDone) {
            FreeSound(loaded);          /* `playing` is NULL since the request */
            loaded = SDL_calloc(1, sizeof(Sound));
            if (loaded == NULL) continue;
            loaded->path = path;
            isNew = 1;
        }
        sound = loaded;
        disable();
        if (!IsStale(number)) {
            playing = sound;
            if (!isNew && sound->frames == 0) isActive = 0;     /* it failed before */
        }
        enable();
        if (!isNew) continue;

        Decode(sound, number);
        if (IsStale(number)) continue;
        if (sound->frames == 0) fprintf(stderr, "music: cannot play %s, using the AdLib music\n", path);
        disable();
        sound->isDone = 1;
        if (sound->frames == 0 && playing == sound) isActive = 0;
        enable();
    }
    FreeSound(loaded);
    loaded = NULL;
    return 0;
}

/*
 * The audio thread
 */

/* Add the recording to one stereo sample. */
void RecordingMix(int *left, int *right, int volume)
{
    const Sint16 *frame;

    if (!isActive || isPaused || playing == NULL) return;
    if (position >= playing->frames) {
        if (!playing->isDone || playing->frames == 0) return;   /* the decoder is late */
        position = 0;
        isLooped = 1;
    }
    frame = playing->chunks[position / CHUNK_FRAMES] + position % CHUNK_FRAMES * 2;
    *left += frame[0] * volume / VOLUME_MAX;
    *right += frame[1] * volume / VOLUME_MAX;
    position++;
}

int RecordingIsMuting(void)
{
    if (source == SOURCE_SOLOIST) return SoloistIsMuting();
    return isActive;
}

/*
 * Called by the game
 */

static const char *FindPath(const char *imfName)
{
    size_t i;

    for (i = 0; isMetal && !isJukebox && i < SDL_arraysize(metalSongs); i++) {
        if (SDL_strcasecmp(imfName, metalSongs[i].imf) == 0 && metalSongs[i].path != NULL) return metalSongs[i].path;
    }
    for (i = 0; i < SDL_arraysize(songs); i++) {
        if (SDL_strcasecmp(imfName, songs[i].imf) == 0) return songs[i].path;
    }
    return NULL;
}

void RecordingPlay(const char *imfName)
{
    const char *path;

    if (source == SOURCE_SOLOIST) SoloistPlay(imfName);
    if (source != SOURCE_FILES) return;
    path = FindPath(imfName);
    isFanfare = SDL_strcasecmp(imfName, FANFARE_IMF) == 0;

    SDL_LockMutex(lock);
    disable();
    playing = NULL;
    position = 0;
    isLooped = 0;
    isPaused = 0;
    isActive = path != NULL;
    SDL_AddAtomicInt(&request, 1);
    enable();
    wantedPath = path;
    SDL_SignalCondition(changed);
    SDL_UnlockMutex(lock);
}

static void SetPaused(int value)
{
    disable();
    isPaused = value;
    enable();
}

void RecordingPause(void)
{
    if (source == SOURCE_SOLOIST) SoloistPause();
    else if (source == SOURCE_FILES) SetPaused(1);
}

void RecordingResume(void)
{
    if (source == SOURCE_SOLOIST) SoloistResume();
    else if (source == SOURCE_FILES) SetPaused(0);
}

/* The jukebox plays the song it names, also with --metal. */
void RecordingSetJukebox(int enabled)
{
    isJukebox = enabled;
    SoloistSetJukebox(enabled);
}

void RecordingSetVolume(int percent) { SoloistSetVolume(percent); }

/* Does the fanfare need more time? The recording is longer than the AdLib one. */
int RecordingIsFanfarePlaying(void)
{
    int result;

    if (source == SOURCE_SOLOIST) return SoloistIsFanfarePlaying();
    if (source != SOURCE_FILES || !isFanfare) return 0;
    disable();
    result = isActive && !isPaused && !isLooped &&
        (playing == NULL || !playing->isDone || position < playing->frames - LOGO_MARGIN);
    enable();
    return result;
}

/*
 * Startup and exit
 */

void RecordingStartSoloist(int useMetal)
{
    source = SOURCE_SOLOIST;
    SoloistStart(useMetal);
}

/* `dir` NULL: the "music" directory next to the saved games, made here so that
   it is easy to find. */
void RecordingStartFiles(const char *dir, const char *saveDir, int useMetal)
{
    char standard[1024];
    char **names;
    int count = 0, found, i;

    if (dir == NULL) {
        size_t length = SDL_strlen(saveDir);
        const char *end = length > 0 && SDL_strchr("/\\", saveDir[length - 1]) != NULL ? "" : "/";

        SDL_snprintf(standard, sizeof(standard), "%s%smusic", saveDir, end);
        SDL_CreateDirectory(standard);
        dir = standard;
    }
    names = SDL_GlobDirectory(dir, NULL, 0, &count);    /* also in subdirectories */
    for (i = 0; i < count; i++) AddFile(dir, names[i]);
    SDL_free(names);

    isMetal = useMetal;
    found = CountFiles(songs, SDL_arraysize(songs));
    if (isMetal) found += CountFiles(metalSongs, SDL_arraysize(metalSongs));
    fprintf(stderr, "music: %d songs in %s\n", found, dir);
    if (found == 0) {
        char text[1200];

        SDL_ClearError();
        SDL_snprintf(text, sizeof(text), "No songs found, using the AdLib music. Put them in\n%s", dir);
        PlatformError(text);
        return;
    }
    lock = SDL_CreateMutex();
    changed = SDL_CreateCondition();
    if (lock == NULL || changed == NULL) return;
    thread = SDL_CreateThread(DecoderThread, "recordings", NULL);
    if (thread != NULL) source = SOURCE_FILES;
}

void RecordingStop(void)
{
    if (source == SOURCE_SOLOIST) SoloistStop();
    if (source == SOURCE_FILES) {
        disable();
        isActive = 0;
        playing = NULL;
        enable();
        SDL_LockMutex(lock);
        SDL_SetAtomicInt(&isQuitting, 1);
        SDL_SignalCondition(changed);
        SDL_UnlockMutex(lock);
        SDL_WaitThread(thread, NULL);
    }
    source = SOURCE_NONE;
}
