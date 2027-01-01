/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * The SDL half of platform.h (Linux and Windows): 16-bit types, replacements for the parts of the
 * Turbo C runtime library the game uses, and the modelled PC hardware.
 */
#ifndef PLATFORM_SDL_H
#define PLATFORM_SDL_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>         /* before the macros below, some of which it declares */
#endif

typedef int16_t  int16;
typedef int32_t  int32;
typedef uint8_t  byte;
typedef uint16_t word;
typedef uint32_t dword;

/* Memory models and calling conventions that no longer exist */
#define far
#define huge
#define pascal

#define LOAD_AX(value) ((void)(value))

/* For calls that only the SDL builds make; see platform.h */
#define SDL_ONLY(code) code

/* ---- ega.c: 256 KB planar EGA ---- */

/* An "EGA pointer" is a 16-bit offset into the A000h segment; like the real
   segment, it wraps at 64 KB. */
typedef dword EGA_PTR;
#define EGA_ADDRESS(ofs)    ((EGA_PTR)(ofs))
#define EGA_WRITE(ptr, val) EgaWrite((word)(ptr), (byte)(val))
#define EGA_READ(ptr)       EgaRead((word)(ptr))

void EgaWrite(word offset, byte value);
byte EgaRead(word offset);
void EgaWritePort(word port, word value);
/* Convert the displayed page to 320x200 XRGB8888. Returns false when nothing
   changed since the last call, unless `force`. */
int  EgaRender(dword *pixels, int force);

/* For scene.c: the displayed page and a 16x16 tile as one colour number per pixel, and
   the colours that go with the numbers */
void EgaDecodePage(byte *pixels);
void EgaDecodeTile(word src, byte *pixels);     /* `src` as for DrawSolidTile() */
void EgaGetColors(dword *colors);
int  EgaDisplayPage(void);              /* 0 or 1 */
int  EgaHasChanged(void);               /* since the last call */

/* ---- scene.c: the playfield, drawn again, and smoother ---- */

/* What a drawing belongs to. An object is a kind and a slot number. */
enum { SCENE_NOTHING, SCENE_ACTOR, SCENE_SCENERY, SCENE_TURRET, SCENE_MINI_BOSS, SCENE_CARRIER,
       SCENE_BULLET, SCENE_SHOT, SCENE_EXPLOSION, SCENE_PLAYER, SCENE_SHIELD, SCENE_KINDS };
enum { SCENE_BACKDROP, SCENE_BACK, SCENE_FRONT };
#define SCENE_MAX_SCALE 5

/* Called by the game */
void SceneBegin(void);                  /* a new frame of a level is going to be drawn */
void SceneShow(void);                   /* it is now displayed */
void SceneEnd(void);                    /* the level is over */
void SceneObject(int kind, int slot, int column, int y);    /* what is drawn next */
void SceneNewObject(int kind, int slot);    /* the slot has a new object */
void SceneObjectsDone(void);             /* that was the last object */
void SceneSuspend(void);                /* do not record what is drawn, until... */
void SceneLayer(int layer);             /* this map layer has been drawn */
void SceneHiddenSprite(const byte *src, int x, int y);
void SceneShutters(int page, int phase);
void ScenePlain(void);                  /* from now on, a screen that is not a level */

/* Called by ega.c, for everything that is drawn */
void SceneMasked(int page, const byte *src, int x, int y, int rows, int cols, int isIntensityOnly);
void SceneSolid(int page, word src, word dst, int cols);
void SceneGlyph(int page, const byte *src, int x, int y, int rows, int cols, int color, int invert);
void ScenePlanes(int page, const byte *src, int x, int y, int planeMask, int fill);
void ScenePattern(int page, int even, int odd, int planeMask);
void ScenePageShown(void);

/* Called by sdl_main.c. SceneRender() makes a picture of (320 + 2 * wingWidth) * size by
   200 * size pixels, and returns false if there is no memory for it. */
int  SceneIsLevel(void);
int  SceneIsMoving(void);
int  SceneRender(dword *out, int wingWidth, int size, int isSmooth);
int  SceneCompare(void);                /* TRACE builds: pixels that differ from the EGA's */

/* For remaster.c: SceneDescribe() paints the parts of a level's picture into an atlas, one
   colour number per pixel, and says where they are. Positions are pixels from the
   playfield's corner. The atlas and the list of pieces only change when isNew. */
