/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * THE PLAYFIELD, DRAWN AGAIN
 *
 * While the game draws a frame of a level on the EGA, this file writes down what it
 * draws: a list of tiles with their positions, marked with the object they belong to.
 * From this list, the playfield can be drawn again, larger and wider than on the EGA's
 * screen. The game never looks at the result.
 *
 * The maps are only as wide as the original playfield. Beside it, the wide picture shows
 * the scenery mirrored, a bit darker, because the ship cannot fly there.
 */
#include "../stryker.h"

#define FIELD_X     16                  /* the playfield, in the EGA's picture */
#define FIELD_Y     16
#define FIELD_W     256
#define FIELD_H     160
#define PANEL_X     (FIELD_X + FIELD_W) /* the status panel begins here */
#define STATUS_Y    192                 /* the status line */
#define MAX_OPS     2048
#define MAX_GROUPS  256
#define MAP_ROWS    13                  /* one above the top row, one below the bottom */
#define TILE        16
#define CLEAR       0xff                /* a transparent pixel of a decoded tile */

enum { OP_MASKED, OP_INTENSITY, OP_SOLID, OP_GLYPH, OP_PLANES, OP_PATTERN, OP_SHUTTERS,
       OP_BACKDROP, OP_BACK, OP_FRONT };

typedef struct {
    byte kind, rows, cols, color;       /* rows of pixels, columns of 8 pixels */
    byte even, odd;                     /* OP_PLANES, OP_PATTERN: what to write */
    word ega;                           /* OP_SOLID: address of the tile */
    const byte *src;
    int16 x, y;                         /* pixels from the playfield's corner */
    int16 group;
} Op;

typedef struct {
    byte kind, slot;
    int16 x, y;                         /* the object's position when it was marked */
    int firstOp, opCount;
} Group;

typedef struct {
    word cells[MAP_ROWS][16];
    int16 fine, anim;
} Layer;

typedef struct {
    Op ops[MAX_OPS];
    Group groups[MAX_GROUPS];
    int opCount, groupCount;
    Layer layers[2];                    /* back, front */
} Frame;

static Frame frames[2];
static Frame *current = &frames[0];     /* complete, on the screen */
static Frame *next = &frames[1];        /* being recorded */
static int isRecording = 0, isSuspended = 0, hasCurrent = 0;
static int recordedPage;

static enum { PLAIN, SHUTTERS, HELD, MOVING } mode = PLAIN;
static int shutterPhase[2];

/*
 * Recording
 */

static Op *NewOp(int kind, int x, int y)
{
    Op *op;

    if (next->opCount >= MAX_OPS) return NULL;
    op = &next->ops[next->opCount++];
    memset(op, 0, sizeof(*op));
    op->kind = kind;
    op->x = x - FIELD_X;
    op->y = y - FIELD_Y;
    op->group = next->groupCount - 1;
    next->groups[op->group].opCount++;
    return op;
}

void SceneObject(int kind, int slot, int column, int y)
{
    Group *group;

    if (!isRecording || next->groupCount >= MAX_GROUPS) return;
    group = &next->groups[next->groupCount++];
    memset(group, 0, sizeof(*group));
    group->kind = kind;
    group->slot = slot;
    group->x = column * 8;
    group->y = y;
    group->firstOp = next->opCount;
}

void SceneBegin(void)
{
    isRecording = 1;
    isSuspended = 0;
    recordedPage = drawPageNumber != 0;
    next->opCount = next->groupCount = 0;
    SceneObject(SCENE_NOTHING, 0, 0, 0);
}

void SceneObjectsDone(void) { SceneObject(SCENE_NOTHING, 0, 0, 0); }

void SceneSuspend(void) { isSuspended = 1; }

static void RecordMap(Layer *layer, word column, word row, int16 fineScroll)
{
    const word *cell = (const word *)mapData + (column >> 1) + row - mapWidth;
    int r;

    for (r = 0; r < MAP_ROWS; r++) memcpy(layer->cells[r], cell + r * mapWidth, sizeof(layer->cells[r]));
    layer->fine = fineScroll / 40;
    layer->anim = animTileOffset;
}

