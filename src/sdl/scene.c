/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * THE PLAYFIELD, SMOOTHER AND WIDER
 *
 * The game computes about 13 frames a second, and moves things sideways by 8 pixels
 * at a time. None of that changes here. While it draws a frame on the EGA, this file
 * writes down what it draws: a list of tiles with their positions, marked with the
 * object they belong to. From two of these lists, the playfield can be drawn again at
 * any moment in between, in more detail than the EGA's pixels, and wider than the EGA's
 * screen. The game never looks at the result.
 *
 * What is shown always lies between the last two frames, so other objects than the
 * player's ship arrive one frame late. The ship does not wait: the game has already
 * worked out where it will be in the next frame, so it moves there right away.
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
#define MAX_SLOTS   64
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
    int16 dx, dy;                       /* how far it came since the last frame */
    int16 group;
} Op;

typedef struct {
    byte kind, slot;
    word number;                        /* tells apart objects that used the same slot */
    int16 x, y;                         /* the object's position when it was marked */
    int firstOp, opCount;
    int16 step, lastStep;               /* sideways movement in this frame and the last */
    int16 sway, lastSway;               /* see EvenOut() */
} Group;

typedef struct {
    word cells[MAP_ROWS][16];
    int32 position;                     /* grows as the map moves down */
    int16 fine, anim, moved;
} Layer;

typedef struct {
    Op ops[MAX_OPS];
    Group groups[MAX_GROUPS];
    int opCount, groupCount;
    Layer layers[2];                    /* back, front */
    int16 playerX, playerY;             /* where the ship was drawn */
    int16 aheadX, aheadY;               /* its next movement */
} Frame;

static Frame frames[2];
static Frame *current = &frames[0];     /* complete, on the screen */
static Frame *next = &frames[1];        /* being recorded */
static int isRecording = 0, isSuspended = 0, hasCurrent = 0, isCut = 1;
static int recordedPage;
static word slotNumbers[SCENE_KINDS][MAX_SLOTS];
static double shownSince;               /* PlatformTicks() */
static unsigned serial = 0;             /* counts the frames shown */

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
    group->number = slotNumbers[kind][slot];
    group->x = column * 8;
    group->y = y;
    group->firstOp = next->opCount;
    if (kind == SCENE_PLAYER) {
        next->playerX = playerX * 8;
        next->playerY = playerY;
    }
}

void SceneNewObject(int kind, int slot) { slotNumbers[kind][slot]++; }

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
    layer->position = layer->fine - row / mapWidth * TILE;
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
    isCut = 1;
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
    isCut = 1;
}

/* SelectActivePage() was called: unless SceneShow() follows, it shows a message. */
void ScenePageShown(void)
{
    if (mode == MOVING) mode = HELD;
}

/*
 * Movement
 */

static int FirstColumn(const Op *op)
{
    int col, row, bit;

    if (op->kind != OP_MASKED && op->kind != OP_INTENSITY) return 0;
    for (col = 0; col < op->cols; col++) {
        int bits = 0;

        for (row = 0; row < op->rows; row++) bits |= op->src[(row * op->cols + col) * 5];
        for (bit = 0; bit < 8; bit++) if (bits & (0x80 >> bit)) return col * 8 + bit;
    }
    return 0;
}

static const Group *FindGroup(const Frame *frame, const Group *group)
{
    int i;

    for (i = 0; i < frame->groupCount; i++) {
        const Group *other = &frame->groups[i];

        if (other->kind == group->kind && other->slot == group->slot && other->number == group->number) return other;
    }
    return NULL;
}

/* Objects that fly at less than 8 pixels a frame move by 8 in every other frame. Shift
   them by 2 back and forth, and they move by 4 in every frame. */
static int EvenOut(Group *group, const Group *last)
{
    int step = group->step, before = last->step, first = last->lastStep;

    if (abs(step) == 8 && before == 0 && first == step) return step > 0 ? -2 : 2;
    if (step == 0 && abs(before) == 8 && first == 0) return before > 0 ? 2 : -2;
    return 0;
}