#define SCENE_ATLAS_W   1024
#define SCENE_ATLAS_H   640
#define SCENE_BACK_Y    0
#define SCENE_FRONT_Y   208
#define SCENE_BACKDROP_Y 424
#define SCENE_MAX_PIECES 512
#define SCENE_LIGHTER   0x20            /* makes what is behind it lighter, or darker */
#define SCENE_DARKER    0x21
enum { PIECE_LAYER, PIECE_SPRITE, PIECE_TEXT, PIECE_FILL };

typedef struct {
    byte type, kind, slot;              /* kind: a layer, an object, or for a fill: is it white? */
    word number;                        /* differs between objects that use the same slot */
    int atlasX, atlasY, w, h;
    float x, y, moveX, moveY;           /* the movement in this frame of the game */
    int op, offsetX, offsetY;           /* for scene.c */
} ScenePiece;

typedef struct {
    ScenePiece pieces[SCENE_MAX_PIECES];
    int pieceCount, isNew, isMoving, hasCurtain;
    float flash, exposure, elapsed;
    int isCovered, coverX, coverY, coverW, coverH;  /* show the EGA's picture here */
    int hasMessage, messageX, messageY, messageW, messageH;     /* text that the game put over the level */
} SceneView;

int  SceneDescribe(SceneView *view, byte *atlas, int isSmooth);

/* ---- remaster.c: levels with a modern renderer, on the GPU ---- */
enum { GRAPHICS_1993, GRAPHICS_REMASTERED, GRAPHICS_RTX /* Ray Traced Xplosions, not NVIDIA's */, GRAPHICS_2007, GRAPHICS_CINEMATIC,
       GRAPHICS_COUNT, GRAPHICS_PLAIN = GRAPHICS_COUNT };   /* plain: for the tests */
enum { UPSCALER_DLSS /* Deep Learning Stryker Sampling, not NVIDIA's */, UPSCALER_FSR, UPSCALER_NONE, UPSCALER_COUNT };
typedef struct { int graphics, upscaler, isReducedFlashing, isSplit; } GraphicsSettings;
extern GraphicsSettings graphicsSettings;
extern const char *const graphicsNames[GRAPHICS_COUNT + 1];     /* as in --graphics */

/* ---- quicksave.c ---- */
#define SCANCODE_QUICK_SAVE 0x3f        /* F5 */
#define SCANCODE_QUICK_LOAD 0x43        /* F9 */
int  QuickKey(byte code);               /* true: the key was for a quick save or load */
void QuickAllow(int enabled);           /* while the game waits for its next frame */
void QuickUpdate(void);
void QuickReset(void);
void QuickEndMessage(void);
int  QuickSave(void);
int  QuickSaveExists(void);             /* and is good */
int  QuickLoad(void);

/* ---- sdl_main.c: window, events, timer, joystick ---- */

/* Call in every loop that waits for a key, a button or gameTickCount. It
   delivers at most one key or one timer tick, shows the screen, and sleeps
   when nothing is due. */
void PlatformIdle(void);
#ifdef TRACE
void TraceIdle(void);              /* trace.c */
#define IDLE() TraceIdle()
#else
#define IDLE() PlatformIdle()
#endif

int  PlatformStart(int argc, char **argv);
void PlatformStartVideo(void);
void PlatformQuit(void);
void PlatformError(const char *message);    /* tell the player, also without a terminal */

/* 4:3 picture, as on an EGA monitor (the default), or square pixels */
int  PlatformGetAspectCorrection(void);
void PlatformSetAspectCorrection(int enabled);
/* Fill a wide window during the levels (not the default) */
int  PlatformGetWidescreen(void);
void PlatformSetWidescreen(int enabled);
/* Move everything at the display's frame rate (the default) */
int  PlatformGetSmoothMotion(void);
void PlatformSetSmoothMotion(int enabled);
/* Graphics: use graphicsSettings as it is now, and save it. Returns false without a GPU. */
int  PlatformSetGraphics(void);
double PlatformTicks(void);             /* the time in ticks of gameTickCount, never reset */
void PlatformShowText(const byte *cells, int rows);

/* The PC's I/O ports: EGA (3C4h, 3CEh), game port (201h), PIT channel 2 and
   the speaker gate (42h, 43h, 61h), keyboard (60h). */
