/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * Trains DLSS, Deep Learning Stryker Sampling (not NVIDIA's): the small neural network that
 * src/sdl/shaders/upscale.comp runs to draw pixel art 4 times as large.
 *
 *   gcc -O3 -march=native -ffast-math -fopenmp -o build/train tools/train-upscaler.c -lm
 *   build/train 120 > src/sdl/upscaler.h       (seconds of training)
 *
 * It never sees the game's pictures, only random shapes in the EGA's colours: a shape is
 * drawn sharply at 4 times the size, and once with one sample per pixel, as pixel art. The
 * network looks at 5x5 pixels and says, for each of the 16 new pixels in the middle one, how
 * to mix the 3x3 pixels around it. So it can move edges and smooth out dithering, but not
 * invent colours.
 */
#include <math.h>
#include <omp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { N = 32, S = 4, SS = 4, IN = 96, H = 32, OUT = 16 * 9, BATCH = 256,
       WEIGHTS = (IN + 1) * H + (H + 1) * H + (H + 1) * OUT };

typedef struct { float native[N][N][4], big[N * S][N * S][4]; } Picture;

static const int ega[16] = {
    0x000000, 0x0000aa, 0x00aa00, 0x00aaaa, 0xaa0000, 0xaa00aa, 0xaa5500, 0xaaaaaa,
    0x555555, 0x5555ff, 0x55ff55, 0x55ffff, 0xff5555, 0xff55ff, 0xffff55, 0xffffff
};

static unsigned Rand(unsigned *s) { *s ^= *s << 13; *s ^= *s >> 17; return *s ^= *s << 5; }
static float Uniform(unsigned *s) { return (Rand(s) >> 8) / 16777216.0f; }

typedef struct { int kind, color, color2, texture; float x, y, a, b, c, s, px[6], py[6]; int n; } Shape;

static void NewShape(Shape *h, unsigned *r)
{
    float angle = Uniform(r) * 6.2832f;
    int i;

    h->kind = Rand(r) % 4;
    h->color = Rand(r) % 17;                    /* 16: transparent */
    /* Artists dither between similar colours, most of all greys. */
    h->color2 = Rand(r) % 16;
    if (Rand(r) % 2) {
        static const int ramps[16] = { 8, 9, 10, 11, 12, 13, 14, 15, 7, 1, 2, 3, 4, 5, 6, 7 };

        h->color2 = h->color < 16 ? ramps[h->color] : 8;
        if (Rand(r) % 4 == 0) { h->color = 8; h->color2 = 0; }
    }
    h->texture = Rand(r) % 7;                   /* 0, 1: dither; 2: noise; others: plain */
    h->x = Uniform(r) * N; h->y = Uniform(r) * N;
    h->a = 1 + Uniform(r) * 12; h->b = 1 + Uniform(r) * 12;
    if (Rand(r) % 3 == 0) angle = (Rand(r) % 8) * 0.785398f;
    h->c = cosf(angle); h->s = sinf(angle);
    if (h->kind == 2) h->b = 0.5f + Uniform(r) * 1.0f;      /* a line */
    if (h->kind == 3) {                                     /* a polygon */
        h->n = 3 + Rand(r) % 4;
        for (i = 0; i < h->n; i++) {
            float t = (i + Uniform(r) * 0.7f) * 6.2832f / h->n, d = h->a * (0.6f + 0.4f * Uniform(r));

            h->px[i] = h->x + cosf(t) * d; h->py[i] = h->y + sinf(t) * d;
        }
    }
}

static int IsInside(const Shape *h, float x, float y)
{
    float dx = x - h->x, dy = y - h->y, u = dx * h->c + dy * h->s, v = dy * h->c - dx * h->s;
    int i, j, in = 0;

    if (h->kind == 0) return u * u / (h->a * h->a) + v * v / (h->b * h->b) < 1;
    if (h->kind < 3) return fabsf(u) < h->a && fabsf(v) < h->b;
    for (i = 0, j = h->n - 1; i < h->n; j = i++) {
        if ((h->py[i] > y) != (h->py[j] > y) &&
            x < (h->px[j] - h->px[i]) * (y - h->py[i]) / (h->py[j] - h->py[i]) + h->px[i]) in = !in;
    }
    return in;
}