static void FindMovement(Frame *frame, const Frame *before)
{
    int g, i;

    for (g = 0; g < frame->groupCount; g++) {
        Group *group = &frame->groups[g];
        const Group *last = isCut || group->kind == SCENE_NOTHING ? NULL : FindGroup(before, group);
        Op *ops = &frame->ops[group->firstOp];
        int dx = 0, dy = 0, isAttached = group->kind == SCENE_PLAYER || group->kind == SCENE_SHIELD;

        if (last != NULL) {
            dx = group->x - last->x;
            dy = group->y - last->y;
        } else if (!isCut && group->opCount > 0 && (group->kind == SCENE_SHOT || group->kind == SCENE_BULLET)) {
            /* These move before they are drawn, also the first time. */
            dx = ops[0].x + FIELD_X - group->x;
            dy = ops[0].y + FIELD_Y - group->y;
        }
        if (abs(dx) > 48 || abs(dy) > 48) {
            last = NULL;
            dx = dy = 0;
        }

        for (i = 0; i < group->opCount; i++) {
            Op *op = &ops[i];

            op->dx = dx;
            op->dy = dy;
            if (last != NULL && last->opCount == group->opCount) {
                const Op *from = &before->ops[last->firstOp + i];
                int x = op->x - from->x, y = op->y - from->y;

                /* Some bullets have pictures that are half a step apart. */
                if (group->kind == SCENE_BULLET) x += FirstColumn(op) - FirstColumn(from);
                if (abs(x - dx) <= 16 && abs(y - dy) <= 12) {
                    op->dx = x;
                    op->dy = y;
                }
            }
            /* What belongs to the ship moves along with it, see DrawOp(). */
            if (isAttached) {
                op->dx -= dx;
                op->dy -= dy;
            }
        }
        if (last != NULL && !isAttached && group->opCount > 0) {
            group->step = ops[0].dx;
            group->lastStep = last->step;
            group->lastSway = last->sway;
            group->sway = EvenOut(group, last);
        }
    }

    for (i = 0; i < 2; i++) {
        Layer *layer = &frame->layers[i];
        int32 moved = layer->position - before->layers[i].position;

        /* Where the map loops, it goes on at the same speed. */
        if (moved < 0 || moved > TILE) moved = before->layers[i].moved;
        layer->moved = isCut ? 0 : moved;
    }
}

/* The game moved the ship after drawing it. Add what UpdatePlayer() will do. */
static void LookAhead(Frame *frame)
{
    int x = playerX, y = playerY;

    if (isFlyingIn == 1 && y > 144) y -= 2;
    if (powerLevel == 20 || isBossDefeated == 1) {
        if (x < 16) x++;
        else if (x > 16) x--;
        if (y > 0) y -= 6;
    }
    frame->aheadX = x * 8 - frame->playerX;
    frame->aheadY = y - frame->playerY;
    if (isCut || deathState != 0 || abs(frame->aheadX) > 48 || abs(frame->aheadY) > 48) frame->aheadX = frame->aheadY = 0;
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
    if (!hasCurrent) isCut = 1;
    FindMovement(shown, current);
    LookAhead(shown);
    next = current;
    current = shown;
    isRecording = 0;
    hasCurrent = 1;
    isCut = 0;
    mode = MOVING;
    serial++;
    shownSince = PlatformTicks();
}

/* The level is over; the last picture stays until something else is drawn. */
void SceneEnd(void)
{
    isRecording = 0;
    isCut = 1;
    hasCurrent = 0;
}

/*
 * Drawing. The canvas holds one colour number per pixel, for the playfield and `wing`
 * pixels on both sides of it, all `scale` times as large.
 */

static byte *canvas = NULL;
static size_t canvasSize = 0;
static int wing, scale, canvasW, canvasH;
static double elapsed;                  /* 0 to 1, from the last frame to this one */

/* Whole pixels of the canvas; the same rounding for everything keeps things together. */
static int ToCanvas(double position)
{
    double scaled = position * scale + 0.5;
    int whole = (int)scaled;

    return whole > scaled ? whole - 1 : whole;
}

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
        int top = ToCanvas((row - 1) * TILE + layer->fine - FIELD_Y - layer->moved * (1 - elapsed));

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

/* Where an op is at the moment `elapsed`, in pixels from the playfield's corner */
static void PlaceOp(const Frame *frame, const Op *op, double *x, double *y)
{
    const Group *group = &frame->groups[op->group];
    double left = 1 - elapsed;

    *x = op->x - op->dx * left;
    *y = op->y - op->dy * left;
    if (group->kind == SCENE_PLAYER || group->kind == SCENE_SHIELD) {
        /* elapsed is 1 when nothing moves; the ship is then where it was drawn. */
        if (elapsed < 1) {
            *x += frame->aheadX * elapsed;
            *y += frame->aheadY * elapsed;
        }
    } else if (elapsed < 1) {
        *x += group->sway * elapsed + group->lastSway * left;
    }
}

