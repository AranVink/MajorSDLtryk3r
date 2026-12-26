/*
 * IMPORTANT: Spotify's terms do not allow its music in games. Use this at your own risk;
 * see docs/music.md.
 *
 * MUSIC FROM SPOTIFY SOLOIST, for recordings.c
 *
 * With --soloist, Spotify's headless player plays Bobby Prince's album instead of
 * the AdLib music. The game starts Soloist as a hidden process and controls it
 * with "soloist ctl". tools/soloist.sh and tools/soloist.ps1 install and pair it.
 *
 * music.c only records what should play. A thread does the talking, because every
 * command is a process and may take a while. The IMF player keeps running all the
 * time; SoundMix() leaves the OPL out while SoloistIsMuting(). So the AdLib music
 * is there whenever Soloist is not: before it is ready, for a song that is not on
 * the album, or when a song does not start.
 *
 * nowplaying.c shows the cover and details of the song that Soloist reports.
 */
#include <SDL3/SDL.h>
#include "platform_sdl.h"

#define DEVICE_NAME     "Soloist"       /* as in the setup scripts */
#define CTL_TIMEOUT     5000            /* ms */
#define READY_POLL      2000
#define SILENCE_LIMIT   3000            /* wait this long for a song, then use the OPL */
#define PLAY_LIMIT      10000
#define PAUSE_DELAY     150             /* StartMusic() stops the old song first */

#ifdef _WIN32
#define PROGRAM         "soloist.exe"
#define SEP             "\\"
#else
#define PROGRAM         "soloist"
#define SEP             "/"
#endif

/* Matched by the titles in the game's jukebox (songTitles in unit2.c). The Apogee
   fanfare is not on the album, so the AdLib plays it, except with --metal. */
static const struct { const char *imf, *uri; } tracks[] = {
    { "rockit.imf",   "spotify:track:3EBeTJHe2kifSAqXLbkgHS" }, /* Rock-it In Space */
    { "cruising.imf", "spotify:track:32YKUwZsvGbCVBxQDWs0oP" }, /* Cruising With Stryker */
    { "strykrs.imf",  "spotify:track:1GZH8ne75EB2cnjVcMBvos" }, /* Major Stryker */
    { "dizzy.imf",    "spotify:track:3sX7fZbvLK6I0eqdvxXxy4" }, /* Soaring To Dizzying Heights */
    { "spaceway.imf", "spotify:track:4WS0hz60kNkqBV8y06k4Od" }, /* Funky, Funky Spaceway */
    { "wrong.imf",    "spotify:track:6QDtrLjtdqv99cXn576tiv" }, /* Something's Wrong */
    { "tomsome.imf",  "spotify:track:74VJMSfUYSwSPaRgzP0UQT" }, /* Tom Is A Handsome Guy */
    { "wierd.imf",    "spotify:track:1264Y1IiTEowvLvK8nvSwH" }, /* Weird */
    { "shooting.imf", "spotify:track:7kYko65n7QHlPRf7A3L9rb" }, /* Shooting Star */
    { "torpedo.imf",  "spotify:track:1g4z70J4WrLhYTKuUczNSZ" }, /* Torpedo */
    { "so_sad.imf",   "spotify:track:6kbq0SipKFYiJE8X4vCQRR" }, /* So Sad, You're Dead! */
    { "kiss.imf",     "spotify:track:0ynAwWwc24Hx4QhsFbiqqC" }, /* Kiss My Contrail */
    { "dodging.imf",  "spotify:track:5oBMrDcR6m9uG5uFE7yH0u" }, /* Dodging The Meteors */
    { "seg3.imf",     "spotify:track:5Jqs5h7XfxO8BDpvzfXbDS" }, /* Segueway */
    { "pressure.imf", "spotify:track:4KDNQ9O6Uk68ored3bwFlq" }, /* Pressure's On */
    { "score!.imf",   "spotify:track:24Yg11vzw4wHiv931Rrifp" }, /* High Flyer */
    { "supersnc.imf", "spotify:track:1vK8Ojrw9WlLutIg0kSTxk" }, /* Super Sonic */
    { "suprnova.imf", "spotify:track:670FDb2t9ILfi4dcPBOcud" }, /* Super Nova */
    { "riding.imf",   "spotify:track:6rqZClx6hXQvqBRJQsGsuU" }, /* Riding The Light Waves */
    { "lightyrs.imf", "spotify:track:2t0C8Ws57qIjEhxPg5BzHX" }, /* Light Years Per Hour */
};