/* Dithering stands for a colour in between: `isBig` pictures have that colour instead. */
static void Sample(const Shape *shapes, int count, float x, float y, float *rgba, int isBig)
{
    int i, color = 16, other = -1, px = x, py = y;

    for (i = count - 1; i >= 0; i--) {
        const Shape *h = &shapes[i];

        if (!IsInside(h, x, y)) continue;
        color = h->color;
        if (h->texture <= 1 && color < 16) {
            if (isBig) other = h->color2;
            else if ((px + py) & 1) color = h->color2;
        }
        if (h->texture == 2 && ((px * 73 ^ py * 151 ^ px * py * 31) % 7) < 2) color = h->color2;
        break;
    }
    if (color == 16) { rgba[0] = rgba[1] = rgba[2] = rgba[3] = 0; return; }
    rgba[0] = (ega[color] >> 16) / 255.0f;
    rgba[1] = (ega[color] >> 8 & 255) / 255.0f;
    rgba[2] = (ega[color] & 255) / 255.0f;
    rgba[3] = 1;
    if (other >= 0) {
        rgba[0] = (rgba[0] + (ega[other] >> 16) / 255.0f) / 2;
        rgba[1] = (rgba[1] + (ega[other] >> 8 & 255) / 255.0f) / 2;
        rgba[2] = (rgba[2] + (ega[other] & 255) / 255.0f) / 2;
    }
}

static void NewPicture(Picture *p, unsigned *r)
{
    Shape shapes[14];
    int count = 0, wanted = 4 + Rand(r) % 9, x, y, i, j, c;

    while (count < wanted) {
        NewShape(&shapes[count++], r);
        /* Shading: the same shape again, smaller and a bit aside */
        if (shapes[count - 1].kind < 2 && Rand(r) % 2) {
            Shape *h = &shapes[count];

            *h = shapes[count - 1];
            h->a *= 0.7f; h->b *= 0.7f; h->x -= 0.8f; h->y -= 0.8f;
            h->color = Rand(r) % 16; h->texture = 9;
            count++;
        }
    }
    for (y = 0; y < N; y++) for (x = 0; x < N; x++) Sample(shapes, count, x + 0.5f, y + 0.5f, p->native[y][x], 0);
    for (y = 0; y < N * S; y++) {
        for (x = 0; x < N * S; x++) {
            float sum[4] = { 0 }, one[4];

            for (j = 0; j < SS; j++) for (i = 0; i < SS; i++) {
                Sample(shapes, count, (x + (i + 0.5f) / SS) / S, (y + (j + 0.5f) / SS) / S, one, 1);
                for (c = 0; c < 4; c++) sum[c] += one[c];
            }
            for (c = 0; c < 4; c++) p->big[y][x][c] = sum[c] / (SS * SS);
        }
    }
}

/* Returns false where all 25 pixels are equal: there is nothing to learn. */
static int Input(const Picture *p, int x, int y, float *in)
{
    int dx, dy, c, differs = 0;

    for (dy = -2; dy <= 2; dy++) for (dx = -2; dx <= 2; dx++) {
        if (dx == 0 && dy == 0) continue;
        for (c = 0; c < 4; c++) {
            float d = p->native[y + dy][x + dx][c] - p->native[y][x][c];

            *in++ = d;
            differs |= d != 0;
        }
    }
    return differs;
}

typedef struct { float in[IN], h1[H], h2[H], out[OUT]; } State;

static void Forward(const float *w, State *s)
{
    const float *w1 = w, *w2 = w1 + (IN + 1) * H, *w3 = w2 + (H + 1) * H;
    int i, j;

    for (i = 0; i < H; i++) {
        float v = w1[i * (IN + 1) + IN];
        for (j = 0; j < IN; j++) v += w1[i * (IN + 1) + j] * s->in[j];
        s->h1[i] = v > 0 ? v : 0.1f * v;
    }
    for (i = 0; i < H; i++) {
        float v = w2[i * (H + 1) + H];
        for (j = 0; j < H; j++) v += w2[i * (H + 1) + j] * s->h1[j];
        s->h2[i] = v > 0 ? v : 0.1f * v;
    }
    for (i = 0; i < 16; i++) {
        float *o = s->out + i * 9, sum = 0;
        for (j = 0; j < 9; j++) {
            const float *row = w3 + (i * 9 + j) * (H + 1);
            float v = row[H];
            int k;
            for (k = 0; k < H; k++) v += row[k] * s->h2[k];
            sum += o[j] = expf(v);
        }
        for (j = 0; j < 9; j++) o[j] /= sum;
    }
}