static void DrawOp(const Frame *frame, const Op *op)
{
    byte pixels[TILE * TILE];
    double x, y;
    int i;

    PlaceOp(frame, op, &x, &y);
    x += wing;

    switch (op->kind) {
    case OP_MASKED:
    case OP_INTENSITY:
        DecodeMasked(op->src, pixels, op->rows, op->cols);
        Blit(pixels, op->cols * 8, op->rows, ToCanvas(x), ToCanvas(y), 0, op->kind == OP_MASKED ? 15 : 8);
        break;
    case OP_SOLID:
        EgaDecodeTile(op->ega, pixels);
        Blit(pixels, TILE, TILE, ToCanvas(x), ToCanvas(y), 0, 15);
        break;
    case OP_GLYPH:
        for (i = 0; i < op->rows * op->cols * 8; i++) {
            pixels[i] = ((op->src[i / 8] ^ op->odd) & (0x80 >> i % 8)) ? op->color & 15 : CLEAR;
        }
        Blit(pixels, op->cols * 8, op->rows, ToCanvas(x), ToCanvas(y), 0, 15);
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
static int DrawPlayfield(double when)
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
    elapsed = when;
    if (mode == SHUTTERS) DrawShutters(shutterPhase[EgaDisplayPage()]);
    else for (i = 0; i < frame->opCount; i++) DrawOp(frame, &frame->ops[i]);
    return 1;
}

int SceneIsLevel(void) { return mode != PLAIN; }

static double Elapsed(void)
{
    double passed = (PlatformTicks() - shownSince) / (frameDelay > 0 ? frameDelay : 1);

    return passed < 0 ? 0 : passed > 1 ? 1 : passed;
}

int SceneIsMoving(void) { return mode == MOVING && hasCurrent; }

/* Draw the whole screen, 320 + 2 * wingWidth by 200 pixels, `size` times as large. */
int SceneRender(dword *out, int wingWidth, int size, int isSmooth)
{
    static byte page[320 * 200];
    dword colors[16], dark[16], *line = out;
    int width = 320 + 2 * wingWidth, x, y, i;

    wing = wingWidth;
    scale = size;
    if (!DrawPlayfield(isSmooth && SceneIsMoving() ? Elapsed() : 1)) return 0;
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

/*
 * For remaster.c: the same frame as a few pictures ("pieces") that move as a whole, all in
 * one atlas with a colour number per pixel. The atlas only changes with the game's frames;
 * the pieces' positions change with every picture.
 */

#define CELLS_X     520                 /* the sprites begin here in the atlas */
#define CELL_GAP    3
#define PIECE_MAX   160

static byte *atlas;
static int cellX, cellY, cellRow;

static void PaintAtlas(const byte *pixels, int width, int height, int left, int top, int isMirrored)
{
    int x, y;

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            atlas[(top + y) * SCENE_ATLAS_W + left + x] = pixels[y * width + (isMirrored ? width - 1 - x : x)];
        }
    }
}

/* Map layers are always as wide as the widest picture: 8 more columns on both sides. */
static void PaintLayer(const Layer *layer, int top)
{
    byte pixels[TILE * TILE];
    int row, col;

    for (row = 0; row < MAP_ROWS; row++) {
        for (col = -8; col < 24; col++) {
            word cell = layer->cells[row][MirrorColumn(col)];

            if (cell == 0) memset(pixels, CLEAR, sizeof(pixels));
            else if (cell >= 0xf0) {
                int isAnimated = animTileAttrMask & tileAttributes[(cell - 0xf0) / 32 + 0xf0];

                EgaDecodeTile(cell - 0xf0 + (isAnimated ? layer->anim : 0), pixels);
            } else {
                DecodeMasked(maskedTiles + cell * 160, pixels, TILE, 2);
            }
            PaintAtlas(pixels, TILE, TILE, (col + 8) * TILE, top + row * TILE, col != MirrorColumn(col));
        }
    }
}