/* --metal: "Major Stryker Medley" for the title and menus, and "Apogee Fanfare" for
   the logo, both by Andrew Hulshult */
#define TITLE_IMF       "rockit.imf"
#define METAL_URI       "spotify:track:0QxmKXjoezIXZTKWuRPZvI"

#define FANFARE_IMF     "apogfnf1.imf"
#define METAL_FANFARE   "spotify:track:3QODss4pt4gXkNMN6GhGdZ"
#define FANFARE_LENGTH  11167           /* ms */
#define FANFARE_MARGIN  300             /* what Startup() does before the next song */

typedef struct {
    const char *uri;                    /* NULL: leave it to the OPL */
    int start;                          /* counts songs started, also the same one again */
    int isPlaying;
} Request;

static SDL_Mutex     *lock = NULL;
static SDL_Condition *changed = NULL;
static SDL_Thread    *thread = NULL;
static SDL_Process   *daemonProcess = NULL;    /* NULL if it was already running */
static Request       wanted = { NULL, 0, 0 };   /* under `lock` */
static Uint64        songStart = 0;            /* under `lock`; 0: not heard yet */
static SDL_AtomicInt volume = { 100 };         /* percent */
static int           sentVolume = -1;          /* only for the thread */
static SDL_AtomicInt isReady, isMuting, isQuitting;

static int isMetal = 0, isJukebox = 0, isFanfare = 0;  /* only for the game's thread */

static char programPath[1024], dataPath[1024], cachePath[1024], logPath[1024], logoPath[1024];

/*
 * Called by the game
 */

static void Want(const char *uri, int isStart, int isPlaying)
{
    if (thread == NULL) return;
    SDL_LockMutex(lock);
    if (isStart) {
        wanted.uri = uri;
        wanted.start++;
        songStart = 0;
        /* Expect Soloist to start soon; the thread unmutes if it does not. */
        SDL_SetAtomicInt(&isMuting, uri != NULL && SDL_GetAtomicInt(&isReady));
        NowPlayingSet(NULL);
    }
    wanted.isPlaying = isPlaying;
    NowPlayingSetPaused(!isPlaying);
    SDL_SignalCondition(changed);
    SDL_UnlockMutex(lock);
}

void SoloistPlay(const char *imfName)
{
    const char *uri = NULL;
    size_t i;

    for (i = 0; i < SDL_arraysize(tracks); i++) {
        if (SDL_strcasecmp(imfName, tracks[i].imf) == 0) uri = tracks[i].uri;
    }
    if (isMetal && !isJukebox && SDL_strcasecmp(imfName, TITLE_IMF) == 0) uri = METAL_URI;
    isFanfare = SDL_strcasecmp(imfName, FANFARE_IMF) == 0;
    if (isMetal && isFanfare) uri = METAL_FANFARE;
    Want(uri, 1, 1);
}

/* The jukebox plays the song it names, also with --metal. */
void SoloistSetJukebox(int enabled) { isJukebox = enabled; }

void SoloistSetVolume(int percent)
{
    SDL_SetAtomicInt(&volume, percent);
    if (thread == NULL) return;
    SDL_LockMutex(lock);
    SDL_SignalCondition(changed);
    SDL_UnlockMutex(lock);
}

void SoloistPause(void)  { Want(NULL, 0, 0); }
void SoloistResume(void) { Want(NULL, 0, 1); }

/* Does the fanfare need more time? The recording is longer than the AdLib one. Not
   when the AdLib plays it: then isMuting is off, also after Soloist fails to start. */
int SoloistIsFanfarePlaying(void)
{
    int result;

    if (thread == NULL || !isFanfare || !SoloistIsMuting()) return 0;
    SDL_LockMutex(lock);
    result = songStart == 0 || SDL_GetTicks() < songStart + FANFARE_LENGTH - FANFARE_MARGIN;
    SDL_UnlockMutex(lock);
    return result;
}