static void Mix(const Picture *p, int x, int y, const State *s, float result[16][4])
{
    int i, j, c;

    for (i = 0; i < 16; i++) for (c = 0; c < 4; c++) {
        float v = 0;
        for (j = 0; j < 9; j++) v += s->out[i * 9 + j] * p->native[y + j / 3 - 1][x + j % 3 - 1][c];
        result[i][c] = v;
    }
}

static float Learn(const float *w, float *g, const Picture *p, int x, int y, State *s)
{
    const float *w2 = w + (IN + 1) * H, *w3 = w2 + (H + 1) * H;
    float *g1 = g, *g2 = g + (IN + 1) * H, *g3 = g2 + (H + 1) * H;
    float result[16][4], e1[H] = { 0 }, e2[H] = { 0 }, loss = 0;
    int i, j, k, c;

    Forward(w, s);
    Mix(p, x, y, s, result);
    for (i = 0; i < 16; i++) {
        float d[9] = { 0 }, mean = 0;

        for (c = 0; c < 4; c++) {
            float e = result[i][c] - p->big[y * S + i / 4][x * S + i % 4][c];

            loss += e * e;
            for (j = 0; j < 9; j++) d[j] += 2 * e * p->native[y + j / 3 - 1][x + j % 3 - 1][c];
        }
        for (j = 0; j < 9; j++) mean += d[j] * s->out[i * 9 + j];
        for (j = 0; j < 9; j++) {
            float e = s->out[i * 9 + j] * (d[j] - mean);
            float *row = g3 + (i * 9 + j) * (H + 1);
            const float *from = w3 + (i * 9 + j) * (H + 1);

            for (k = 0; k < H; k++) { row[k] += e * s->h2[k]; e2[k] += e * from[k]; }
            row[H] += e;
        }
    }
    for (i = 0; i < H; i++) {
        float e = e2[i] * (s->h2[i] > 0 ? 1 : 0.1f);
        for (j = 0; j < H; j++) { g2[i * (H + 1) + j] += e * s->h1[j]; e1[j] += e * w2[i * (H + 1) + j]; }
        g2[i * (H + 1) + H] += e;
    }
    for (i = 0; i < H; i++) {
        float e = e1[i] * (s->h1[i] > 0 ? 1 : 0.1f);
        for (j = 0; j < IN; j++) g1[i * (IN + 1) + j] += e * s->in[j];
        g1[i * (IN + 1) + IN] += e;
    }
    return loss;
}

/* Scale2x, twice: the classic to beat */
static int Same(const float *a, const float *b) { return memcmp(a, b, 16) == 0; }

static void Scale2x(const float *in, int n, float *out)
{
    int x, y, i;

    for (y = 0; y < n; y++) for (x = 0; x < n; x++) {
#define AT(X, Y) (in + 4 * ((Y < 0 ? 0 : Y >= n ? n - 1 : Y) * n + (X < 0 ? 0 : X >= n ? n - 1 : X)))
        const float *e = AT(x, y), *b = AT(x, y - 1), *d = AT(x - 1, y), *f = AT(x + 1, y), *h = AT(x, y + 1);
        const float *r[4] = { e, e, e, e };

        if (!Same(b, h) && !Same(d, f)) {
            if (Same(d, b)) r[0] = d;
            if (Same(b, f)) r[1] = f;
            if (Same(d, h)) r[2] = d;
            if (Same(h, f)) r[3] = f;
        }
        for (i = 0; i < 4; i++) memcpy(out + 4 * ((y * 2 + i / 2) * n * 2 + x * 2 + i % 2), r[i], 16);
    }
}

