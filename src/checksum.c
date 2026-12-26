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
FILE CHECKSUMS

Checksums of the high score and saved game files.

Included by unit3.c (module 2D41); see there.
*/

/* 1E019: byte sum of a file except its last byte */
byte ComputeFileChecksum(char *filename)
{
    dword len;
    FILE *fp;
    byte c, sum;
    register int16 i = 0;

    fp = fopen(filename, "rb");
    c = 0;
    sum = 0;
    if (fp == NULL) return 0;
    i = fileno(fp);
    len = filelength(i);
    if (len > 10000) return 0;
    i = 0;
    c = fgetc(fp);
    for (c = 0; i < len - 2; i++) {
        sum += c;
        c = fgetc(fp);
    }
    fclose(fp);
    return sum;
}

/* 1E0D0: compare the byte sum against the file's first byte */
byte VerifyFileChecksum(char *filename)
{
    dword len;
    FILE *fp;
    byte c, sum, unused, first;
    register int16 i = 0;

    fp = fopen(filename, "rb");
    c = 0;
    sum = 0;
    unused = 0;
    first = 0;
    if (fp != NULL) {
        i = fileno(fp);
        len = filelength(i);
        if (len <= 10000) {
            i = 0;
            first = fgetc(fp);
            for (; i < len - 2; i++) {
                sum += c;
                c = fgetc(fp);
            }
            fclose(fp);
            if (sum == first) return 1;
        }
    }
    return 0;
}