static void PaintBackdrop(int top)
{
    byte pixels[TILE * TILE];
    int row, col;

    for (row = 0; row < 10; row++) {
        for (col = -8; col < 24; col++) {
            EgaDecodeTile(0x2300 + row * 0x200 + MirrorColumn(col) * 0x20, pixels);
            PaintAtlas(pixels, TILE, TILE, (col + 8) * TILE, top + row * TILE, col != MirrorColumn(col));
        }
    }
}

static int OpWidth(const Op *op) { return op->kind == OP_SOLID ? TILE : op->cols * 8; }
static int OpHeight(const Op *op) { return op->kind == OP_SOLID ? TILE : op->rows; }

static int IsSprite(const Op *op)
{
    return op->kind == OP_MASKED || op->kind == OP_INTENSITY || op->kind == OP_SOLID || op->kind == OP_GLYPH;
}

static void PaintOp(const Op *op, int left, int top)
{
    byte pixels[PIECE_MAX * TILE];
    int width = OpWidth(op), height = OpHeight(op), x, y, i;

    if (op->kind == OP_SOLID) EgaDecodeTile(op->ega, pixels);
    else if (op->kind == OP_GLYPH) {
        for (i = 0; i < width * height; i++) {
            pixels[i] = ((op->src[i / 8] ^ op->odd) & (0x80 >> i % 8)) ? op->color & 15 : CLEAR;
        }
    } else DecodeMasked(op->src, pixels, op->rows, op->cols);

    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            byte pixel = pixels[y * width + x], *dst = atlas + (top + y) * SCENE_ATLAS_W + left + x;

            if (pixel == CLEAR) continue;
            if (op->kind != OP_INTENSITY) *dst = pixel;
            else if (*dst < 16) *dst = (*dst & 7) | (pixel & 8);
            else *dst = pixel & 8 ? SCENE_LIGHTER : SCENE_DARKER;
        }
    }
}

/* Add the ops from `first` on that touch and move together as one piece. Returns how many. */
static int AddSprites(const Frame *frame, int first, ScenePiece *piece)
{
    const Op *op = &frame->ops[first];
    int left = op->x, top = op->y, right = left + OpWidth(op), bottom = top + OpHeight(op), count, i;

    for (count = 1; first + count < frame->opCount; count++) {
        const Op *other = &frame->ops[first + count];
        int l, t, r, b;

        if (!IsSprite(other) || other->group != op->group || other->dx != op->dx || other->dy != op->dy) break;
        if ((other->kind == OP_GLYPH) != (op->kind == OP_GLYPH)) break;
        if (other->x > right || other->y > bottom || other->x + OpWidth(other) < left || other->y + OpHeight(other) < top) break;
        l = other->x < left ? other->x : left;
        t = other->y < top ? other->y : top;
        r = other->x + OpWidth(other) > right ? other->x + OpWidth(other) : right;
        b = other->y + OpHeight(other) > bottom ? other->y + OpHeight(other) : bottom;
        if (r - l > PIECE_MAX || b - t > PIECE_MAX) break;
        left = l; top = t; right = r; bottom = b;
    }

    memset(piece, 0, sizeof(*piece));
    piece->w = right - left;
    piece->h = bottom - top;
    if (cellX + piece->w + CELL_GAP > SCENE_ATLAS_W) {
        cellX = CELLS_X;
        cellY += cellRow + CELL_GAP;
        cellRow = 0;
    }
    if (cellY + piece->h + CELL_GAP > SCENE_ATLAS_H) {
        piece->w = 0;                   /* no room: leave it out */
        return count;
    }
    piece->atlasX = cellX;
    piece->atlasY = cellY;
    cellX += piece->w + CELL_GAP;
    if (piece->h > cellRow) cellRow = piece->h;

    for (i = 0; i < count; i++) PaintOp(op + i, piece->atlasX + op[i].x - left, piece->atlasY + op[i].y - top);
    piece->type = op->kind == OP_GLYPH || frame->groups[op->group].kind == SCENE_NOTHING ? PIECE_TEXT : PIECE_SPRITE;
    piece->kind = frame->groups[op->group].kind;
    piece->slot = frame->groups[op->group].slot;
    piece->number = frame->groups[op->group].number;
    piece->op = first;
    piece->offsetX = left - op->x;
    piece->offsetY = top - op->y;
    return count;
}