int SoloistIsMuting(void) { return SDL_GetAtomicInt(&isMuting); }

/*
 * The thread
 */

static Request GetWanted(void)
{
    Request request;

    SDL_LockMutex(lock);
    request = wanted;
    SDL_UnlockMutex(lock);
    return request;
}

static const char *Ctl(const char *command, const char *argument);

static int IsSame(Request a, Request b)
{
    return a.start == b.start && a.isPlaying == b.isPlaying;
}

/* Wait until the request differs from `old`, or for `timeout` ms (-1: no limit).
   Passes on changes of the volume meanwhile. */
static Request WaitForChange(Request old, int timeout)
{
    Uint64 end = SDL_GetTicks() + (timeout < 0 ? 0 : timeout);
    Request request;

    SDL_LockMutex(lock);
    while (!SDL_GetAtomicInt(&isQuitting) && IsSame(wanted, old)) {
        int percent = SDL_GetAtomicInt(&volume);

        if (percent != sentVolume && SDL_GetAtomicInt(&isReady)) {
            char text[8];

            SDL_UnlockMutex(lock);
            SDL_snprintf(text, sizeof(text), "%d", percent);
            Ctl("volume", text);
            sentVolume = percent;
            SDL_LockMutex(lock);
        } else if (timeout < 0) {
            SDL_WaitCondition(changed, lock);
        } else {
            Uint64 now = SDL_GetTicks();

            if (now >= end) break;
            SDL_WaitConditionTimeout(changed, lock, (Sint32)(end - now));
        }
    }
    request = wanted;
    SDL_UnlockMutex(lock);
    return request;
}

/* The OPL decision belongs to the request it was made for. */
static void SetMuting(Request request, int value)
{
    SDL_LockMutex(lock);
    if (wanted.start == request.start) SDL_SetAtomicInt(&isMuting, value);
    SDL_UnlockMutex(lock);
}

/*
 * A "background" process gets no console window on Windows. SDL gives no exit
 * code for those, so success is judged by what Soloist reports afterwards.
 */
static SDL_Process *Spawn(const char *const *args, SDL_IOStream *log)
{
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_Process *process;

    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)args);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
    if (log != NULL) {
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_REDIRECT);
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_POINTER, log);
        SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
    } else {
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    }
    process = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    return process;
}

/* Run "soloist ctl COMMAND [ARGUMENT]". The output is valid until the next
   call. It has no white space, except in JSON strings. */
static const char *Ctl(const char *command, const char *argument)
{
    static char output[32768];
    const char *args[] = { programPath, "ctl", "--data-dir", dataPath, command, argument, NULL };
    Uint64 end = SDL_GetTicks() + CTL_TIMEOUT;
    SDL_Process *process = Spawn(args, NULL);
    SDL_IOStream *io;
    size_t length = 0;
    int isInString = 0, isEscaped = 0;

    output[0] = '\0';
    if (process == NULL) return output;
    io = SDL_GetProcessOutput(process);
    for (;;) {
        char buffer[1024];
        size_t got = SDL_ReadIO(io, buffer, sizeof(buffer)), i;

        for (i = 0; i < got; i++) {
            if (isEscaped) isEscaped = 0;
            else if (isInString && buffer[i] == '\\') isEscaped = 1;
            else if (buffer[i] == '"') isInString = !isInString;
            if ((isInString || !SDL_isspace((unsigned char)buffer[i])) && length < sizeof(output) - 1) {
                output[length++] = buffer[i];
            }
        }
        if (got > 0) continue;
        if (SDL_GetIOStatus(io) != SDL_IO_STATUS_NOT_READY) break;
        if (SDL_GetTicks() > end || SDL_GetAtomicInt(&isQuitting)) {
            SDL_KillProcess(process, true);
            break;
        }
        SDL_Delay(5);
    }
    output[length] = '\0';
    SDL_DestroyProcess(process);
    return output;
}

static int IsLoggedIn(void) { return SDL_strstr(Ctl("status", NULL), "loggedin:yes") != NULL; }

/*
 * Just enough JSON for "soloist ctl now --json". It has no white space here, and may
 * be cut off. A value is a pointer to its first character, or NULL if there is none.
 */