/* The game has just drawn a map layer: record all of it, and not its tiles. */
void SceneLayer(int layer)
{
    static const byte kinds[3] = { OP_BACKDROP, OP_BACK, OP_FRONT };

    isSuspended = 0;
    if (!isRecording) return;
    if (layer == SCENE_BACK) RecordMap(&next->layers[0], backLayerColumn, backLayerRow, backFineScroll);
    if (layer == SCENE_FRONT) RecordMap(&next->layers[1], frontLayerColumn, frontLayerRow, frontFineScroll);
    NewOp(kinds[layer], 0, 0);
}

/* Is this drawn on the recorded page, and part of the playfield? The status panel is
   to the right of it. Ships may stick out a bit. */
static int IsRecorded(int page, int x, int y, int rows, int cols)
{
    int isObject;

    if (!isRecording || isSuspended || page != recordedPage) return 0;
    isObject = next->groups[next->groupCount - 1].kind != SCENE_NOTHING && cols == 2;
    if (y + rows <= FIELD_Y || y >= FIELD_Y + FIELD_H) return 0;
    if (isObject) return x >= -16 && x <= PANEL_X;
    return x + cols * 8 > FIELD_X && x < PANEL_X;
}

void SceneMasked(int page, const byte *src, int x, int y, int rows, int cols, int isIntensityOnly)
{
    Op *op;

    /* Turbo C's callers may put all of the offset in x. */
    y += x / 40;
    x %= 40;
    if (!IsRecorded(page, x * 8, y, rows, cols)) return;
    op = NewOp(isIntensityOnly ? OP_INTENSITY : OP_MASKED, x * 8, y);
    if (op == NULL) return;
    op->src = src;
    op->rows = rows;
    op->cols = cols;
}

/* A sprite that the game does not draw, because it is outside the playfield */
void SceneHiddenSprite(const byte *src, int x, int y)
{
    Op *op;

    if (!isRecording || isSuspended || x * 8 < -256 || x * 8 > 512) return;
    op = NewOp(OP_MASKED, x * 8, y);
    if (op == NULL) return;
    op->src = src;
    op->rows = TILE;
    op->cols = 2;
}

void SceneSolid(int page, word src, word dst, int cols)
{
    Op *op;

    if (!IsRecorded(page, dst % 40 * 8, dst / 40, TILE, cols)) return;
    op = NewOp(OP_SOLID, dst % 40 * 8, dst / 40);
    if (op == NULL) return;
    op->ega = src;
    op->cols = cols;
}

void SceneGlyph(int page, const byte *src, int x, int y, int rows, int cols, int color, int invert)
{
    Op *op;

    if (!IsRecorded(page, x * 8, y, rows, cols)) return;
    op = NewOp(OP_GLYPH, x * 8, y);
    if (op == NULL) return;
    op->src = src;
    op->rows = rows;
    op->cols = cols;
    op->color = color;
    op->odd = invert;
}

/* src NULL: the whole cell */
void ScenePlanes(int page, const byte *src, int x, int y, int planeMask, int fill)
{
    Op *op;

    if (!IsRecorded(page, x * 8, y, TILE, 2)) return;
    op = NewOp(OP_PLANES, x * 8, y);
    if (op == NULL) return;
    op->src = src;
    op->color = planeMask & 15;
    op->even = fill;
}

void ScenePattern(int page, int even, int odd, int planeMask)
{
    Op *op;

    if (!isRecording || page != recordedPage) return;
    op = NewOp(OP_PATTERN, FIELD_X, FIELD_Y);
    if (op == NULL) return;
    op->even = even;
    op->odd = odd;
    op->color = planeMask & 15;
}

/* The game closes the shutters on `page`; `phase` is the kind of the first tile. */
void SceneShutters(int page, int phase)
{
    page = page != 0;
    shutterPhase[page] = phase % 3;
    mode = SHUTTERS;
    if (isRecording && page == recordedPage) {
        Op *op;

        next->opCount = next->groupCount = 0;
        SceneObject(SCENE_NOTHING, 0, 0, 0);
        op = NewOp(OP_SHUTTERS, 0, 0);
        op->color = phase % 3;
    }
}

