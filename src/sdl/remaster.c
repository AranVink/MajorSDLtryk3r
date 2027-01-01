/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * MAJOR STRYKER REMASTERED: RTX (RAY TRACED XPLOSIONS, NOT NVIDIA'S) ULTRA
 *
 * Draws levels with SDL's GPU API: bloom, lights, bump mapping, motion blur, ray tracing and
 * every lens defect there is. scene.c says what is where (SceneDescribe()); the game knows
 * nothing about it, and this file never changes the game's state or calls its rand().
 *
 * With every frame of the game:
 *   atlas       colour numbers, from scene.c
 *   upscale     the atlas in colour, 4 times as large, by a neural network:
 *               DLSS, Deep Learning Stryker Sampling (not NVIDIA's)
 *   material    bump maps, made from the same pixels
 * With every picture:
 *   sprites     colours, normals and glow of the whole playfield; motion blur
 *   shadows, lights, source and rays (RTX, Ray Traced Xplosions, at the game's own resolution)
 *   compose     light times colour; then particles
 *   down, up    bloom
 *   grade       lens effects and tone mapping
 *   easu, rcas  AMD FSR 1, if chosen: everything above is then done at 2/3 of the size
 *   present     puts the status panel around it, with CRT effects and the split screen
 */
#include "../stryker.h"
#include "remaster.h"
#include "shaders.h"
#include "upscaler.h"

#define HDR             SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT
#define RGBA            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM
#define MAX_LIGHTS      96
#define MAX_PARTICLES   1500
#define BLOOMS          6
#define WAVES           8
#define STEPS_PER_S     12.7f           /* frames of the game */

GraphicsSettings graphicsSettings = { GRAPHICS_1993, UPSCALER_DLSS, 0, 0 };
const char *const graphicsNames[GRAPHICS_COUNT + 1] = { "1993", "remastered", "rtx", "2007", "cinematic", "plain" };
float remasterSplit = 0.5f;

typedef struct { float x, y, z, w; } Vec;

/* The same as in shaders/common.glsl */
typedef struct {
    Vec size, field, atlasSize, sun, ambient, pulse, light, lens, film, level, shake, flareAt, screen, cover;
    Vec waves[WAVES];
} Globals;

typedef struct { Vec box, from, look, more; } Sprite;
typedef struct { Vec at, color; } Light;
typedef struct { Vec at, color, move; } ParticleData;

typedef struct {
    float bloom, blur, bump, lights, glow, rays, ambient, sun, shadow;
    float flares, beams, aberration, heat, grain, vignette, crt, brown, saturation, depth, shake, bars, exposure;
} Look;

static const Look looks[GRAPHICS_COUNT + 1] = {
    [GRAPHICS_1993] = { 0 },
    [GRAPHICS_REMASTERED] = { .bloom = .55f, .blur = .22f, .bump = .9f, .lights = 1.1f, .glow = 1.5f, .ambient = .42f, .sun = .8f,
        .shadow = .5f, .heat = .35f, .vignette = .22f, .saturation = 1.05f, .shake = 1, .exposure = 1 },
    [GRAPHICS_RTX] = { .bloom = .4f, .blur = .22f, .bump = 1.15f, .lights = 1.0f, .glow = 1.6f, .rays = 1.3f, .ambient = .3f, .sun = .72f,
        .shadow = .65f, .flares = .2f, .beams = .12f, .heat = .4f, .vignette = .28f, .saturation = 1.1f, .depth = .5f, .shake = 1, .exposure = 1.05f },
    [GRAPHICS_2007] = { .bloom = 1.4f, .blur = .3f, .bump = 1.8f, .lights = 1.1f, .glow = 1.9f, .ambient = .42f, .sun = .95f,
        .shadow = .6f, .flares = .4f, .beams = .5f, .heat = .5f, .vignette = .5f, .brown = .82f, .saturation = .7f, .shake = 1.6f, .exposure = 1.05f },
    [GRAPHICS_CINEMATIC] = { .bloom = .5f, .blur = .9f, .bump = 1.6f, .lights = 1.5f, .glow = 1.7f, .rays = 1.5f, .ambient = .24f, .sun = .7f,
        .shadow = .8f, .flares = 1, .beams = .35f, .aberration = 1.6f, .heat = 1, .grain = .09f, .vignette = .7f, .crt = .45f,
        .saturation = 1.25f, .depth = 1.5f, .shake = 2.5f, .bars = .1f, .exposure = 1.05f },
    [GRAPHICS_PLAIN] = { .exposure = 1 }
};

/*
 * The GPU's things
 */

static SDL_GPUDevice *device = NULL;
static int hasFailed = 0;
static SDL_GPUSampler *linear, *nearest;
static SDL_GPUTexture *atlasTexture, *bigAtlas, *materials, *spare;
static SDL_GPUBuffer *weights, *spriteBuffer, *lightBuffer, *particleBuffer;
static SDL_GPUTransferBuffer *upload;
static SDL_GPUComputePipeline *upscalePipe, *materialPipe;
static SDL_GPUGraphicsPipeline *spritePipe, *shadowPipe, *lightPipe, *sourcePipe, *raysPipe, *composePipe,
    *particlePipe, *downPipe, *upPipe, *gradePipe, *easuPipe, *rcasPipe, *presentPipe;

/* These depend on the size of the picture. */
static SDL_GPUTexture *colors, *normals, *glow, *shadows, *lit, *source, *rays[2], *hdr, *blooms[BLOOMS],
    *graded, *scaled, *sharp, *classicTexture, *output;
static SDL_Texture *outputTexture = NULL;
static int outputW, outputH, fieldW, fieldH, levelW, levelH, nativeW, classicTextureW, classicTextureH;

enum { ATLAS_BYTES = SCENE_ATLAS_W * SCENE_ATLAS_H, SPRITE_BYTES = SCENE_MAX_PIECES * sizeof(Sprite),
       LIGHT_BYTES = MAX_LIGHTS * sizeof(Light), PARTICLE_BYTES = MAX_PARTICLES * sizeof(ParticleData),
       CLASSIC_BYTES = (320 + 256) * 200 * SCENE_MAX_SCALE * SCENE_MAX_SCALE * 4,
       SPRITES_AT = ATLAS_BYTES, LIGHTS_AT = SPRITES_AT + SPRITE_BYTES, PARTICLES_AT = LIGHTS_AT + LIGHT_BYTES,
       CLASSIC_AT = PARTICLES_AT + PARTICLE_BYTES, UPLOAD_BYTES = CLASSIC_AT + CLASSIC_BYTES };

static SDL_GPUShader *MakeShader(const Uint32 *code, size_t size, int isVertex, int samplers, int buffers, int uniforms)
{
    SDL_GPUShaderCreateInfo info = { 0 };

    info.code = (const Uint8 *)code;
    info.code_size = size;
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = isVertex ? SDL_GPU_SHADERSTAGE_VERTEX : SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.num_samplers = samplers;
    info.num_storage_buffers = buffers;
    info.num_uniform_buffers = uniforms;
    return SDL_CreateGPUShader(device, &info);
}

enum { REPLACE, OVER, ADD, MAXIMUM };

static SDL_GPUGraphicsPipeline *MakePipe(SDL_GPUShader *vertex, SDL_GPUShader *fragment, int blend, int targets,
                                         SDL_GPUTextureFormat a, SDL_GPUTextureFormat b, SDL_GPUTextureFormat c)
{
    SDL_GPUGraphicsPipelineCreateInfo info = { 0 };
    SDL_GPUColorTargetDescription target[3] = { 0 };
    SDL_GPUGraphicsPipeline *pipe = NULL;
    int i;

    target[0].format = a;
    target[1].format = b;
    target[2].format = c;
    for (i = 0; i < targets; i++) {
        SDL_GPUColorTargetBlendState *state = &target[i].blend_state;

        state->enable_blend = blend != REPLACE;
        state->src_color_blendfactor = state->src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        state->dst_color_blendfactor = state->dst_alpha_blendfactor =
            blend == OVER ? SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA : SDL_GPU_BLENDFACTOR_ONE;
        state->color_blend_op = state->alpha_blend_op = blend == MAXIMUM ? SDL_GPU_BLENDOP_MAX : SDL_GPU_BLENDOP_ADD;
    }
    info.vertex_shader = vertex;
    info.fragment_shader = fragment;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP;
    info.target_info.color_target_descriptions = target;
    info.target_info.num_color_targets = targets;
    if (vertex != NULL && fragment != NULL) pipe = SDL_CreateGPUGraphicsPipeline(device, &info);
    if (fragment != NULL) SDL_ReleaseGPUShader(device, fragment);
    return pipe;
}

static SDL_GPUComputePipeline *MakeCompute(const Uint32 *code, size_t size, int buffers)
{
    SDL_GPUComputePipelineCreateInfo info = { 0 };

    info.code = (const Uint8 *)code;
    info.code_size = size;
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.num_samplers = 1;
    info.num_readonly_storage_buffers = buffers;
    info.num_readwrite_storage_textures = 1;
    info.num_uniform_buffers = 1;
    info.threadcount_x = info.threadcount_y = 8;
    info.threadcount_z = 1;
    return SDL_CreateGPUComputePipeline(device, &info);
}

static SDL_GPUTexture *MakeTexture(int width, int height, SDL_GPUTextureFormat format, SDL_GPUTextureUsageFlags usage)
{
    SDL_GPUTextureCreateInfo info = { 0 };

    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = usage | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = SDL_max(width, 1);
    info.height = SDL_max(height, 1);
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    return SDL_CreateGPUTexture(device, &info);
}

static SDL_GPUBuffer *MakeBuffer(Uint32 size)
{
    SDL_GPUBufferCreateInfo info = { 0 };

    info.size = size;
    info.usage = SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ | SDL_GPU_BUFFERUSAGE_COMPUTE_STORAGE_READ;
    return SDL_CreateGPUBuffer(device, &info);
}

#define FRAGMENT(name, samplers, uniforms) MakeShader(name##_frag, sizeof(name##_frag), 0, samplers, 0, uniforms)
#define VERTEX(name, buffers, uniforms) MakeShader(name##_vert, sizeof(name##_vert), 1, 0, buffers, uniforms)
#define HDR3 HDR, HDR, HDR

static int MakeEverything(void)
{
    SDL_GPUSamplerCreateInfo sampler = { 0 };
    SDL_GPUTransferBufferCreateInfo transfer = { 0 };
    SDL_GPUShader *full = VERTEX(full, 0, 0), *sprite = VERTEX(sprite, 1, 2), *light = VERTEX(light, 1, 1), *particle = VERTEX(particle, 1, 1);
    SDL_GPUCommandBuffer *commands;
    void *data;

    sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    nearest = SDL_CreateGPUSampler(device, &sampler);
    sampler.min_filter = sampler.mag_filter = SDL_GPU_FILTER_LINEAR;
    linear = SDL_CreateGPUSampler(device, &sampler);

    upscalePipe = MakeCompute(upscale_comp, sizeof(upscale_comp), 1);
    materialPipe = MakeCompute(material_comp, sizeof(material_comp), 0);
    spritePipe = MakePipe(sprite, FRAGMENT(sprite, 2, 1), OVER, 3, RGBA, RGBA, HDR);
    shadowPipe = MakePipe(sprite, FRAGMENT(shadow, 1, 1), MAXIMUM, 1, SDL_GPU_TEXTUREFORMAT_R8G8_UNORM, HDR, HDR);
    lightPipe = MakePipe(light, FRAGMENT(light, 1, 1), ADD, 1, HDR3);
    sourcePipe = MakePipe(full, FRAGMENT(source, 2, 1), REPLACE, 1, HDR3);
    raysPipe = MakePipe(full, FRAGMENT(rays, 3, 1), REPLACE, 1, HDR3);
    composePipe = MakePipe(full, FRAGMENT(compose, 6, 1), REPLACE, 1, HDR3);
    particlePipe = MakePipe(particle, FRAGMENT(particle, 1, 1), OVER, 1, HDR3);
    downPipe = MakePipe(full, FRAGMENT(down, 1, 1), REPLACE, 1, HDR3);
    upPipe = MakePipe(full, FRAGMENT(up, 1, 1), ADD, 1, HDR3);
    gradePipe = MakePipe(full, FRAGMENT(grade, 3, 1), REPLACE, 1, RGBA, HDR, HDR);
    easuPipe = MakePipe(full, FRAGMENT(easu, 1, 1), REPLACE, 1, RGBA, HDR, HDR);
    rcasPipe = MakePipe(full, FRAGMENT(rcas, 1, 0), REPLACE, 1, RGBA, HDR, HDR);
    presentPipe = MakePipe(full, FRAGMENT(present, 2, 1), REPLACE, 1, RGBA, HDR, HDR);
    SDL_ReleaseGPUShader(device, full);
    SDL_ReleaseGPUShader(device, sprite);
    SDL_ReleaseGPUShader(device, light);
    SDL_ReleaseGPUShader(device, particle);

    atlasTexture = MakeTexture(SCENE_ATLAS_W, SCENE_ATLAS_H, SDL_GPU_TEXTUREFORMAT_R8_UNORM, 0);
    bigAtlas = MakeTexture(SCENE_ATLAS_W * 4, SCENE_ATLAS_H * 4, RGBA, SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE);
    materials = MakeTexture(SCENE_ATLAS_W * 2, SCENE_ATLAS_H * 2, RGBA, SDL_GPU_TEXTUREUSAGE_COMPUTE_STORAGE_WRITE);
    spare = MakeTexture(512 * 4, 208 * 4, RGBA, 0);
    spriteBuffer = MakeBuffer(SPRITE_BYTES);
    lightBuffer = MakeBuffer(LIGHT_BYTES);
    particleBuffer = MakeBuffer(PARTICLE_BYTES);
    weights = MakeBuffer(sizeof(upscalerWeights));
    transfer.size = UPLOAD_BYTES;
    upload = SDL_CreateGPUTransferBuffer(device, &transfer);

    if (!linear || !nearest || !upscalePipe || !materialPipe || !spritePipe || !shadowPipe || !lightPipe || !sourcePipe ||
        !raysPipe || !composePipe || !particlePipe || !downPipe || !upPipe || !gradePipe || !easuPipe || !rcasPipe || !presentPipe ||
        !atlasTexture || !bigAtlas || !materials || !spare || !spriteBuffer || !lightBuffer || !particleBuffer || !weights || !upload) return 0;

    data = SDL_MapGPUTransferBuffer(device, upload, false);
    if (data == NULL) return 0;
    memcpy(data, upscalerWeights, sizeof(upscalerWeights));
    SDL_UnmapGPUTransferBuffer(device, upload);
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (commands == NULL) return 0;
    {
        SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(commands);
        SDL_GPUTransferBufferLocation from = { upload, 0 };
        SDL_GPUBufferRegion to = { weights, 0, sizeof(upscalerWeights) };

        SDL_UploadToGPUBuffer(pass, &from, &to, false);
        SDL_EndGPUCopyPass(pass);
    }
    return SDL_SubmitGPUCommandBuffer(commands);
}

SDL_GPUDevice *RemasterOpen(void)
{
    if (device != NULL || hasFailed) return device;
    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, getenv("STRYKORE_GPU_DEBUG") != NULL, "vulkan");
    if (device == NULL || !MakeEverything()) {
        fprintf(stderr, "No modern graphics: %s\n", SDL_GetError());
        if (device != NULL) SDL_DestroyGPUDevice(device);
        device = NULL;
        hasFailed = 1;
    }
    return device;
}

void RemasterForget(void)
{
    if (outputTexture != NULL) SDL_DestroyTexture(outputTexture);
    outputTexture = NULL;
}

static void Release(SDL_GPUTexture **texture)
{
    if (*texture != NULL) SDL_ReleaseGPUTexture(device, *texture);
    *texture = NULL;
}

static void ReleaseSized(void)
{
    SDL_GPUTexture **all[] = { &colors, &normals, &glow, &shadows, &lit, &source, &rays[0], &rays[1], &hdr, &graded, &scaled, &sharp, &output };
    unsigned i;

    RemasterForget();
    for (i = 0; i < SDL_arraysize(all); i++) Release(all[i]);
    for (i = 0; i < BLOOMS; i++) Release(&blooms[i]);
    outputW = 0;
}

void RemasterClose(void)
{
    if (device == NULL) return;
    SDL_WaitForGPUIdle(device);
    ReleaseSized();
    Release(&classicTexture);
    Release(&atlasTexture);
    Release(&bigAtlas);
    Release(&materials);
    Release(&spare);
    /* The rest goes with the device. */
    SDL_DestroyGPUDevice(device);
    device = NULL;
}

/* The playfield gets `fieldW` x `fieldH` pixels of the picture; it is drawn at levelW x levelH. */
static int MakeSized(int width, int height, int wing, int isScaled)
{
    const SDL_GPUTextureUsageFlags target = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    int w = (int)((256 + 2 * wing) * (double)width / (320 + 2 * wing) + 0.5), h = (int)(160 * (double)height / 200 + 0.5);
    int lw = isScaled ? w * 2 / 3 : w, lh = isScaled ? h * 2 / 3 : h, i, isMade = 1;

    if (output != NULL && width == outputW && height == outputH && nativeW == 256 + 2 * wing && levelW == lw && levelH == lh) return 1;
    ReleaseSized();
    outputW = width; outputH = height;
    fieldW = w; fieldH = h;
    levelW = lw; levelH = lh;
    nativeW = 256 + 2 * wing;
    colors = MakeTexture(lw, lh, RGBA, target);
    normals = MakeTexture(lw, lh, RGBA, target);
    glow = MakeTexture(lw, lh, HDR, target);
    shadows = MakeTexture(lw / 2, lh / 2, SDL_GPU_TEXTUREFORMAT_R8G8_UNORM, target);
    lit = MakeTexture(lw / 2, lh / 2, HDR, target);
    source = MakeTexture(nativeW, 160, HDR, target);
    rays[0] = MakeTexture(nativeW, 160, HDR, target);
    rays[1] = MakeTexture(nativeW, 160, HDR, target);
    hdr = MakeTexture(lw, lh, HDR, target);
    graded = MakeTexture(lw, lh, RGBA, target);
    scaled = MakeTexture(w, h, RGBA, target);
    sharp = MakeTexture(w, h, RGBA, target);
    output = MakeTexture(width, height, RGBA, target);
    for (i = 0; i < BLOOMS; i++) isMade &= (blooms[i] = MakeTexture(lw >> (i + 1), lh >> (i + 1), HDR, target)) != NULL;
    return isMade && colors && normals && glow && shadows && lit && source && rays[0] && rays[1] && hdr && graded && scaled && sharp && output;
}

/*
 * The scene, lights and particles
 */

typedef struct { float r, g, b; int count, pulses; float x, y; } Shine;     /* a piece's bright pixels */
typedef struct { float x, y, vx, vy, age, life, size, seed; int isSmoke; } Particle;
typedef struct { float x, y, age, strength; } Wave;

static SceneView view;
static byte atlas[ATLAS_BYTES], lastAtlas[ATLAS_BYTES];
static Shine shines[SCENE_MAX_PIECES];
static struct { float x, y; int piece; } lamps[48];     /* tiles in the map that change colour */
static int lampCount;
static Particle particles[MAX_PARTICLES];
static int particleCount;
static Wave waves[WAVES];
static word explosionNumbers[64];
static float flash, exposure = 1, shaking;
static double lastTime = -1, lastDrawn = -1;
static Vec lastPulse;
static unsigned pictureNumber;
static int lastUpscaler = -1;
static Uint32 randomState = 2463534242u;

static float Random(void)
{
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return (randomState >> 8) / 16777216.0f;
}

static float Linear(int value) { return SDL_powf(value / 255.0f, 2.2f); }

static Vec LinearColor(dword c)
{
    Vec v = { Linear(c >> 16 & 255), Linear(c >> 8 & 255), Linear(c & 255), 0 };

    return v;
}

static const dword palette[16] = {
    0x000000, 0x0000aa, 0x00aa00, 0x00aaaa, 0xaa0000, 0xaa00aa, 0xaa5500, 0xaaaaaa,
    0x555555, 0x5555ff, 0x55ff55, 0x55ffff, 0xff5555, 0x000000, 0xffff55, 0xffffff
};

static void AddParticle(float x, float y, float vx, float vy, float life, float size, int isSmoke)
{
    Particle *p;

    if (particleCount >= MAX_PARTICLES) return;
    p = &particles[particleCount++];
    p->x = x; p->y = y; p->vx = vx; p->vy = vy;
    p->age = 0; p->life = life; p->size = size;
    p->seed = Random() * 50;
    p->isSmoke = isSmoke;
}

static void AddWave(float x, float y, float strength)
{
    int i, oldest = 0;

    for (i = 1; i < WAVES; i++) if (waves[i].age > waves[oldest].age) oldest = i;
    waves[oldest] = (Wave){ x, y, 0, strength };
}

static void Explode(const ScenePiece *piece)
{
    float x = piece->x + piece->w / 2.0f, y = piece->y + piece->h / 2.0f;
    int isBig = piece->slot < 50 && explosions[piece->slot].active >= 7 && explosions[piece->slot].active % 100 <= 8, i;

    for (i = isBig ? 22 : 4; i > 0; i--) {
        float angle = Random() * 6.2832f, speed = 25 + Random() * (isBig ? 130 : 60);

        AddParticle(x, y, SDL_cosf(angle) * speed, SDL_sinf(angle) * speed, 0.25f + Random() * 0.55f, 0.7f + Random() * 0.7f, 0);
    }
    if (!isBig) return;
    for (i = 0; i < 5; i++) {
        AddParticle(x + Random() * 10 - 5, y + Random() * 10 - 5, Random() * 24 - 12, Random() * 24 - 16, 0.7f + Random() * 0.9f, 6 + Random() * 6, 1);
    }
    AddWave(x, y, 2.2f);
    shaking = SDL_min(shaking + 0.7f, 3);
}

/* Once per frame of the game: what shines, and what has just exploded */
static void StudyFrame(void)
{
    int i, x, y;

    lampCount = 0;
    for (i = 0; i < view.pieceCount; i++) {
        const ScenePiece *piece = &view.pieces[i];
        Shine *shine = &shines[i];

        memset(shine, 0, sizeof(*shine));
        if (piece->type == PIECE_LAYER && piece->kind != SCENE_BACKDROP) {
            for (y = 0; y < piece->h; y += 16) for (x = 128; x < 384; x += 16) {
                int px, count = 0;

                for (px = 0; px < 256; px++) count += atlas[(piece->atlasY + y + px / 16) * SCENE_ATLAS_W + x + px % 16] == 13;
                if (count < 8 || lampCount >= (int)SDL_arraysize(lamps)) continue;
                lamps[lampCount].x = x + 8;
                lamps[lampCount].y = y + 8;
                lamps[lampCount++].piece = i;
            }
        }
        if (piece->type != PIECE_SPRITE) continue;
        for (y = 0; y < piece->h; y++) for (x = 0; x < piece->w; x++) {
            int c = atlas[(piece->atlasY + y) * SCENE_ATLAS_W + piece->atlasX + x];

            if (c == 13) shine->pulses++;
            if (c >= 9 && c < 16 && c != 13) {
                Vec light = LinearColor(palette[c]);

                shine->r += light.x; shine->g += light.y; shine->b += light.z;
                shine->x += x; shine->y += y;
                shine->count++;
            }
        }
        if (shine->count > 0) {
            shine->r /= shine->count; shine->g /= shine->count; shine->b /= shine->count;
            shine->x /= shine->count; shine->y /= shine->count;
        }
        if (piece->kind == SCENE_EXPLOSION) {
            if (explosionNumbers[piece->slot & 63] != piece->number) Explode(piece);
            explosionNumbers[piece->slot & 63] = piece->number;
            if (Random() < 0.35f) AddParticle(piece->x + piece->w / 2.0f, piece->y + piece->h / 2.0f, 0, -8, 0.6f, 4 + Random() * 3, 1);
        }
    }
}

/* Move particles and waves, and let flashes fade. Everything scrolls with the ground. */
static void Advance(float dt)
{
    float scroll = 0;
    int i;

    for (i = 0; i < view.pieceCount; i++) {
        if (view.pieces[i].type == PIECE_LAYER && view.pieces[i].kind == SCENE_FRONT) scroll = view.pieces[i].moveY * STEPS_PER_S;
    }
    if (!view.isMoving) dt = 0;
    for (i = 0; i < particleCount; ) {
        Particle *p = &particles[i];
        float slower = SDL_expf(-dt * (p->isSmoke ? 1.2f : 3.0f));

        p->age += dt;
        p->x += p->vx * dt;
        p->y += (p->vy + scroll * (p->isSmoke ? 1 : 0.5f)) * dt;
        p->vx *= slower;
        p->vy *= slower;
        if (p->age >= p->life) *p = particles[--particleCount];
        else i++;
    }
    for (i = 0; i < WAVES; i++) waves[i].age += dt;
    flash *= SDL_expf(-dt * 7);
    shaking *= SDL_expf(-dt * 7);
    exposure += (view.exposure - exposure) * (1 - SDL_expf(-dt * 14));
}

static int AddLight(Light *list, int count, float x, float y, float height, float radius, float r, float g, float b)
{
    if (count >= MAX_LIGHTS || x < -128 - radius || x > 384 + radius || y < -radius || y > 160 + radius) return count;
    list[count] = (Light){ { x, y, height, radius }, { r, g, b, 0 } };
    return count + 1;
}

static int CollectLights(Light *list, const Look *look, Vec pulse, Vec *brightest)
{
    int i, count = 0;
    float most = 0;

    *brightest = (Vec){ 0, 0, 0, 0 };
    for (i = 0; i < view.pieceCount; i++) {
        const ScenePiece *piece = &view.pieces[i];
        const Shine *s = &shines[i];
        float x = piece->x + s->x, y = piece->y + s->y, power = 0, radius = 0, before = count;

        if (piece->type != PIECE_SPRITE) continue;
        switch (piece->kind) {
        case SCENE_SHOT: power = SDL_min(s->count / 24.0f, 1.4f) * 1.1f; radius = 42; break;
        case SCENE_BULLET: power = SDL_min(s->count / 16.0f, 1.2f); radius = 34; break;
        case SCENE_EXPLOSION: power = SDL_min(s->count / 40.0f, 2.2f) * (1.3f + Random() * 0.3f); radius = 78; break;
        case SCENE_SHIELD: power = SDL_min(s->count / 60.0f, 0.6f); radius = 36; break;
        }
        power *= look->lights;
        if (power > 0.02f) count = AddLight(list, count, x, y, 9, radius, s->r * power, s->g * power, s->b * power);
        if (piece->kind == SCENE_PLAYER && piece->w >= 32) {
            float burn = look->lights * (0.8f + Random() * 0.25f);

            count = AddLight(list, count, piece->x + piece->w / 2.0f, piece->y + piece->h - 2.0f, 7, 44, burn, burn * 0.5f, burn * 0.18f);
        }
        if (s->pulses >= 6) {
            count = AddLight(list, count, piece->x + piece->w / 2.0f, piece->y + piece->h / 2.0f, 8, 34,
                pulse.x * 2 * look->lights, pulse.y * 2 * look->lights, pulse.z * 2 * look->lights);
        }
        if (count > before && power * radius > most && piece->kind != SCENE_BULLET) {
            most = power * radius;
            *brightest = (Vec){ x, y, SDL_min(power, 1.5f), 0 };
        }
    }
    for (i = 0; i < lampCount; i++) {
        const ScenePiece *piece = &view.pieces[lamps[i].piece];
        float power = 1.6f * look->lights;

        count = AddLight(list, count, piece->x + lamps[i].x, piece->y + lamps[i].y, 7, 30, pulse.x * power, pulse.y * power, pulse.z * power);
    }
    return count;
}

static int CollectSprites(Sprite *list, const Look *look, int isPlain)
{
    static const float glows[SCENE_KINDS] = {
        [SCENE_ACTOR] = .35f, [SCENE_SCENERY] = .25f, [SCENE_TURRET] = .35f, [SCENE_MINI_BOSS] = .45f, [SCENE_CARRIER] = .4f,
        [SCENE_BULLET] = 2.2f, [SCENE_SHOT] = 2.2f, [SCENE_EXPLOSION] = 2.4f, [SCENE_PLAYER] = .3f, [SCENE_SHIELD] = .9f
    };
    int i, count = 0, isAbove = 0;

    for (i = 0; i < view.pieceCount; i++) {
        const ScenePiece *piece = &view.pieces[i];
        Sprite *s = &list[count];

        memset(s, 0, sizeof(*s));
        s->box = (Vec){ piece->x, piece->y, piece->w, piece->h };
        s->from = (Vec){ piece->atlasX, piece->atlasY, 0, 0 };
        s->more.x = 1;
        if (view.isMoving) {
            float much = look->blur;

            /* Keep what the player must see sharp. The joke preset does not care. */
            if (graphicsSettings.graphics != GRAPHICS_CINEMATIC) {
                if (piece->kind == SCENE_BULLET) much = 0;
                if (piece->kind == SCENE_PLAYER) much *= 0.4f;
            }
            if (piece->type == PIECE_TEXT) much = 0;
            s->from.z = piece->moveX * much;
            s->from.w = piece->moveY * much;
        }
        switch (piece->type) {
        case PIECE_LAYER:
            s->look.x = piece->kind == SCENE_BACKDROP ? 0.1f : piece->kind == SCENE_BACK ? 0.33f : 0.6f;
            s->look.y = piece->kind == SCENE_BACKDROP ? 0.3f : 0.12f;
            s->look.w = look->depth * (piece->kind == SCENE_BACKDROP ? 1.1f : piece->kind == SCENE_BACK ? 0.5f : 0);
            if (piece->kind == SCENE_FRONT) { isAbove = 1; s->more.z = 2; s->more.w = 3; }
            break;
        case PIECE_FILL:
            if (piece->kind && graphicsSettings.isReducedFlashing && !isPlain) continue;
            s->more.y = piece->kind ? 2 : 1;
            break;
        case PIECE_TEXT:
            s->look = (Vec){ 1, 0.5f, 1, 0 };
            break;
        default:
            s->look.x = !isAbove ? 0.4f : piece->kind == SCENE_TURRET || piece->kind == SCENE_SCENERY ? 0.72f : 0.95f;
            s->look.y = glows[piece->kind];
            if (s->look.x == 0.72f) { s->more.z = 1.5f; s->more.w = 2.5f; }
            else if (isAbove && piece->kind != SCENE_BULLET && piece->kind != SCENE_SHOT && piece->kind != SCENE_EXPLOSION) { s->more.z = 7; s->more.w = 10; }
        }
        count++;
    }
    return count;
}

static int CollectParticles(ParticleData *list)
{
    int i;

    for (i = 0; i < particleCount; i++) {
        const Particle *p = &particles[i];
        float left = 1 - p->age / p->life;

        if (p->isSmoke) {
            list[i] = (ParticleData){ { p->x, p->y, p->size * (1 + 1.3f * (1 - left)), p->seed },
                { 0.10f + 0.25f * left * left, 0.09f + 0.1f * left * left, 0.09f, 0.42f * left }, { 0, 0, 1, 0 } };
        } else {
            list[i] = (ParticleData){ { p->x, p->y, p->size, 0 }, { 6, 1.2f + 3 * left, 0.3f + 1.5f * left * left, left },
                { p->vx * 0.022f, p->vy * 0.022f, 0, 0 } };
        }
    }
    return particleCount;
}

/*
 * Drawing
 */

static SDL_GPURenderPass *Begin(SDL_GPUCommandBuffer *commands, SDL_GPUGraphicsPipeline *pipe, int count, SDL_GPUTexture *a,
                                SDL_GPUTexture *b, SDL_GPUTexture *c, SDL_GPULoadOp load)
{
    SDL_GPUColorTargetInfo targets[3] = { 0 };
    SDL_GPURenderPass *pass;
    int i;

    targets[0].texture = a;
    targets[1].texture = b;
    targets[2].texture = c;
    for (i = 0; i < count; i++) {
        targets[i].load_op = load;
        targets[i].store_op = SDL_GPU_STOREOP_STORE;
    }
    pass = SDL_BeginGPURenderPass(commands, targets, count, NULL);
    SDL_BindGPUGraphicsPipeline(pass, pipe);
    return pass;
}

static void Bind(SDL_GPURenderPass *pass, int slot, SDL_GPUTexture *texture)
{
    SDL_GPUTextureSamplerBinding binding = { texture, linear };

    SDL_BindGPUFragmentSamplers(pass, slot, &binding, 1);
}

/* One pass over the whole target */
static void Filter(SDL_GPUCommandBuffer *commands, SDL_GPUGraphicsPipeline *pipe, SDL_GPUTexture *to, SDL_GPULoadOp load,
                   int count, SDL_GPUTexture **from)
{
    SDL_GPURenderPass *pass = Begin(commands, pipe, 1, to, NULL, NULL, load);
    int i;

    for (i = 0; i < count; i++) Bind(pass, i, from[i]);
    SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
}

#define FILTER(pipe, to, load, ...) do { \
        SDL_GPUTexture *from[] = { __VA_ARGS__ }; \
        Filter(commands, pipe, to, load, SDL_arraysize(from), from); \
    } while (0)

static void DrawList(SDL_GPURenderPass *pass, SDL_GPUBuffer *buffer, int count)
{
    if (count == 0) return;
    SDL_BindGPUVertexStorageBuffers(pass, 0, &buffer, 1);
    SDL_DrawGPUPrimitives(pass, 4, count, 0, 0);
}

/* How many rows of this part of the atlas are what they were, `shift` rows higher? */
static int CountSame(int top, int height, int shift)
{
    int row, count = 0;

    for (row = top + shift; row < top + height; row++) {
        count += memcmp(atlas + row * SCENE_ATLAS_W, lastAtlas + (row - shift) * SCENE_ATLAS_W, 512) == 0;
    }
    return count;
}

/* The map has moved on by a row of tiles: move what has been made of it, too. */
static void ShiftLayer(SDL_GPUCommandBuffer *commands, int top, int height)
{
    SDL_GPUCopyPass *pass = SDL_BeginGPUCopyPass(commands);
    int which;

    for (which = 0; which < 2; which++) {
        SDL_GPUTexture *texture = which == 0 ? bigAtlas : materials;
        int size = which == 0 ? 4 : 2, rows = (height - 16) * size;
        SDL_GPUTextureLocation from = { texture, 0, 0, 0, top * size, 0 }, between = { spare, 0, 0, 0, 0, 0 },
            to = { texture, 0, 0, 0, (top + 16) * size, 0 };

        SDL_CopyGPUTextureToTexture(pass, &from, &between, 512 * size, rows, 1, false);
        SDL_CopyGPUTextureToTexture(pass, &between, &to, 512 * size, rows, 1, false);
    }
    SDL_EndGPUCopyPass(pass);
    memmove(lastAtlas + (top + 16) * SCENE_ATLAS_W, lastAtlas + top * SCENE_ATLAS_W, (size_t)(height - 16) * SCENE_ATLAS_W);
}

/* Colours and bump maps for the parts of the atlas that changed. The network is too slow to do
   the whole map in one picture's time; usually, there is only one new row of tiles. */
static void UpdateAtlas(SDL_GPUCommandBuffer *commands)
{
    static const int parts[4][4] = {
        { 0, SCENE_BACK_Y, 512, 208 }, { 0, SCENE_FRONT_Y, 512, 208 }, { 0, SCENE_BACKDROP_Y, 512, 160 }, { 512, 0, 512, SCENE_ATLAS_H }
    };
    enum { MARGIN = 3 };                /* how far the shaders look around */
    struct { Sint32 box[4], work[4], how[4]; Vec palette[34]; } region;
    SDL_GPUTextureSamplerBinding from = { atlasTexture, nearest };
    int i, which, isAll = lastUpscaler != graphicsSettings.upscaler * 2 + (graphicsSettings.graphics == GRAPHICS_PLAIN);

    memset(&region, 0, sizeof(region));
    region.how[0] = graphicsSettings.upscaler != UPSCALER_DLSS || graphicsSettings.graphics == GRAPHICS_PLAIN;
    for (i = 0; i < 16; i++) region.palette[i] = (Vec){ (palette[i] >> 16) / 255.0f, (palette[i] >> 8 & 255) / 255.0f, (palette[i] & 255) / 255.0f, 1 };
    region.palette[SCENE_LIGHTER] = (Vec){ 0.4f, 0.4f, 0.4f, 0.4f };
    region.palette[SCENE_DARKER] = (Vec){ 0, 0, 0, 0.3f };

    /* The two map layers */
    for (i = 0; i < 2 && !isAll; i++) {
        if (CountSame(parts[i][1], parts[i][3], 16) > CountSame(parts[i][1], parts[i][3], 0)) ShiftLayer(commands, parts[i][1], parts[i][3]);
    }

    for (which = 0; which < 2; which++) {
        SDL_GPUStorageTextureReadWriteBinding to = { 0 };
        SDL_GPUComputePass *pass;

        to.texture = which == 0 ? bigAtlas : materials;
        pass = SDL_BeginGPUComputePass(commands, &to, 1, NULL, 0);
        SDL_BindGPUComputePipeline(pass, which == 0 ? upscalePipe : materialPipe);
        SDL_BindGPUComputeSamplers(pass, 0, &from, 1);
        if (which == 0) SDL_BindGPUComputeStorageBuffers(pass, 0, &weights, 1);
        for (i = 0; i < 4; i++) {
            const int *part = parts[i];
            int band, x, y;

            memcpy(region.box, part, sizeof(region.box));
            for (band = part[1]; band < part[1] + part[3]; band += 16) {
                int left = part[2], right = -1, top = 16, bottom = -1;

                for (y = 0; y < 16 && band + y < part[1] + part[3]; y++) {
                    const byte *now = atlas + (band + y) * SCENE_ATLAS_W + part[0], *old = lastAtlas + (band + y) * SCENE_ATLAS_W + part[0];

                    if (!isAll && memcmp(now, old, part[2]) == 0) continue;
                    if (y < top) top = y;
                    bottom = y;
                    if (isAll) { left = 0; right = part[2] - 1; continue; }
                    for (x = 0; x < left; x++) if (now[x] != old[x]) left = x;
                    for (x = part[2] - 1; x > right; x--) if (now[x] != old[x]) right = x;
                }
                if (bottom < 0) continue;
                left = SDL_max(part[0] + left - MARGIN, part[0]);
                right = SDL_min(part[0] + right + MARGIN + 1, part[0] + part[2]);
                top = SDL_max(band + top - MARGIN, part[1]);
                bottom = SDL_min(band + bottom + MARGIN + 1, part[1] + part[3]);
                region.work[0] = left;
                region.work[1] = top;
                region.work[2] = right - left;
                region.work[3] = bottom - top;
                SDL_PushGPUComputeUniformData(commands, 0, &region, sizeof(region));
                SDL_DispatchGPUCompute(pass, (region.work[2] * (1 + which) + 7) / 8, (region.work[3] * (1 + which) + 7) / 8, 1);
            }
        }
        SDL_EndGPUComputePass(pass);
    }
    memcpy(lastAtlas, atlas, sizeof(atlas));
    lastUpscaler = graphicsSettings.upscaler * 2 + (graphicsSettings.graphics == GRAPHICS_PLAIN);
}

/* How bright is the palette, compared with a level's? It is darker while the game fades. */
static float PaletteLight(const dword *now)
{
    float sum = 0, usual = 0;
    int i;

    for (i = 0; i < 16; i++) {
        if (i == 13) continue;
        sum += (now[i] >> 16 & 255) + (now[i] >> 8 & 255) + (now[i] & 255);
        usual += (palette[i] >> 16) + (palette[i] >> 8 & 255) + (palette[i] & 255);
    }
    return sum / usual;
}


SDL_Texture *RemasterDraw(SDL_Renderer *renderer, int width, int height, int wing, int isSmooth,
                          const Uint32 *classic, int classicW, int classicH)
{
    const int kind = graphicsSettings.graphics, isPlain = kind == GRAPHICS_PLAIN;
    const Look *look = &looks[kind];
    const float calm = graphicsSettings.isReducedFlashing ? 0.2f : 1;
    const double now = PlatformTicks() / 140;
    SDL_GPUCommandBuffer *commands;
    SDL_GPURenderPass *pass;
    SDL_GPUCopyPass *copy;
    Globals globals;
    dword colorsNow[16];
    byte *data;
    Vec pulse, brightest;
    int spriteCount, lightCount, dotCount, i;
    float dt = lastTime < 0 ? 0 : (float)SDL_clamp(now - lastTime, 0, 0.1);

    if (device == NULL) return NULL;
    /* Real cinema has 24 pictures per second. */
    if (kind == GRAPHICS_CINEMATIC && outputTexture != NULL && width == outputW && height == outputH &&
        now >= lastDrawn && now - lastDrawn < 1 / 24.0) return outputTexture;

    if (!SceneDescribe(&view, atlas, isSmooth)) return NULL;
    if (!MakeSized(width, height, wing, graphicsSettings.upscaler == UPSCALER_FSR && !isPlain)) return NULL;
    if (classicTexture == NULL || classicTextureW != classicW || classicTextureH != classicH) {
        Release(&classicTexture);
        classicTexture = MakeTexture(classicW, classicH, SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM, 0);
        if (classicTexture == NULL) return NULL;
        classicTextureW = classicW;
        classicTextureH = classicH;
    }
    lastTime = lastDrawn = now;

    Advance(dt);
    if (view.isNew) {
        StudyFrame();
        if (view.flash > 0) {
            float most = view.flash * (graphicsSettings.isReducedFlashing ? 0.08f : 0.55f);

            if (flash < 0.02f) {
                AddWave(playerX * 8, playerY, 7);
                shaking = 3;
            }
            flash = SDL_max(flash, most);
        }
    }
    EgaGetColors(colorsNow);
    pulse = LinearColor(colorsNow[13]);
    if (!isPlain) {
        float part = 1 - SDL_expf(-dt * 20);

        pulse.x = lastPulse.x += (pulse.x - lastPulse.x) * part;
        pulse.y = lastPulse.y += (pulse.y - lastPulse.y) * part;
        pulse.z = lastPulse.z += (pulse.z - lastPulse.z) * part;
    }

    /* Everything for the GPU, in one go */
    data = SDL_MapGPUTransferBuffer(device, upload, true);
    if (data == NULL) return NULL;
    memcpy(data, atlas, sizeof(atlas));
    spriteCount = CollectSprites((Sprite *)(data + SPRITES_AT), look, isPlain);
    lightCount = CollectLights((Light *)(data + LIGHTS_AT), look, pulse, &brightest);
    dotCount = CollectParticles((ParticleData *)(data + PARTICLES_AT));
    memcpy(data + CLASSIC_AT, classic, (size_t)classicW * classicH * 4);
    SDL_UnmapGPUTransferBuffer(device, upload);

    commands = SDL_AcquireGPUCommandBuffer(device);
    if (commands == NULL) return NULL;
    copy = SDL_BeginGPUCopyPass(commands);
    {
        SDL_GPUTextureTransferInfo from = { upload, 0, 0, 0 };
        SDL_GPUTextureRegion to = { 0 };
        const struct { SDL_GPUBuffer *buffer; Uint32 offset, size; } lists[3] = {
            { spriteBuffer, SPRITES_AT, spriteCount * sizeof(Sprite) }, { lightBuffer, LIGHTS_AT, lightCount * sizeof(Light) },
            { particleBuffer, PARTICLES_AT, dotCount * sizeof(ParticleData) }
        };

        to.d = 1;
        if (view.isNew || lastUpscaler < 0) {
            to.texture = atlasTexture;
            to.w = SCENE_ATLAS_W;
            to.h = SCENE_ATLAS_H;
            SDL_UploadToGPUTexture(copy, &from, &to, true);
        }
        from.offset = CLASSIC_AT;
        to.texture = classicTexture;
        to.w = classicW;
        to.h = classicH;
        SDL_UploadToGPUTexture(copy, &from, &to, true);
        for (i = 0; i < 3; i++) {
            SDL_GPUTransferBufferLocation at = { upload, lists[i].offset };
            SDL_GPUBufferRegion region = { lists[i].buffer, 0, lists[i].size };

            if (lists[i].size > 0) SDL_UploadToGPUBuffer(copy, &at, &region, true);
        }
    }
    SDL_EndGPUCopyPass(copy);
    if (view.isNew || lastUpscaler != graphicsSettings.upscaler * 2 + isPlain) UpdateAtlas(commands);

    memset(&globals, 0, sizeof(globals));
    globals.size = (Vec){ levelW, levelH, 1.0f / levelW, 1.0f / levelH };
    globals.field = (Vec){ nativeW, 160, wing, (float)SDL_fmod(now, 1000) };
    globals.atlasSize = (Vec){ 1.0f / SCENE_ATLAS_W, 1.0f / SCENE_ATLAS_H, isPlain, pictureNumber % 1024 };
    globals.sun = (Vec){ -0.494f, -0.593f, 0.636f, look->sun * (1 + flash * 2 * calm) };
    globals.ambient = (Vec){ look->ambient * 0.94f, look->ambient, look->ambient * 1.1f, look->bump };
    globals.pulse = (Vec){ pulse.x, pulse.y, pulse.z, look->shadow };
    globals.light = (Vec){ look->bloom, look->lights, look->glow, look->rays };
    globals.lens = (Vec){ look->flares, look->beams, look->aberration, look->heat };
    globals.film = (Vec){ look->grain, look->vignette, look->crt, look->brown };
    globals.level = (Vec){ look->exposure * exposure * SDL_min(PaletteLight(colorsNow), 1.0f), flash, 0, look->saturation };
    if (isPlain) {
        globals.level = (Vec){ 1, view.flash == 1, view.flash == 0.5f, 1 };
    }
    globals.shake.x = SDL_sinf(now * 71) * shaking * look->shake * calm * 0.8f;
    globals.shake.y = SDL_cosf(now * 93) * shaking * look->shake * calm * 0.8f;
    globals.shake.z = look->bars;
    globals.shake.w = graphicsSettings.isSplit && !isPlain ? remasterSplit : -1;
    globals.flareAt = brightest;
    globals.screen = (Vec){ outputW, outputH, 320 + 2 * wing, 200 };
    if (view.isCovered) globals.cover = (Vec){ view.coverX, view.coverY, view.coverW, view.coverH };
    for (i = 0; i < WAVES; i++) {
        float left = 1 - waves[i].age / 0.45f;

        if (left > 0 && waves[i].strength > 0) globals.waves[i] = (Vec){ waves[i].x, waves[i].y, 6 + waves[i].age * 170, waves[i].strength * left };
    }
    SDL_PushGPUVertexUniformData(commands, 0, &globals, sizeof(globals));
    SDL_PushGPUFragmentUniformData(commands, 0, &globals, sizeof(globals));

    {
        Vec isShadow = { 0, 0, 0, 0 };

        SDL_PushGPUVertexUniformData(commands, 1, &isShadow, sizeof(isShadow));
        pass = Begin(commands, spritePipe, 3, colors, normals, glow, SDL_GPU_LOADOP_CLEAR);
        Bind(pass, 0, bigAtlas);
        Bind(pass, 1, materials);
        if (isPlain) {
            SDL_GPUTextureSamplerBinding sharpColors[2] = { { bigAtlas, nearest }, { materials, nearest } };

            SDL_BindGPUFragmentSamplers(pass, 0, sharpColors, 2);
        }
        DrawList(pass, spriteBuffer, spriteCount);
        SDL_EndGPURenderPass(pass);

        isShadow.x = 1;
        SDL_PushGPUVertexUniformData(commands, 1, &isShadow, sizeof(isShadow));
        pass = Begin(commands, shadowPipe, 1, shadows, NULL, NULL, SDL_GPU_LOADOP_CLEAR);
        Bind(pass, 0, bigAtlas);
        if (look->shadow > 0) DrawList(pass, spriteBuffer, spriteCount);
        SDL_EndGPURenderPass(pass);
    }
    pass = Begin(commands, lightPipe, 1, lit, NULL, NULL, SDL_GPU_LOADOP_CLEAR);
    Bind(pass, 0, normals);
    if (look->lights > 0) DrawList(pass, lightBuffer, lightCount);
    SDL_EndGPURenderPass(pass);

    if (look->rays > 0) {
        FILTER(sourcePipe, source, SDL_GPU_LOADOP_DONT_CARE, glow, normals);
        FILTER(raysPipe, rays[pictureNumber & 1], SDL_GPU_LOADOP_DONT_CARE, source, rays[~pictureNumber & 1], colors);
    }
    FILTER(composePipe, hdr, SDL_GPU_LOADOP_DONT_CARE, colors, normals, glow, lit, shadows, rays[pictureNumber & 1]);

    if (!isPlain) {
        pass = Begin(commands, particlePipe, 1, hdr, NULL, NULL, SDL_GPU_LOADOP_LOAD);
        Bind(pass, 0, glow);
        DrawList(pass, particleBuffer, dotCount);
        SDL_EndGPURenderPass(pass);

        for (i = 0; i < BLOOMS; i++) {
            Vec step = { 1.0f / SDL_max(levelW >> i, 1), 1.0f / SDL_max(levelH >> i, 1), i == 0 ? 1.1f : 0, 0 };

            SDL_PushGPUFragmentUniformData(commands, 0, &step, sizeof(step));
            FILTER(downPipe, blooms[i], SDL_GPU_LOADOP_DONT_CARE, i == 0 ? hdr : blooms[i - 1]);
        }
        for (i = BLOOMS - 1; i > 0; i--) {
            Vec step = { 1.0f / SDL_max(levelW >> (i + 1), 1), 1.0f / SDL_max(levelH >> (i + 1), 1), 0.8f, 0 };

            SDL_PushGPUFragmentUniformData(commands, 0, &step, sizeof(step));
            FILTER(upPipe, blooms[i - 1], SDL_GPU_LOADOP_LOAD, blooms[i]);
        }
        SDL_PushGPUFragmentUniformData(commands, 0, &globals, sizeof(globals));
    }
    FILTER(gradePipe, graded, SDL_GPU_LOADOP_DONT_CARE, hdr, blooms[0], blooms[3]);
    if (levelW != fieldW) {
        Vec sizes = { levelW, levelH, fieldW, fieldH };

        SDL_PushGPUFragmentUniformData(commands, 0, &sizes, sizeof(sizes));
        FILTER(easuPipe, scaled, SDL_GPU_LOADOP_DONT_CARE, graded);
        FILTER(rcasPipe, sharp, SDL_GPU_LOADOP_DONT_CARE, scaled);
        SDL_PushGPUFragmentUniformData(commands, 0, &globals, sizeof(globals));
    }
    FILTER(presentPipe, output, SDL_GPU_LOADOP_DONT_CARE, levelW != fieldW ? sharp : graded, classicTexture);
    if (!SDL_SubmitGPUCommandBuffer(commands)) return NULL;
    pictureNumber++;

    if (outputTexture == NULL) {
        SDL_PropertiesID props = SDL_CreateProperties();

        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_RGBA32);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STATIC);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, outputW);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, outputH);
        SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, output);
        outputTexture = SDL_CreateTextureWithProperties(renderer, props);
        SDL_DestroyProperties(props);
        if (outputTexture == NULL) return NULL;
        SDL_SetTextureBlendMode(outputTexture, SDL_BLENDMODE_NONE);
        SDL_SetTextureScaleMode(outputTexture, SDL_SCALEMODE_NEAREST);
    }
    return outputTexture;
}