static const char *SkipString(const char *p)
{
    for (p++; *p != '\0' && *p != '"'; p++) if (*p == '\\' && p[1] != '\0') p++;
    return *p == '"' ? p + 1 : p;
}

static const char *SkipValue(const char *p)
{
    int depth = 0;

    while (*p != '\0') {
        if (depth == 0 && (*p == ',' || *p == '}' || *p == ']')) break;
        if (*p == '"') { p = SkipString(p); continue; }
        if (*p == '{' || *p == '[') depth++;
        if (*p == '}' || *p == ']') depth--;
        p++;
    }
    return p;
}

/* `path` is a list of names with a '.' between them. */
static const char *GetMember(const char *p, const char *path)
{
    while (p != NULL && *path != '\0') {
        const char *dot = SDL_strchr(path, '.');
        size_t length = dot != NULL ? (size_t)(dot - path) : SDL_strlen(path);

        if (*p != '{') return NULL;
        do {
            const char *name = ++p;     /* after '{' or ',' */

            if (*name != '"') return NULL;
            p = SkipString(name);
            if (*p != ':') return NULL;
            p++;
            if ((size_t)(p - name) == length + 3 && SDL_strncmp(name + 1, path, length) == 0) break;
            p = SkipValue(p);
        } while (*p == ',');
        if (*p == '\0' || *p == '}') return NULL;
        path += length;
        if (*path == '.') path++;
    }
    return p;
}

/* The first element of an array, or the one after `element` */
static const char *GetFirst(const char *array)
{
    return array != NULL && *array == '[' && array[1] != ']' && array[1] != '\0' ? array + 1 : NULL;
}

static const char *GetNext(const char *element)
{
    element = SkipValue(element);
    return *element == ',' ? element + 1 : NULL;
}

static Uint32 ReadHex4(const char *p)
{
    char digits[5];

    SDL_strlcpy(digits, p, sizeof(digits));
    return SDL_strtoul(digits, NULL, 16);
}

/* Append a string value to `text`. */
static void AddString(char *text, size_t size, const char *p)
{
    if (p == NULL || *p != '"') return;
    for (p++; *p != '\0' && *p != '"'; ) {
        char bytes[8] = "", *end = bytes;

        if (*p == '\\' && p[1] == 'u' && SDL_strnlen(p, 6) == 6) {
            Uint32 code = ReadHex4(p + 2);

            p += 6;
            if (code >= 0xd800 && code < 0xdc00 && p[0] == '\\' && p[1] == 'u' && SDL_strnlen(p, 6) == 6) {
                code = 0x10000 + ((code - 0xd800) << 10) + ((ReadHex4(p + 2) - 0xdc00) & 0x3ff);
                p += 6;
            }
            if (code >= 0x20) end = SDL_UCS4ToUTF8(code, bytes);
        } else if (*p == '\\' && p[1] != '\0') {
            *end++ = SDL_strchr("bfnrt", p[1]) != NULL ? ' ' : p[1];
            p += 2;
        } else {
            *end++ = *p++;
        }
        *end = '\0';
        SDL_strlcat(text, bytes, size);
    }
}

/* The web address of a "spotify:track:ID". Its page also opens the app. */
static void MakeLink(char *link, size_t size, const char *uri)
{
    static const char prefix[] = "spotify:track:";
    const char *id = uri + sizeof(prefix) - 1, *p;

    if (SDL_strncmp(uri, prefix, sizeof(prefix) - 1) != 0 || *id == '\0') return;
    for (p = id; *p != '\0'; p++) if (!SDL_isalnum((unsigned char)*p)) return;
    SDL_snprintf(link, size, "https://open.spotify.com/track/%s", id);
}

