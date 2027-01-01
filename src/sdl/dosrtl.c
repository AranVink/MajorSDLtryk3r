/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * TURBO C RUNTIME LIBRARY
 *
 * Replacements for the Turbo C 2.0 library functions the game calls that Linux
 * and Windows lack or define differently.
 */
#include "platform_sdl.h"

#undef fopen
#undef fclose
#undef fread
#undef fgetc
#undef fseek
#undef fileno

#include <ctype.h>
#include <dirent.h>
#include <limits.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

static char dataPath[PATH_MAX] = ".";
static char savePath[PATH_MAX] = ".";

void DosSetPaths(const char *dataDir, const char *saveDir)
{
    snprintf(dataPath, sizeof(dataPath), "%s", dataDir);
    snprintf(savePath, sizeof(savePath), "%s", saveDir);
}

/* Find `name` in `dir`, ignoring case. */
static int FindFile(char *result, size_t size, const char *dir, const char *name)
{
    DIR *d = opendir(dir);
    struct dirent *entry;
    int found = 0;

    if (d == NULL) return 0;
    while (!found && (entry = readdir(d)) != NULL) {
        if (strcasecmp(entry->d_name, name) == 0) {
            found = snprintf(result, size, "%s/%s", dir, entry->d_name) < (int)size;
        }
    }
    closedir(d);
    return found;
}

int DosFindData(const char *name)
{
    char path[PATH_MAX];

    return FindFile(path, sizeof(path), dataPath, name);
}

/* The files the game writes: config.ms, srn.ms, sr?.ms and hs.ms?. */
static int IsSaveFile(const char *name)
{
    const char *dot = strrchr(name, '.');

    if (dot == NULL) return 0;
    return strcasecmp(dot, ".ms") == 0 || strncasecmp(name, "hs.ms", 5) == 0;
}

FILE *DosFopen(const char *name, const char *mode)
{
    char path[PATH_MAX], binaryMode[8];
    const char *dir = IsSaveFile(name) ? savePath : dataPath;

    if (name[0] == '\0' || strpbrk(name, "/\\:") != NULL) return NULL;
    if (!FindFile(path, sizeof(path), dir, name)) {
        if (mode[0] != 'w') return NULL;
        if (snprintf(path, sizeof(path), "%s/%s", dir, name) >= (int)sizeof(path)) return NULL;
    }
    /* Game data is only ever read. */
    if (mode[0] == 'w' && dir != savePath) return NULL;
    /* Text files get their DOS line endings from the FMT_ macros, so Windows must
       not add its own. */
    snprintf(binaryMode, sizeof(binaryMode), "%s%s", mode, strchr(mode, 'b') != NULL ? "" : "b");
    return fopen(path, binaryMode);
}

int DosReplaceSave(const char *from, const char *to)
{
    char source[PATH_MAX], target[PATH_MAX];

    if (!FindFile(source, sizeof(source), savePath, from)) return 0;
    if (!FindFile(target, sizeof(target), savePath, to) &&
        snprintf(target, sizeof(target), "%s/%s", savePath, to) >= (int)sizeof(target)) return 0;
#ifdef _WIN32
    remove(target);             /* rename() does not replace files there */
#endif
    return rename(source, target) == 0;
}

int DosFclose(FILE *fp) { return fp == NULL ? EOF : fclose(fp); }

size_t DosFread(void *dest, size_t size, size_t count, FILE *fp)
{
    return fp == NULL ? 0 : fread(dest, size, count, fp);
}

int DosFgetc(FILE *fp) { return fp == NULL ? EOF : fgetc(fp); }

int DosFseek(FILE *fp, long offset, int whence)
{
    return fp == NULL ? -1 : fseek(fp, offset, whence);
}

/* Turbo C's getw() and putw() use 16-bit words. */
int16 DosGetw(FILE *fp)
{
    int lo = DosFgetc(fp), hi = DosFgetc(fp);

    if (hi == EOF) return EOF;
    return (int16)(lo | hi << 8);
}

int DosPutw(int value, FILE *fp)
{
    if (fp == NULL) return EOF;
    putc(value & 0xff, fp);
    putc((value >> 8) & 0xff, fp);
    return value;
}

int DosFileno(FILE *fp) { return fp == NULL ? -1 : fileno(fp); }

int32 DosFilelength(int fd)
{
    struct stat st;

    return fd < 0 || fstat(fd, &st) != 0 ? -1 : (int32)st.st_size;
}

/* The map code looks at cells one row outside the map, which were harmless
   reads on DOS. Surround the block with zeroes to keep them so. */
void *DosFarcalloc(dword count, dword size)
{
    const size_t margin = 4096;
    byte *block = calloc(1, (size_t)count * size + 2 * margin);

    return block == NULL ? NULL : block + margin;
}

/* The game never seeds it, so the numbers are the same in every run, and the
   demos depend on them. */
static dword randSeed = 1;

int16 DosRand(void)
{
    randSeed = randSeed * 0x015a4e35u + 1;
    return (randSeed >> 16) & 0x7fff;
}

void DosSrand(word seed) { randSeed = seed; }

/* For quick saves */
dword DosGetRandSeed(void) { return randSeed; }
void DosSetRandSeed(dword seed) { randSeed = seed; }

char *DosUltoa(dword value, byte *text, int radix)
{
    char digits[33];
    int n = 0;
    char *out = (char *)text;

    do {
        digits[n++] = "0123456789abcdefghijklmnopqrstuvwxyz"[value % radix];
        value /= radix;
    } while (value != 0);
    while (n > 0) *out++ = digits[--n];
    *out = '\0';
    return (char *)text;
}

char *DosStrupr(char *text)
{
    char *p;

    for (p = text; *p != '\0'; p++) *p = toupper((unsigned char)*p);
    return text;
}