void outport(word port, word value);
void outportb(word port, byte value);
byte inportb(word port);

/* ---- sdl_sound.c: AdLib, Sound Blaster and PC speaker ---- */

/* The "interrupt handlers" for sound run on SDL's audio thread. disable() and
   enable() keep them out, as cli and sti did; pairs may nest. */
void disable(void);
void enable(void);

int   SoundOpen(void);                  /* false: no audio device */
void  SoundClose(void);
void  SoundSetTimerRate(word divisor);  /* PIT channel 0, in PIT clocks */
dword SoundTimerDivisor(void);
void  SoundWriteOpl(byte addr, byte data);
void  SoundWriteSpeakerPort(word port, byte value);
byte  SoundReadSpeakerPort(void);
void  SoundPlayBlock(const byte *data, dword length, byte timeValue, int codec, int hasReference);
void  SoundPlaySilence(dword length, byte timeValue);
void  SoundStopBlock(void);

/* ---- dosrtl.c: Turbo C 2.0 runtime library ---- */

/* The FILE functions accept NULL, as Turbo C's did in practice. DosFopen()
   ignores case, reads game data from the data directory, and keeps the files
   the game writes (*.ms, hs.ms?) in the save directory. */
FILE *DosFopen(const char *name, const char *mode);
int   DosFclose(FILE *fp);
size_t DosFread(void *dest, size_t size, size_t count, FILE *fp);
int   DosFgetc(FILE *fp);
int   DosFseek(FILE *fp, long offset, int whence);
int16 DosGetw(FILE *fp);
int   DosPutw(int value, FILE *fp);
int   DosFileno(FILE *fp);
int32 DosFilelength(int fd);
void *DosFarcalloc(dword count, dword size);
int16 DosRand(void);
void  DosSrand(word seed);
dword DosGetRandSeed(void);
void  DosSetRandSeed(dword seed);
char *DosUltoa(dword value, byte *text, int radix);
char *DosStrupr(char *text);
void  DosSetPaths(const char *dataDir, const char *saveDir);
int   DosReplaceSave(const char *from, const char *to);     /* rename a saved file */
int   DosFindData(const char *name);    /* is `name` in the data directory? */

#define fopen(name, mode)       DosFopen(name, mode)
#define fclose(fp)              DosFclose(fp)
#define fread(d, s, n, fp)      DosFread(d, s, n, fp)
#define fgetc(fp)               DosFgetc(fp)
#undef getc
#define getc(fp)                DosFgetc(fp)
#define fseek(fp, o, w)         DosFseek(fp, o, w)
#define getw(fp)                DosGetw(fp)
#define putw(v, fp)             DosPutw(v, fp)
#undef fileno
#define fileno(fp)              DosFileno(fp)
#define filelength(fd)          DosFilelength(fd)
#define farcalloc(n, s)         DosFarcalloc(n, s)
#define rand()                  DosRand()
#define srand(s)                DosSrand(s)
#define ultoa(v, t, r)          DosUltoa(v, t, r)
#define strupr(s)               DosStrupr(s)
#define coreleft()              400000L     /* plenty of conventional memory */
#define textmode(mode)          ((void)0)

/* A string literal that the game writes to. GCC's literals are read-only, so
   give each one its own array. `size` includes the terminator. */
#define MUTABLE_STRING(size, str) ((char[size]){str})

/* As Turbo C: the last argument first. */
#define NEW_EXPLOSION_AT_RANDOM(x, y, kind) \
    do { int16 y_ = (y); int16 x_ = (x); NewExplosion(x_, y_, kind); } while (0)

/* printf/scanf formats for dword and int16. Text files keep DOS line endings,
   so high scores and slot names move freely between the two versions; the
   widths keep a damaged file from overrunning the strings. */
#define FMT_DWORD           "%u"
#define FMT_DWORD_SP        "%u "
#define FMT_DWORD_SP2       "%lu  "
#define FMT_SCAN_SCORE      "%u"
#define FMT_SCAN_INT16      "%hd"
#define FMT_SCAN_COLOR      "%hd "
#define FMT_SCAN_TEXT       ".%43[^\n]"
#define FMT_PRINT_LINE      "%s\r\n"
#define FMT_SCAN_HS_NAME    "%12[^\r\n]"
#define FMT_SCAN_SLOT_NAME  "%20[^\r\n]"

#endif /* PLATFORM_SDL_H */