static void ReadTrackInfo(const char *state, TrackInfo *info)
{
    const char *decorations = GetMember(state, "item.decorations"), *element;
    char uri[128] = "";

    SDL_zerop(info);
    AddString(uri, sizeof(uri), GetMember(state, "item.uri"));
    MakeLink(info->link, sizeof(info->link), uri);
    AddString(info->title, sizeof(info->title), GetMember(decorations, "identity.name"));
    AddString(info->album, sizeof(info->album), GetMember(decorations, "parent.entity.decorations.identity.name"));
    element = GetFirst(GetMember(decorations, "creators"));
    for (; element != NULL; element = GetNext(element)) {
        if (info->artist[0] != '\0') SDL_strlcat(info->artist, ", ", sizeof(info->artist));
        AddString(info->artist, sizeof(info->artist), GetMember(element, "entity.decorations.identity.name"));
    }
    /* "default" is 300 pixels wide. Not every cover has every size. */
    element = GetFirst(GetMember(decorations, "visual_identity.cover"));
    for (; element != NULL; element = GetNext(element)) {
        char size[16] = "";

        AddString(size, sizeof(size), GetMember(element, "size"));
        if (info->coverUrl[0] != '\0' && SDL_strcmp(size, "default") != 0) continue;
        info->coverUrl[0] = '\0';
        AddString(info->coverUrl, sizeof(info->coverUrl), GetMember(element, "url"));
    }
}

/* Is a song playing? If so, *start is when it began, on SDL's clock. */
static int IsSounding(Uint64 *start, TrackInfo *info)
{
    const char *state = Ctl("now", "--json"), *field;
    Uint64 now = SDL_GetTicks();
    Sint64 position = 0, age = 0;
    SDL_Time clock;

    if (SDL_strstr(state, "\"status\":\"playing\"") == NULL) return 0;
    /* The position was measured at timestamp_ms, a moment ago. */
    if ((field = SDL_strstr(state, "\"position_ms\":")) != NULL) position = SDL_strtoll(field + 14, NULL, 10);
    if ((field = SDL_strstr(state, "\"timestamp_ms\":")) != NULL && SDL_GetCurrentTime(&clock)) {
        age = SDL_NS_TO_MS(clock) - SDL_strtoll(field + 15, NULL, 10);
    }
    position = SDL_clamp(position, 0, 5000) + SDL_clamp(age, 0, 5000);
    *start = now > (Uint64)position ? now - position : 1;
    ReadTrackInfo(state, info);
    return 1;
}

/* Not on the thread: SDL blocks SIGTERM on its threads, and Soloist would inherit
   that, so SoloistStop() could not stop it. */
static void StartDaemon(void)
{
    char percent[8];
    const char *args[] = {
        programPath, "--device-name", DEVICE_NAME, "--data-dir", dataPath,
        "--cache-dir", cachePath, "--ws", "127.0.0.1:0",
        "--initial-volume", percent, NULL
    };
    SDL_IOStream *log;

    SDL_snprintf(percent, sizeof(percent), "%d", SDL_GetAtomicInt(&volume));
    if (SDL_strstr(Ctl("status", NULL), "soloist:running") != NULL) return;
    log = SDL_IOFromFile(logPath, "wb");
    daemonProcess = Spawn(args, log);
    if (daemonProcess == NULL) fprintf(stderr, "soloist: %s\n", SDL_GetError());
    if (log != NULL) SDL_CloseIO(log);
}

/* Start a song from the beginning, and wait until it can be heard. Returns early
   when the game wants something else. */
static void StartSong(Request request)
{
    Uint64 start = SDL_GetTicks(), heard;
    TrackInfo info;
    int isRetried = 0;

    /* Paused first, so that "playing" below cannot mean the old song. */
    Ctl("pause", NULL);
    Ctl("play", request.uri);
    Ctl("repeat", "track");
    while (!SDL_GetAtomicInt(&isQuitting) && IsSame(GetWanted(), request)) {
        Uint64 elapsed;

        if (IsSounding(&heard, &info)) {
            SDL_LockMutex(lock);
            if (wanted.start == request.start) {
                songStart = heard;
                NowPlayingSet(&info);
            }
            SDL_UnlockMutex(lock);
            SetMuting(request, 1);
            /* Soloist may take over another device's volume when it becomes active. */
            sentVolume = -1;
            return;
        }
        elapsed = SDL_GetTicks() - start;
        if (elapsed > SILENCE_LIMIT && !isRetried) {
            SetMuting(request, 0);
            Ctl("activate", NULL);      /* another device may have taken over */
            Ctl("play", request.uri);
            Ctl("repeat", "track");
            isRetried = 1;
        }
        if (elapsed > PLAY_LIMIT) {
            fprintf(stderr, "soloist: %s does not start, using the AdLib music\n", request.uri);
            Ctl("pause", NULL);         /* not both, should it start after all */
            return;
        }
        WaitForChange(request, 100);
    }
}