/* From here on, the screen shows something else than a level. */
void ScenePlain(void)
{
    mode = PLAIN;
}

/* SelectActivePage() was called: unless SceneShow() follows, it shows a message. */
void ScenePageShown(void)
{
    if (mode == MOVING) mode = HELD;
}

/* The game shows the page it has just finished. */
void SceneShow(void)
{
    Frame *shown = next;

    if (!isRecording) {
        /* The first frame of a level has not been drawn yet. */
        if (mode == HELD) mode = MOVING;
        return;
    }
    next = current;
    current = shown;
    isRecording = 0;
    hasCurrent = 1;
    mode = MOVING;
}

/* The level is over; the last picture stays until something else is drawn. */
void SceneEnd(void)
{
    isRecording = 0;
    hasCurrent = 0;
}

/*
 * Drawing. The canvas holds one colour number per pixel, for the playfield and `wing`
 * pixels on both sides of it, all `scale` times as large.
 */

static byte *canvas = NULL;
static size_t canvasSize = 0;
static int wing, scale, canvasW, canvasH;

static void DecodeMasked(const byte *src, byte *pixels, int rows, int cols)
{
    int row, col, bit;

    for (row = 0; row < rows; row++) {
        for (col = 0; col < cols; col++, src += 5) {
            for (bit = 7; bit >= 0; bit--) {
                *pixels++ = !((src[0] >> bit) & 1) ? CLEAR : ((src[1] >> bit) & 1) |
                    ((src[2] >> bit) & 1) << 1 | ((src[3] >> bit) & 1) << 2 | ((src[4] >> bit) & 1) << 3;
            }
        }
    }
}

/* Draw decoded pixels at a position on the canvas. Only the planes in `planes` change. */
static void Blit(const byte *pixels, int width, int height, int left, int top, int isMirrored, int planes)
{
    byte line[TILE * SCENE_MAX_SCALE];
    int right = left + width * scale, row, i, n;
    int from = left < 0 ? -left : 0, to = (right > canvasW ? canvasW : right) - left;

    if (from >= to) return;
    for (row = 0; row < height; row++, pixels += width) {
        int y = top + row * scale, isSolid = planes == 15;

        if (y + scale <= 0 || y >= canvasH) continue;
        for (i = 0; i < width; i++) {
            byte pixel = pixels[isMirrored ? width - 1 - i : i];

            if (pixel == CLEAR) isSolid = 0;
            memset(line + i * scale, pixel, scale);
        }
        for (n = 0; n < scale; n++, y++) {
            byte *dst;

            if (y < 0 || y >= canvasH) continue;
            dst = canvas + (size_t)y * canvasW + left;
            if (isSolid) memcpy(dst + from, line + from, to - from);
            else if (planes == 15) {
                for (i = from; i < to; i++) dst[i] = line[i] == CLEAR ? dst[i] : line[i];
            } else {
                for (i = from; i < to; i++) dst[i] = line[i] == CLEAR ? dst[i] : (dst[i] & ~planes) | (line[i] & planes);
            }
        }
    }
}

/* Draw a 16-pixel tile in a column of tiles; those beside the playfield are mirrored. */
static void DrawTile(const byte *pixels, int col, int top, int isMirrored)
{
    Blit(pixels, TILE, TILE, (wing + col * TILE) * scale, top, isMirrored, 15);
}

static int MirrorColumn(int col) { return col < 0 ? -1 - col : col > 15 ? 31 - col : col; }

static int WingColumns(void) { return (wing + TILE - 1) / TILE; }

static void DrawBackdrop(void)
{
    byte pixels[TILE * TILE];
    int row, col;

    for (row = 0; row < 10; row++) {
        for (col = -WingColumns(); col < 16 + WingColumns(); col++) {
            EgaDecodeTile(0x2300 + row * 0x200 + MirrorColumn(col) * 0x20, pixels);
            DrawTile(pixels, col, row * TILE * scale, col != MirrorColumn(col));
        }
    }
}

