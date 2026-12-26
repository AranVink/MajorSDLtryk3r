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
VIDEO, PART 1

Loading tiles into EGA memory, group entry loading, and page flipping.

Included by unit1.c (module 1135); see there.
*/

/* 03ABB: load 960 planar 8x8 tiles from a group entry into EGA memory at A000:4000 */
void pascal LoadTilesToEGA(char *name, register int16 offset, int16 unused)
{
    FILE *fp = OpenGroupEntry(name, "rb");
    register int16 i;

    outport(0x3ce, 5);

    if (*name == '\0') return;

    egaMemory = EGA_ADDRESS(0);
    egaTileMem = EGA_ADDRESS(0x4000);
    unused /= 4;

    for (i = 0; i < 7680; i++) {
        outport(0x3c4, 0x0102);
        EGA_WRITE(egaTileMem + i + offset, fgetc(fp));
        outport(0x3c4, 0x0202);
        EGA_WRITE(egaTileMem + i + offset, fgetc(fp));
        outport(0x3c4, 0x0402);
        EGA_WRITE(egaTileMem + i + offset, fgetc(fp));
        outport(0x3c4, 0x0802);
        EGA_WRITE(egaTileMem + i + offset, fgetc(fp));
    }

    fclose(fp);
}

/* 03BE0: load 640 planar 8x8 tiles from a group entry into EGA memory at A000:4000 */
void pascal LoadTilesToEGA2(char *name, register int16 offset, int16 unused)
{
    FILE *fp = OpenGroupEntry(name, "rb");
    register int16 i;

    outport(0x3ce, 5);

    if (*name == '\0') return;

    egaMemory = EGA_ADDRESS(0);
    egaTileMem = EGA_ADDRESS(0x4000);
    unused /= 4;

    for (i = 0; i < 5120; i++) {
        outport(0x3c4, 0x0102);
        EGA_WRITE(egaTileMem + i + offset, fgetc(fp));
        outport(0x3c4, 0x0202);
        EGA_WRITE(egaTileMem + i + offset, fgetc(fp));
        outport(0x3c4, 0x0402);
        EGA_WRITE(egaTileMem + i + offset, fgetc(fp));
        outport(0x3c4, 0x0802);
        EGA_WRITE(egaTileMem + i + offset, fgetc(fp));
    }

    fclose(fp);
}

/* 03D05 */
void LoadGroupEntryData(char *entry_name, void *dest, word length)
{
    FILE *fp = OpenGroupEntry(entry_name, "rb");

    fread(dest, length, 1, fp);
    fclose(fp);
}

/* 03D4D: same as LoadGroupEntryData */
void LoadGroupEntryData2(char *entry_name, void *dest, word length)
{
    FILE *fp = OpenGroupEntry(entry_name, "rb");

    fread(dest, length, 1, fp);
    fclose(fp);
}

/* 03D95: show the page that was drawn, draw on the other one */
void PageFlip(void)
{
    SelectActivePage(drawPageNumber);
    SetDrawPage(!drawPageNumber);
    FillDrawPage(0, 0);
    outport(0x3ce, 5);
}

/* 03DC9: wait until the tick counter reaches delay (does not reset it) */
void WaitUntilTick(register int16 delay)
{
    while (gameTickCount < delay)
        IDLE();  /* VOID */
}

/* 03DDA */
void PageFlipAndWait(register int16 delay)
{
    PageFlip();

    while (gameTickCount < delay)
        IDLE();  /* VOID */

    DrawLogoSprites();
}