static int SDLCALL SoloistThread(void *userdata)
{
    Request done = { NULL, 0, 0 };
    int isToldToPair = 0;

    (void)userdata;
    while (!SDL_GetAtomicInt(&isQuitting)) {
        Request request;

        if (!SDL_GetAtomicInt(&isReady)) {
            if (daemonProcess != NULL && SDL_WaitProcess(daemonProcess, false, NULL)) {
                fprintf(stderr, "soloist: stopped, see %s\n", logPath);
                return 0;
            }
            if (!IsLoggedIn()) {
                if (!isToldToPair && SDL_GetTicks() > 15000) {
                    fprintf(stderr, "soloist: not logged in; select \"" DEVICE_NAME "\" in the Spotify app\n");
                    isToldToPair = 1;
                }
                SDL_LockMutex(lock);
                if (!SDL_GetAtomicInt(&isQuitting)) SDL_WaitConditionTimeout(changed, lock, READY_POLL);
                SDL_UnlockMutex(lock);
                continue;
            }
            SDL_SetAtomicInt(&isReady, 1);
        }

        request = WaitForChange(done, -1);
        if (!request.isPlaying) request = WaitForChange(request, PAUSE_DELAY);
        if (SDL_GetAtomicInt(&isQuitting)) break;

        if (request.uri == NULL || !request.isPlaying) Ctl("pause", NULL);
        else if (request.start != done.start || !SoloistIsMuting()) StartSong(request);
        else if (!done.isPlaying) Ctl("play", NULL);

        /* A song that is paused before it has started must still be started. */
        if (request.isPlaying) done = request;
        else done.isPlaying = 0;
        if (!request.isPlaying) WaitForChange(request, -1);
    }
    return 0;
}

/*
 * Startup and exit
 */

/* Everything is in one directory outside the source tree: the setup scripts
   create it, and data/ holds the player's API key and login. */
void SoloistStart(int useMetal)
{
    const char *env = SDL_getenv("STRYKORE_SOLOIST_DIR");
    char *pref = SDL_GetPrefPath(NULL, "strykore");
    char base[900];

    isMetal = useMetal;

    if (env != NULL) SDL_snprintf(base, sizeof(base), "%s" SEP, env);
    else SDL_snprintf(base, sizeof(base), "%ssoloist" SEP, pref != NULL ? pref : "");
    SDL_free(pref);
    SDL_snprintf(programPath, sizeof(programPath), "%sbin" SEP PROGRAM, base);
    SDL_snprintf(dataPath, sizeof(dataPath), "%sdata", base);
    SDL_snprintf(cachePath, sizeof(cachePath), "%scache", base);
    SDL_snprintf(logPath, sizeof(logPath), "%ssoloist.log", base);
    SDL_snprintf(logoPath, sizeof(logoPath), "%sspotify-logo.png", base);

    if (!SDL_GetPathInfo(programPath, NULL)) {
        PlatformError("Spotify Soloist is not installed: run the setup script in tools. Using the AdLib music.");
        return;
    }
    StartDaemon();
    lock = SDL_CreateMutex();
    changed = SDL_CreateCondition();
    NowPlayingStart(logoPath);
    if (lock != NULL && changed != NULL) thread = SDL_CreateThread(SoloistThread, "soloist", NULL);
}

void SoloistStop(void)
{
    if (thread == NULL) {
        NowPlayingStop();
        return;
    }
    SDL_LockMutex(lock);
    SDL_SetAtomicInt(&isQuitting, 1);
    SDL_SignalCondition(changed);
    SDL_UnlockMutex(lock);
    SDL_WaitThread(thread, NULL);
    thread = NULL;
    NowPlayingStop();
    if (daemonProcess != NULL) {
        SDL_KillProcess(daemonProcess, false);
        SDL_DestroyProcess(daemonProcess);
        daemonProcess = NULL;
    } else {
        SDL_SetAtomicInt(&isQuitting, 0);       /* let this one finish */
        Ctl("pause", NULL);
    }
}