static void DrawMap(const Layer *layer)
{
    byte pixels[TILE * TILE];
    int row, col, c;

    for (row = 0; row < MAP_ROWS; row++) {
        int top = ((row - 1) * TILE + layer->fine - FIELD_Y) * scale;

        for (col = 0; col < 16; col++) {
            word cell = layer->cells[row][col];

            if (cell == 0) continue;
            if (cell >= 0xf0) {
                int isAnimated = animTileAttrMask & tileAttributes[(cell - 0xf0) / 32 + 0xf0];

                EgaDecodeTile(cell - 0xf0 + (isAnimated ? layer->anim : 0), pixels);
            } else {
                DecodeMasked(maskedTiles + cell * 160, pixels, TILE, 2);
            }
            DrawTile(pixels, col, top, 0);
            c = -1 - col;
            if (c >= -WingColumns()) DrawTile(pixels, c, top, 1);
            c = 31 - col;
            if (c < 16 + WingColumns()) DrawTile(pixels, c, top, 1);
        }
    }
}

static void DrawShutters(int phase)
{
    byte tiles[3][TILE * TILE];
    int row, col;

    for (col = 0; col < 3; col++) EgaDecodeTile(0x4ea0 + col * 32, tiles[col]);
    for (row = 0; row < 10; row++) {
        for (col = -WingColumns(); col < 16 + WingColumns(); col++) {
            DrawTile(tiles[(phase + row * 16 + col + 300) % 3], col, row * TILE * scale, 0);
        }
    }
}

static void DrawPattern(const Op *op)
{
    int x, y;

    if (op->color == 0) return;
    for (y = 0; y < canvasH; y++) {
        byte bits = (y / scale & 1) ? op->odd : op->even;
        byte *dst = canvas + (size_t)y * canvasW;

        /* The pattern starts at the playfield's left edge. */
        for (x = 0; x < canvasW; x++) {
            int column = (x / scale - wing) & 7;

            dst[x] = (dst[x] & ~op->color) | ((bits & (0x80 >> column)) ? op->color : 0);
        }
    }
}

/* The curtains: what is at the playfield's edge goes on beside it. */
static void DrawPlanes(const Op *op)
{
    byte pixels[TILE * TILE];
    int i, x, step = op->x <= 0 ? -TILE : op->x >= FIELD_W - TILE ? TILE : 0;

    for (i = 0; i < TILE * TILE; i++) {
        int isSet = op->src == NULL || (op->src[i / 8] & (0x80 >> i % 8));

        pixels[i] = !isSet ? CLEAR : op->even ? 15 : 0;
    }
    for (x = op->x; x > -wing - TILE && x < FIELD_W + wing; x += step) {
        Blit(pixels, TILE, TILE, (wing + x) * scale, op->y * scale, 0, op->color);
        if (step == 0) break;
    }
}

static void DrawOp(const Frame *frame, const Op *op)
{
    byte pixels[TILE * TILE];
    int x = (wing + op->x) * scale, y = op->y * scale, i;

    switch (op->kind) {
    case OP_MASKED:
    case OP_INTENSITY:
        DecodeMasked(op->src, pixels, op->rows, op->cols);
        Blit(pixels, op->cols * 8, op->rows, x, y, 0, op->kind == OP_MASKED ? 15 : 8);
        break;
    case OP_SOLID:
        EgaDecodeTile(op->ega, pixels);
        Blit(pixels, TILE, TILE, x, y, 0, 15);
        break;
    case OP_GLYPH:
        for (i = 0; i < op->rows * op->cols * 8; i++) {
            pixels[i] = ((op->src[i / 8] ^ op->odd) & (0x80 >> i % 8)) ? op->color & 15 : CLEAR;
        }
        Blit(pixels, op->cols * 8, op->rows, x, y, 0, 15);
        break;
    case OP_PLANES: DrawPlanes(op); break;
    case OP_PATTERN: DrawPattern(op); break;
    case OP_SHUTTERS: DrawShutters(op->color); break;
    case OP_BACKDROP: DrawBackdrop(); break;
    case OP_BACK: DrawMap(&frame->layers[0]); break;
    case OP_FRONT: DrawMap(&frame->layers[1]); break;
    }
}

