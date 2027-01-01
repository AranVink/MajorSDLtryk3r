/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * EGA MODEL
 *
 * The parts of the EGA the game relies on in mode 0Dh (320x200, 16 colours):
 * four 64 KB bit planes behind one address space, the read latches, the map
 * mask, the bit mask, write modes 0 and 1, two display pages, and the palette.
 * On top of it are the routines of Strykore's lowlevel.asm, which draw through the same
 * registers as the originals. Each keeps the register state its original leaves
 * behind, because the C code depends on it.
 */
#include "platform_sdl.h"

#define PAGE_SIZE   0x2000
#define ROW_BYTES   40
#define TILE_BASE   0x4000      /* A400h:0000, where solid tiles live */

static byte planes[4][0x10000];
static byte latches[4];
static byte mapMask = 0x0f;     /* sequencer register 2 */
static byte bitMask = 0xff;     /* graphics controller register 8 */
static byte writeMode = 0;      /* graphics controller register 5, bits 0-1 */

static int  videoMode = 3;
static word drawPage = 0;       /* lowlevel.asm's drawPageNumber */
static word displayPage = 0;
static byte paletteRegs[16];
static int  isDirty = 1;

byte EgaRead(word offset)
{
    int p;

    for (p = 0; p < 4; p++) latches[p] = planes[p][offset];
    return latches[0];          /* read map select is always 0 */
}

void EgaWrite(word offset, byte value)
{
    int p;

    for (p = 0; p < 4; p++) {
        if (!(mapMask & (1 << p))) continue;
        if (writeMode == 1) planes[p][offset] = latches[p];
        else planes[p][offset] = (value & bitMask) | (latches[p] & ~bitMask);
    }
    isDirty = 1;
}

/* xchg es:[bx],al: load the latches, then write */
static void Exchange(word offset, byte value)
{
    EgaRead(offset);
    EgaWrite(offset, value);
}

/* movsb within EGA memory */
static void MoveByte(word dst, word src)
{
    EgaWrite(dst, EgaRead(src));
}

/* A 16-bit `out`: index in the low byte, data in the high byte. */
void EgaWritePort(word port, word value)
{
    byte index = value & 0xff, data = value >> 8;

    if (port == 0x3c4 && index == 2) mapMask = data & 0x0f;
    if (port == 0x3ce && index == 5) writeMode = data & 0x03;
    if (port == 0x3ce && index == 8) bitMask = data;
}

/* Palette registers hold rgbRGB in the EGA's 64-colour format, but in 200-line
   modes only four bits count: 0-2 are blue, green, red and 4 is intensity. */
static dword PaletteColor(byte reg)
{
    static const dword cga[16] = {
        0x000000, 0x0000aa, 0x00aa00, 0x00aaaa, 0xaa0000, 0xaa00aa, 0xaa5500, 0xaaaaaa,
        0x555555, 0x5555ff, 0x55ff55, 0x55ffff, 0xff5555, 0xff55ff, 0xffff55, 0xffffff
    };

    return 0xff000000u | cga[(reg & 7) | ((reg & 0x10) >> 1)];
}

void EgaGetColors(dword *colors)
{
    int i;

    for (i = 0; i < 16; i++) colors[i] = PaletteColor(paletteRegs[i]);
}

int EgaDisplayPage(void) { return displayPage & 1; }

int EgaHasChanged(void)
{
    int result = isDirty;

    isDirty = 0;
    return result;
}

/* `count` bytes of each plane, one colour number per pixel */
static byte *DecodeBytes(word offset, int count, byte *pixels)
{
    int i, bit;

    for (i = 0; i < count; i++, offset++) {
        for (bit = 7; bit >= 0; bit--) {
            *pixels++ = ((planes[0][offset] >> bit) & 1) | ((planes[1][offset] >> bit) & 1) << 1 |
                ((planes[2][offset] >> bit) & 1) << 2 | ((planes[3][offset] >> bit) & 1) << 3;
        }
    }
    return pixels;
}

void EgaDecodePage(byte *pixels) { DecodeBytes(displayPage * PAGE_SIZE, ROW_BYTES * 200, pixels); }