/* What a fill of the whole playfield does to the picture */
static void AddFill(SceneView *view, const Op *op, int isBehind)
{
    /* How much light is left when these planes are cleared */
    static const float left[16] = { 1, .9f, .8f, .7f, .55f, .5f, .4f, .3f, .35f, .3f, .28f, .25f, .2f, .15f, .1f, 0 };
    int isWhite = op->even == 0xff && op->odd == 0xff;

    if (op->color == 0) return;
    if (isBehind) {
        ScenePiece *piece;

        if (op->color != 15 || view->pieceCount >= SCENE_MAX_PIECES) return;
        piece = &view->pieces[view->pieceCount++];
        memset(piece, 0, sizeof(*piece));
        piece->type = PIECE_FILL;
        piece->kind = isWhite;
        piece->w = 512;
        piece->h = FIELD_H;
        piece->x = -128;
    } else if (isWhite) {
        if (op->color == 15) view->flash = 1;
        else if (op->color == 8 && view->flash < 0.5f) view->flash = 0.5f;
    } else view->exposure *= left[op->color];
}

/* Show the EGA's picture in this box, and in those that were added before. */
static void Cover(SceneView *view, int x, int y, int w, int h)
{
    int right = x + w, bottom = y + h;

    if (view->isCovered) {
        if (view->coverX + view->coverW > right) right = view->coverX + view->coverW;
        if (view->coverY + view->coverH > bottom) bottom = view->coverY + view->coverH;
        if (view->coverX < x) x = view->coverX;
        if (view->coverY < y) y = view->coverY;
    }
    view->isCovered = 1;
    view->coverX = x; view->coverY = y;
    view->coverW = right - x; view->coverH = bottom - y;
}

/* "QUIT GAME Y/N?", "GAME OVER" and so on: text, and the band of tiles behind it. Lights and
   blur would only make it hard to read. Returns false if this op is something else. */
static int AddMessage(SceneView *view, const Frame *frame, const Op *op)
{
    int right = op->x + OpWidth(op), bottom = op->y + OpHeight(op);

    if (frame->groups[op->group].kind != SCENE_NOTHING || (op->kind != OP_GLYPH && op->kind != OP_SOLID)) return 0;
    if (!view->hasMessage) {
        view->hasMessage = 1;
        view->messageX = op->x;
        view->messageY = op->y;
        view->messageW = view->messageH = 0;
    }
    if (view->messageX + view->messageW > right) right = view->messageX + view->messageW;
    if (view->messageY + view->messageH > bottom) bottom = view->messageY + view->messageH;
    if (op->x < view->messageX) view->messageX = op->x;
    if (op->y < view->messageY) view->messageY = op->y;
    view->messageW = right - view->messageX;
    view->messageH = bottom - view->messageY;
    return 1;
}

static void FindMessage(SceneView *view);