/* Returns false if there is no memory. */
static int DrawPlayfield(void)
{
    const Frame *frame = mode == HELD && isRecording ? next : current;
    size_t size;
    int i;

    canvasW = (FIELD_W + 2 * wing) * scale;
    canvasH = FIELD_H * scale;
    size = (size_t)canvasW * canvasH;
    if (size > canvasSize) {
        free(canvas);
        canvas = malloc(size);
        canvasSize = canvas != NULL ? size : 0;
        if (canvas == NULL) return 0;
    }
    memset(canvas, 0, size);
    if (mode == SHUTTERS) DrawShutters(shutterPhase[EgaDisplayPage()]);
    else for (i = 0; i < frame->opCount; i++) DrawOp(frame, &frame->ops[i]);
    return 1;
}

int SceneIsLevel(void) { return mode != PLAIN; }

/* Draw the whole screen, 320 + 2 * wingWidth by 200 pixels, `size` times as large. */
int SceneRender(dword *out, int wingWidth, int size)
{
    static byte page[320 * 200];
    dword colors[16], dark[16], *line = out;
    int width = 320 + 2 * wingWidth, x, y, i;

    wing = wingWidth;
    scale = size;
    if (!DrawPlayfield()) return 0;
    EgaDecodePage(page);
    EgaGetColors(colors);
    for (i = 0; i < 16; i++) {
        dword c = colors[i];

        dark[i] = 0xff000000u | ((c >> 16 & 255) * 5 / 8) << 16 | ((c >> 8 & 255) * 5 / 8) << 8 | (c & 255) * 5 / 8;
    }

    for (y = 0; y < 200 * scale; y++, line += width * scale) {
        const byte *row = page + y / scale * 320;
        int isField = y / scale >= FIELD_Y && y / scale < FIELD_Y + FIELD_H;
        dword *dst = line;

        if (y % scale != 0 && !isField) {
            memcpy(line, line - width * scale, width * scale * sizeof(dword));
            continue;
        }
        for (x = 0; x < width; x++) {
            int from;

            if (isField && x >= FIELD_X && x < FIELD_X + FIELD_W + 2 * wing) {
                const byte *src = canvas + (size_t)(y - FIELD_Y * scale) * canvasW + (x - FIELD_X) * scale;
                int isInside = x >= FIELD_X + wing && x < FIELD_X + wing + FIELD_W;

                if (!isInside || mode == MOVING) {
                    /* All of this part at once: the left side, the middle or the right side */
                    const dword *palette = isInside ? colors : dark;
                    int count = isInside ? FIELD_W : wing;

                    for (i = 0; i < count * scale; i++) dst[i] = palette[src[i]];
                    dst += count * scale;
                    x += count - 1;
                    continue;
                }
            }
            if (y / scale >= STATUS_Y) from = x - wing;             /* the text stays centred */
            else if (x < FIELD_X) from = x;
            else if (x >= width - (320 - PANEL_X)) from = x - 2 * wing;
            else if (x < FIELD_X + wing) from = 2 * FIELD_X + wing - 1 - x;
            else if (x >= PANEL_X + wing) from = 2 * PANEL_X - 1 - (x - wing);
            else from = x - wing;
            for (i = 0; i < scale; i++) *dst++ = from < 0 || from >= 320 ? colors[0] : colors[row[from]];
        }
    }
    return 1;
}

#ifdef TRACE
/* How many of the playfield's pixels on the displayed page would come out differently? */
int SceneCompare(void)
{
    static byte page[320 * 200];
    int x, y, count = 0;

    if (mode != MOVING || !hasCurrent) return 0;
    wing = 0;
    scale = 1;
    DrawPlayfield();
    EgaDecodePage(page);
    for (y = 0; y < FIELD_H; y++) {
        for (x = 0; x < FIELD_W; x++) {
            count += canvas[y * FIELD_W + x] != page[(y + FIELD_Y) * 320 + x + FIELD_X];
        }
    }
    return count;
}
#endif