void EgaDecodeTile(word src, byte *pixels) { DecodeBytes(TILE_BASE + src, 32, pixels); }

int EgaRender(dword *pixels, int force)
{
    dword colors[16];
    int i, bit;
    word base = displayPage * PAGE_SIZE;

    if (!isDirty && !force) return 0;
    isDirty = 0;

    EgaGetColors(colors);
    for (i = 0; i < ROW_BYTES * 200; i++) {
        byte p0 = planes[0][base + i], p1 = planes[1][base + i];
        byte p2 = planes[2][base + i], p3 = planes[3][base + i];

        for (bit = 7; bit >= 0; bit--) {
            *pixels++ = colors[((p0 >> bit) & 1) | ((p1 >> bit) & 1) << 1 |
                ((p2 >> bit) & 1) << 2 | ((p3 >> bit) & 1) << 3];
        }
    }
    return 1;
}

#ifdef TRACE
/* Sum of a page's bytes per plane, for comparing with the DOS version. */
word EgaPlaneSum(int plane, word base)
{
    word sum = 0;
    int i;

    for (i = 0; i < 8000; i++) sum = sum * 3 + planes[plane][(word)(base + i)];
    return sum;
}
#endif

/*
 * lowlevel.asm. The comments there describe each routine.
 */

static int CurrentPage(void) { return (drawPage & 0xff) != 0; }

static word PageOffset(void) { return CurrentPage() ? PAGE_SIZE : 0; }

static word ScreenOffset(int16 x, int16 y)
{
    return y * ROW_BYTES + x + PageOffset();
}

static void SetMapMask(byte mask) { mapMask = mask & 0x0f; }

static void ResetMasks(void)
{
    mapMask = 0x0f;
    bitMask = 0xff;
}

void SetVideoMode(int16 mode)
{
    int i;

    (void)mode;                 /* the game only asks for 0: 320x200x16 */
    videoMode = 0x0d;
    memset(planes, 0, sizeof(planes));
    ResetMasks();
    writeMode = 0;
    displayPage = 0;
    for (i = 0; i < 16; i++) paletteRegs[i] = i < 8 ? i : i + 8;
    isDirty = 1;
    PlatformStartVideo();
}

int GetVideoMode(void) { return videoMode; }

void SetPaletteRegister(int16 reg, int16 color)
{
    paletteRegs[reg & 15] = color;
    isDirty = 1;
}

void SelectDrawPage(int16 page) { drawPage = page; }

void SelectActivePage(int16 page)
{
    displayPage = page & 7;
    isDirty = 1;
    ScenePageShown();
}

/* Copy rows first..last of a tile `cols` bytes wide, stored 2 bytes per row. */
static void CopyTile(word src, word dst, int cols, int first, int last)
{
    int row, col;

    if (first == 0 && last == 15) SceneSolid(CurrentPage(), src, dst, cols);
    src += TILE_BASE;
    dst += PageOffset();
    for (row = first; row <= last; row++) {
        for (col = 0; col < cols; col++) {
            MoveByte(dst + row * ROW_BYTES + col, src + row * 2 + col);
        }
    }
}

void DrawSolidTileLeftHalf(word src, word dst) { CopyTile(src, dst, 1, 0, 15); }
void DrawSolidTile(word src, word dst) { CopyTile(src, dst, 2, 0, 15); }

void DrawSolidTileRows(word src, word dst, int16 first, int16 last)
{
    CopyTile(src, dst, 2, first, last < first ? first : last);
}

/* One byte of a masked tile: a mask byte, then one byte per plane. */
static void DrawMaskedByte(word dst, const byte *src, int firstPlane)
{
    int p;

    bitMask = src[0];
    for (p = firstPlane; p < 4; p++) {
        SetMapMask(1 << p);
        Exchange(dst, src[1 + p]);
    }
}

static void DrawMasked(const byte *src, word dst, int rows, int cols, int firstPlane)
{
    int row, col;

    for (row = 0; row < rows; row++) {
        for (col = 0; col < cols; col++) {
            DrawMaskedByte(dst + row * ROW_BYTES + col, src, firstPlane);
            src += 5;
        }
    }
    ResetMasks();
}