/* Describe the frame on the screen. Returns false if it is not one of a level. */
int SceneDescribe(SceneView *view, byte *pixels, int isSmooth)
{
    static const Frame *lastFrame = NULL;
    static unsigned lastSerial = 0;
    static int lastCount = 0;
    const Frame *frame = mode == HELD && isRecording ? next : current;
    int i, n, hasFront = 0;

    if (mode == PLAIN) return 0;
    elapsed = isSmooth && SceneIsMoving() ? Elapsed() : 1;
    view->elapsed = elapsed;
    view->isMoving = mode == MOVING;
    view->isCovered = 0;
    view->isNew = 0;
    if (mode == SHUTTERS || frame->opCount == 0) {
        Cover(view, -128, 0, 512, FIELD_H);
        if (frame->opCount == 0) view->pieceCount = 0;
    }

    if (mode != SHUTTERS && (frame != lastFrame || serial != lastSerial || frame->opCount != lastCount)) {
        lastFrame = frame;
        lastSerial = serial;
        lastCount = frame->opCount;
        view->isNew = 1;
        view->pieceCount = 0;
        view->flash = 0;
        view->exposure = 1;
        view->hasCurtain = view->hasMessage = 0;
        atlas = pixels;
        cellX = CELLS_X;
        cellY = CELL_GAP;               /* also above the first row: the edge would repeat it */
        cellRow = 0;
        for (i = 0; i < SCENE_ATLAS_H; i++) memset(atlas + i * SCENE_ATLAS_W + CELLS_X - 8, CLEAR, SCENE_ATLAS_W - CELLS_X + 8);
        for (i = 0; i < frame->opCount; i++) hasFront += frame->ops[i].kind == OP_FRONT;

        for (i = 0; i < frame->opCount; i += n) {
            const Op *op = &frame->ops[i];
            ScenePiece *piece = &view->pieces[view->pieceCount];

            n = 1;
            if (op->kind == OP_FRONT) hasFront = 0;
            if (op->kind == OP_PATTERN) { AddFill(view, op, hasFront); continue; }
            if (op->kind == OP_PLANES || op->kind == OP_SHUTTERS) { view->hasCurtain = 1; continue; }
            if (view->pieceCount >= SCENE_MAX_PIECES) break;
            if (IsSprite(op) && AddMessage(view, frame, op)) continue;
            if (IsSprite(op)) {
                n = AddSprites(frame, i, piece);
                if (piece->w > 0) view->pieceCount++;
                continue;
            }
            memset(piece, 0, sizeof(*piece));
            piece->type = PIECE_LAYER;
            piece->kind = op->kind - OP_BACKDROP;
            piece->atlasY = piece->kind == SCENE_BACK ? SCENE_BACK_Y : piece->kind == SCENE_FRONT ? SCENE_FRONT_Y : SCENE_BACKDROP_Y;
            piece->w = 512;
            piece->h = piece->kind == SCENE_BACKDROP ? FIELD_H : MAP_ROWS * TILE;
            piece->x = -128;
            if (piece->kind == SCENE_BACKDROP) PaintBackdrop(piece->atlasY);
            else PaintLayer(&frame->layers[piece->kind - SCENE_BACK], piece->atlasY);
            view->pieceCount++;
        }
    }

    for (i = 0; i < view->pieceCount; i++) {
        ScenePiece *piece = &view->pieces[i];

        if (piece->type == PIECE_LAYER && piece->kind != SCENE_BACKDROP) {
            const Layer *layer = &frame->layers[piece->kind - SCENE_BACK];

            piece->y = layer->fine - FIELD_Y - TILE - layer->moved * (1 - elapsed);
            piece->moveY = layer->moved;
        } else if (piece->type == PIECE_SPRITE || piece->type == PIECE_TEXT) {
            const Op *op = &frame->ops[piece->op];
            const Group *group = &frame->groups[op->group];
            double x, y;

            PlaceOp(frame, op, &x, &y);
            piece->x = x + piece->offsetX;
            piece->y = y + piece->offsetY;
            piece->moveX = op->dx + group->sway - group->lastSway;
            piece->moveY = op->dy;
            if (group->kind == SCENE_PLAYER || group->kind == SCENE_SHIELD) {
                piece->moveX += frame->aheadX;
                piece->moveY += frame->aheadY;
            }
        }
    }
    if (view->hasMessage) Cover(view, view->messageX, view->messageY, view->messageW, view->messageH);
    if (mode == HELD) FindMessage(view);
    if (view->hasCurtain && mode == MOVING) {
        Cover(view, -128, 0, 512, FIELD_H);
    }
    return 1;
}

/* A message covers part of the playfield: find the box of what is not the level's. */
static void FindMessage(SceneView *view)
{
    static byte page[320 * 200];
    int x, y, left = FIELD_W, top = FIELD_H, right = -1, bottom = -1;
    double when = elapsed;

    wing = 0;
    scale = 1;
    if (!DrawPlayfield(1)) return;
    elapsed = when;
    EgaDecodePage(page);
    for (y = 0; y < FIELD_H; y++) {
        for (x = 0; x < FIELD_W; x++) {
            if (canvas[y * FIELD_W + x] == page[(y + FIELD_Y) * 320 + x + FIELD_X]) continue;
            if (x < left) left = x;
            if (x > right) right = x;
            if (y < top) top = y;
            bottom = y;
        }
    }
    if (right < 0) return;
    Cover(view, left, top, right + 1 - left, bottom + 1 - top);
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
    DrawPlayfield(1);
    EgaDecodePage(page);
    for (y = 0; y < FIELD_H; y++) {
        for (x = 0; x < FIELD_W; x++) {
            count += canvas[y * FIELD_W + x] != page[(y + FIELD_Y) * 320 + x + FIELD_X];
        }
    }
    return count;
}
#endif
