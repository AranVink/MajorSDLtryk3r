/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * PLATFORM SELECTION
 *
 * The same game sources build for three platforms, chosen by the compiler:
 *
 *   PLATFORM_DOS    Turbo C 2.0 / Borland C++ 3.1, 16-bit large model. Talks to
 *                   the EGA, AdLib, Sound Blaster, PC speaker, keyboard and
 *                   timer directly. Every macro below expands to the original
 *                   code, so the objects are byte-identical to Strykore's.
 *   PLATFORM_LINUX  GCC or Clang with SDL3.
 *   PLATFORM_WINDOWS  MinGW-w64 (GCC or Clang) with SDL3.
 *
 * The last two also define PLATFORM_SDL, which is what the game code tests. The
 * hardware is modelled in src/sdl/: a planar EGA, Nuked OPL3 for the AdLib music,
 * mixers for the Sound Blaster and PC speaker, and SDL events as scancodes. Only
 * src/sdl/ needs to tell Linux and Windows apart.
 *
 * An `int` was 16 bits wide in the original. The game code spells out int16 and
 * int32 instead, and never uses plain int or long.
 */
#ifndef PLATFORM_H
#define PLATFORM_H

#if defined(__MSDOS__)
#define PLATFORM_DOS
#elif defined(__linux__)
#define PLATFORM_LINUX
#define PLATFORM_SDL
#elif defined(_WIN32)
#define PLATFORM_WINDOWS
#define PLATFORM_SDL
#else
#error "Unsupported platform: build for DOS (Borland), or Linux or Windows (SDL3)."
#endif

#ifdef PLATFORM_DOS

typedef int            int16;
typedef long           int32;
typedef unsigned char  byte;
typedef unsigned int   word;
typedef unsigned long  dword;

/* EGA memory: real pointers into segment A000h */
#define EGA_PTR             byte far *
#define EGA_ADDRESS(ofs)    MK_FP(0xa000, ofs)
#define EGA_WRITE(ptr, val) *(ptr) = val
#define EGA_READ(ptr)       *(ptr)

/* The original loads a variable here and does nothing with it. */
#define LOAD_AX(value)      _AX = value

/* Wait loops spin; the timer and keyboard interrupts change what they poll. */
#ifdef TRACE
void TraceIdle(void);      /* trace.c */
#define IDLE() TraceIdle()
#else
#define IDLE()
#endif

/* A string literal that the game writes to. Turbo C's literals are writable. */
#define MUTABLE_STRING(size, str) str

/* For calls that only the SDL builds make. No semicolon after it: DOS must see
   nothing at all. */
#define SDL_ONLY(code)

/* C does not say which argument is worked out first. When both use rand(), it matters:
   Turbo C starts with the last one. */
#define NEW_EXPLOSION_AT_RANDOM(x, y, kind) NewExplosion(x, y, kind)

/* printf/scanf formats for dword and int16, and for lines of text files */
#define FMT_DWORD           "%lu"
#define FMT_DWORD_SP        "%lu "
#define FMT_DWORD_SP2       "%lu  "
#define FMT_SCAN_SCORE      "%ld"
#define FMT_SCAN_INT16      "%d"
#define FMT_SCAN_COLOR      "%d "
#define FMT_SCAN_TEXT       ".%[^\n]s"
#define FMT_PRINT_LINE      "%s\n"
#define FMT_SCAN_HS_NAME    "%[^\n]s"
#define FMT_SCAN_SLOT_NAME  "%[^\n]s"

#else

#include "sdl/platform_sdl.h"

#endif /* PLATFORM_DOS */

#endif /* PLATFORM_H */