void DrawMaskedTile(byte *src, int16 x, int16 y)
{
    SceneMasked(CurrentPage(), src, x, y, 16, 2, 0);
    DrawMasked(src, ScreenOffset(x, y), 16, 2, 0);
}

void DrawMaskedTileIntensityOnly(byte *src, int16 x, int16 y)
{
    SceneMasked(CurrentPage(), src, x, y, 16, 2, 1);
    DrawMasked(src, ScreenOffset(x, y), 16, 2, 3);
}

void DrawSpriteTile(byte *src, int16 x, int16 y)
{
    SceneMasked(CurrentPage(), src, x, y, 8, 1, 0);
    DrawMasked(src, ScreenOffset(x, y), 8, 1, 0);
}

/* Glyphs: 1 bit per pixel. Pixels under the (inverted) glyph are cleared in all
   planes, then set in the planes of `color`. */
static void DrawGlyphs(const byte *src, word dst, int rows, int cols, byte color, byte invert)
{
    int row, col;

    for (row = 0; row < rows; row++) {
        for (col = 0; col < cols; col++) {
            byte bits = *src++ ^ invert;
            word ofs = dst + row * ROW_BYTES + col;

            bitMask = bits;
            SetMapMask(0x0f);
            Exchange(ofs, 0);
            SetMapMask(color);
            Exchange(ofs, bits);
        }
    }
    ResetMasks();
}

void DrawGlyph(byte *src, int16 x, int16 y, int16 color)
{
    SceneGlyph(CurrentPage(), src, x, y, 8, 1, color, 0);
    DrawGlyphs(src, ScreenOffset(x, y), 8, 1, color, 0);
}

void DrawGlyphInverse(byte *src, int16 x, int16 y, int16 color)
{
    SceneGlyph(CurrentPage(), src, x, y, 8, 1, color, 0xff);
    DrawGlyphs(src, ScreenOffset(x, y), 8, 1, color, 0xff);
}

void DrawLargeGlyph(byte *src, int16 x, int16 y, int16 color)
{
    SceneGlyph(CurrentPage(), src, x, y, 16, 2, color, 0);
    DrawGlyphs(src, ScreenOffset(x, y), 16, 2, color, 0);
}

void DrawLargeGlyphInverse(byte *src, int16 x, int16 y, int16 color)
{
    SceneGlyph(CurrentPage(), src, x, y, 16, 2, color, 0xff);
    DrawGlyphs(src, ScreenOffset(x, y), 16, 2, color, 0xff);
}

void DrawLargeGlyphColors(byte *src, int16 x, int16 y, int16 planeMask, int16 fill)
{
    word dst = ScreenOffset(x, y);
    int row, col;

    ScenePlanes(CurrentPage(), src, x, y, planeMask, fill);
    for (row = 0; row < 16; row++) {
        for (col = 0; col < 2; col++) {
            bitMask = *src++;
            SetMapMask(planeMask);
            Exchange(dst + row * ROW_BYTES + col, fill);
        }
    }
    ResetMasks();
}

void FillLargeCell(int16 fill, int16 x, int16 y, int16 planeMask)
{
    word dst = ScreenOffset(x, y);
    int row, col;

    ScenePlanes(CurrentPage(), NULL, x, y, planeMask, fill);
    SetMapMask(planeMask);
    for (row = 0; row < 16; row++) {
        for (col = 0; col < 2; col++) Exchange(dst + row * ROW_BYTES + col, fill);
    }
    /* sic: leaves the map mask set */
}

void FillPlayfieldPattern(int16 even, int16 odd, int16 x, int16 y, int16 planeMask)
{
    word dst = ScreenOffset(x, y);
    int row, col;

    ScenePattern(CurrentPage(), even, odd, planeMask);
    bitMask = 0xff;
    SetMapMask(planeMask);
    for (row = 0; row < 160; row++) {
        for (col = 0; col < 32; col++) {
            EgaWrite(dst + row * ROW_BYTES + col, (row & 1) ? odd : even);
        }
    }
    ResetMasks();
}

void FillPlayfield(int16 fill, int16 x, int16 y, int16 planeMask)
{
    FillPlayfieldPattern(fill, fill, x, y, planeMask);
}