static void Evaluate(const float *w)
{
    static Picture p;
    static float two[N * 2 * N * 2 * 4], four[N * 4 * N * 4 * 4];
    double near = 0, net = 0, scale = 0;
    long count = 0;
    unsigned r = 987654321;
    int n, x, y, i, c;

    for (n = 0; n < 200; n++) {
        NewPicture(&p, &r);
        Scale2x(&p.native[0][0][0], N, two);
        Scale2x(two, N * 2, four);
        for (y = 2; y < N - 2; y++) for (x = 2; x < N - 2; x++) {
            State s;
            float result[16][4];

            if (!Input(&p, x, y, s.in)) continue;
            Forward(w, &s);
            Mix(&p, x, y, &s, result);
            for (i = 0; i < 16; i++) for (c = 0; c < 4; c++) {
                int bx = x * S + i % 4, by = y * S + i / 4;
                float want = p.big[by][bx][c];

                near += pow(p.native[y][x][c] - want, 2);
                net += pow(result[i][c] - want, 2);
                scale += pow(four[4 * (by * N * 4 + bx) + c] - want, 2);
                count++;
            }
        }
    }
    fprintf(stderr, "PSNR on new pictures: nearest %.2f dB, Scale4x %.2f dB, Deep Learning Stryker Sampling %.2f dB\n",
        -10 * log10(near / count), -10 * log10(scale / count), -10 * log10(net / count));
}

int main(int argc, char **argv)
{
    static float w[WEIGHTS], m[WEIGHTS], v[WEIGHTS], g[64][WEIGHTS];
    double seconds = argc > 1 ? atof(argv[1]) : 120, start = omp_get_wtime(), average = 0;
    unsigned seed = 1234567;
    int threads = omp_get_max_threads(), step, i, t;
    static unsigned seeds[64];

    if (threads > 64) threads = 64;
    for (i = 0; i < 64; i++) seeds[i] = 7777777u * (i + 1);
    for (i = 0; i < WEIGHTS; i++) w[i] = (Uniform(&seed) - 0.5f) * (i < (IN + 1) * H ? 0.25f : 0.35f);
    for (step = 1; ; step++) {
        double done = (omp_get_wtime() - start) / seconds;
        float rate = 0.002f * (0.5f + 0.5f * cosf(3.1416f * (done > 1 ? 1 : done))) + 1e-6f, loss = 0;
        int count = 0;

        if (done >= 1) break;
        #pragma omp parallel for num_threads(threads) reduction(+:loss, count) schedule(static, 1)
        for (t = 0; t < threads; t++) {
            static _Thread_local Picture p;
            State s;
            int x, y;

            memset(g[t], 0, sizeof(g[t]));
            NewPicture(&p, &seeds[t]);
            for (y = 2; y < N - 2; y++) for (x = 2; x < N - 2; x++) {
                if (!Input(&p, x, y, s.in)) continue;
                loss += Learn(w, g[t], &p, x, y, &s);
                count++;
            }
        }
        if (count == 0) continue;
        #pragma omp parallel for num_threads(threads) private(t)
        for (i = 0; i < WEIGHTS; i++) {
            float sum = 0;

            for (t = 0; t < threads; t++) sum += g[t][i];
            sum /= count;
            m[i] = 0.9f * m[i] + 0.1f * sum;
            v[i] = 0.999f * v[i] + 0.001f * sum * sum;
            w[i] -= rate * (m[i] / (1 - powf(0.9f, step))) / (sqrtf(v[i] / (1 - powf(0.999f, step))) + 1e-8f);
        }
        average = average * 0.999 + 0.001 * loss / count;
        if (step % 5000 == 0) fprintf(stderr, "step %d, loss %.4f\n", step, average);
    }
    Evaluate(w);
    printf("/* Generated by tools/train-upscaler.c: the weights of the network in shaders/upscale.comp */\n"
        "static const float upscalerWeights[%d] = {", WEIGHTS);
    for (i = 0; i < WEIGHTS; i++) printf("%s%.5ef,", i % 10 ? " " : "\n    ", w[i]);
    printf("\n};\n");
    return 0;
}
