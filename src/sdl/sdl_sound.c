/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * SOUND
 *
 * Everything the game heard from three devices, mixed into one SDL audio stream:
 *
 *   AdLib          register writes go to Nuked OPL3 (third_party/nukedopl), an
 *                  accurate emulation of the FM chip. The game's own IMF player
 *                  in music.c drives it.
 *   Sound Blaster  the DSP commands digisnd.c needs: play a block of 8-bit PCM
 *                  or 4-bit ADPCM, or silence, then raise an "interrupt".
 *   PC speaker     a square wave from PIT channel 2, gated by port 61h.
 *
 * The timer interrupt that paced music and speaker effects is counted off in
 * audio samples here, so their timing does not depend on the frame rate or on
 * how promptly the main thread runs.
 */
#include <SDL3/SDL.h>
#include "platform_sdl.h"
#include "../../third_party/nukedopl/nukedopl.h"

#define SAMPLE_RATE     49716           /* the OPL's own rate: no resampling */
#define PIT_CLOCK       1193182
#define CHUNK_SAMPLES   256

#define VOICE_LEVEL     80              /* 8-bit sample to 16-bit mix */
#define SPEAKER_LEVEL   2500

void TimerInterruptService(void);       /* music.c */
void SBService(void);                   /* digisnd.c */

static SDL_AudioStream *stream = NULL;
static opl3_chip chip;

static int volumes[2] = { VOLUME_MAX, VOLUME_MAX };

/* PIT channel 0 */
static dword timerDivisor = 65536;
static Uint64 timerPhase = 0;           /* in PIT clocks x SAMPLE_RATE */

/* PIT channel 2 and the speaker gate */
static byte  speakerGate = 0;           /* port 61h, bits 0-1 */
static byte  speakerLow = 0;
static int   isSpeakerHighByte = 0;
static dword speakerDivisor = 65536;
static double speakerPhase = 0.0;       /* 0..1 of a cycle */

/* DSP */
static const byte *voiceData = NULL;
static dword voiceLeft = 0;             /* samples still to come */
static int   voiceCodec = 0;
static int   voiceNibble = 0;
static int   isVoiceSilent = 0;
static int   voicePrev = 0, voiceNext = 0;      /* -128..127 */
static int   adpcmSample = 0x80, adpcmStep = 0;
static double voicePhase = 0.0, voiceRate = 0.0;

/*
 * Creative 4-bit ADPCM: 1 sign bit and 3 magnitude bits, scaled by a step that
 * goes up after large magnitudes and down after zeroes.
 */
static int DecodeAdpcm4(int nibble)
{
    int magnitude = nibble & 7;
    int delta = adpcmStep == 0 ? magnitude : (2 * magnitude + 1) << (adpcmStep - 1);

    adpcmSample += (nibble & 8) ? -delta : delta;
    adpcmSample = SDL_clamp(adpcmSample, 0, 255);
    if (magnitude >= 5 && adpcmStep < 3) adpcmStep++;
    else if (magnitude == 0 && adpcmStep > 0) adpcmStep--;
    return adpcmSample;
}

/* Fetch the next voice sample; at the end of the block, raise the interrupt,
   which may start another one. */
static void AdvanceVoice(void)
{
    voicePrev = voiceNext;
    if (voiceLeft == 0) {
        voiceRate = 0.0;
        voiceNext = 0;
        SBService();
        return;
    }
    voiceLeft--;
    if (isVoiceSilent) {
        voiceNext = 0;
    } else if (voiceCodec == 1) {
        voiceNext = DecodeAdpcm4(voiceNibble ? *voiceData & 0x0f : *voiceData >> 4) - 128;
        if (voiceNibble) voiceData++;
        voiceNibble = !voiceNibble;
    } else {
        voiceNext = *voiceData++ - 128;
    }
}

static int MixVoice(void)
{
    if (voiceRate == 0.0) return 0;
    voicePhase += voiceRate / SAMPLE_RATE;
    while (voicePhase >= 1.0 && voiceRate != 0.0) {
        voicePhase -= 1.0;
        AdvanceVoice();
    }
    return (int)((voicePrev + (voiceNext - voicePrev) * voicePhase) * VOICE_LEVEL);
}

/* How much of 0..x of a square wave's cycles is high. */
static double HighPart(double x)
{
    double whole = SDL_floor(x), part = x - whole;

    return whole * 0.5 + SDL_min(part, 0.5);
}

/* Average the square wave over each sample, which tames the aliasing. */
static int MixSpeaker(void)
{
    double span, high;

    if ((speakerGate & 0x03) != 0x03) return 0;
    span = (double)PIT_CLOCK / speakerDivisor / SAMPLE_RATE;
    high = (HighPart(speakerPhase + span) - HighPart(speakerPhase)) / span;
    speakerPhase += span;
    speakerPhase -= SDL_floor(speakerPhase);
    return (int)((high * 2.0 - 1.0) * SPEAKER_LEVEL);
}

/* Make the next `count` stereo samples. Runs the interrupt handlers on the way. */
void SoundMix(Sint16 *samples, int count)
{
    int i, isOplMuted = RecordingIsMuting();

    for (i = 0; i < count; i++) {
        Sint16 opl[2];
        int mono, left, right;

        timerPhase += PIT_CLOCK;
        while (timerPhase >= timerDivisor * (Uint64)SAMPLE_RATE) {
            timerPhase -= timerDivisor * (Uint64)SAMPLE_RATE;
            TimerInterruptService();
        }
        OPL3_Generate(&chip, opl);
        if (isOplMuted) opl[0] = opl[1] = 0;
        mono = (MixVoice() + MixSpeaker()) * volumes[VOLUME_SOUND] / VOLUME_MAX;
        left = opl[0] * volumes[VOLUME_MUSIC] / VOLUME_MAX + mono;
        right = opl[1] * volumes[VOLUME_MUSIC] / VOLUME_MAX + mono;
        RecordingMix(&left, &right, volumes[VOLUME_MUSIC]);
        samples[i * 2] = SDL_clamp(left, -32768, 32767);
        samples[i * 2 + 1] = SDL_clamp(right, -32768, 32767);
    }
}

static void SDLCALL FillAudio(void *userdata, SDL_AudioStream *out, int needed, int total)
{
    Sint16 samples[CHUNK_SAMPLES * 2];

    (void)userdata;
    (void)total;
    while (needed > 0) {
        int count = SDL_min(CHUNK_SAMPLES, needed / 4 + 1);

        SoundMix(samples, count);
        SDL_PutAudioStreamData(out, samples, count * 4);
        needed -= count * 4;
    }
}

int SoundOpen(void)
{
    SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, SAMPLE_RATE };

    OPL3_Reset(&chip, SAMPLE_RATE);
    OPL3_WriteReg(&chip, 0x01, 0x20);   /* as DetectAndInitAdLib(): enable waveforms */
#ifdef TESTING
    if (getenv("STRYKORE_AUDIO") != NULL) return 1;     /* testing.h calls SoundMix() */
#endif
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return 0;
    /* Keep the buffer short: effects should follow the action closely. */
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "1024");
    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, FillAudio, NULL);
    return stream != NULL;
}

void SoundClose(void)
{
    SDL_DestroyAudioStream(stream);
    stream = NULL;
}

/* The stream's lock is recursive, and SDL holds it while FillAudio() runs. */
void disable(void)
{
    if (stream != NULL) SDL_LockAudioStream(stream);
}

void enable(void)
{
    if (stream != NULL) SDL_UnlockAudioStream(stream);
}

int SoundGetVolume(int kind) { return volumes[kind]; }

void SoundSetVolume(int kind, int volume)
{
    disable();
    volumes[kind] = SDL_clamp(volume, 0, VOLUME_MAX);
    enable();
    if (kind == VOLUME_MUSIC) RecordingSetVolume(volumes[kind] * 100 / VOLUME_MAX);
}

/* Like the aspect ratio, these have their own file: CONFIG.MS keeps the DOS game's
   format. */
void SoundLoadVolumes(void)
{
    FILE *fp = fopen("volume.ms", "r");
    int music, sound;

    if (fp == NULL) return;
    if (fscanf(fp, "music_volume %d sound_volume %d", &music, &sound) == 2) {
        SoundSetVolume(VOLUME_MUSIC, music);
        SoundSetVolume(VOLUME_SOUND, sound);
    }
    fclose(fp);
}

void SoundSaveVolumes(void)
{
    FILE *fp = fopen("volume.ms", "w");

    if (fp == NULL) return;
    fprintf(fp, "music_volume %d\r\nsound_volume %d\r\n", volumes[VOLUME_MUSIC], volumes[VOLUME_SOUND]);
    fclose(fp);
}

void SoundSetTimerRate(word divisor)
{
    disable();
    timerDivisor = divisor == 0 ? 65536 : divisor;
    timerPhase = 0;
    enable();
    /* The device opens paused, and starts with the timer. */
    if (stream != NULL && divisor != 0) SDL_ResumeAudioStreamDevice(stream);
}

dword SoundTimerDivisor(void) { return timerDivisor; }

void SoundWriteOpl(byte addr, byte data)
{
    disable();
    OPL3_WriteReg(&chip, addr, data);
    enable();
}

void SoundWriteSpeakerPort(word port, byte value)
{
    disable();
    if (port == 0x61) speakerGate = value & 0x03;
    if (port == 0x43 && (value & 0xc0) == 0x80) {
        isSpeakerHighByte = 0;
        speakerPhase = 0.0;             /* setting the mode restarts the wave */
    }
    if (port == 0x42) {
        if (isSpeakerHighByte) {
            speakerDivisor = value << 8 | speakerLow;
            if (speakerDivisor == 0) speakerDivisor = 65536;
        } else {
            speakerLow = value;
        }
        isSpeakerHighByte = !isSpeakerHighByte;
    }
    enable();
}

byte SoundReadSpeakerPort(void) { return speakerGate; }

/*
 * DSP commands 14h, 74h and 75h. A time constant is 256 - 1000000 / rate.
 * `hasReference`: an ADPCM stream begins with one plain 8-bit sample.
 */
void SoundPlayBlock(const byte *data, dword length, byte timeValue, int codec, int hasReference)
{
    disable();
    voiceData = data;
    voiceCodec = codec;
    voiceNibble = 0;
    voiceLeft = length;
    isVoiceSilent = codec > 1;          /* 2.6- and 2-bit ADPCM: none in the game */
    if (codec == 1) {
        if (hasReference && length > 0) {
            adpcmSample = *voiceData++;
            adpcmStep = 0;
            voiceLeft--;
        }
        voiceLeft *= 2;
    }
    voicePrev = voiceNext = codec == 1 ? adpcmSample - 128 : 0;
    voicePhase = 0.0;
    voiceRate = 1000000.0 / (256 - timeValue);
    enable();
}

void SoundPlaySilence(dword length, byte timeValue)
{
    disable();
    voiceLeft = length;
    isVoiceSilent = 1;
    voicePhase = 0.0;
    voiceRate = 1000000.0 / (256 - timeValue);
    enable();
}

void SoundStopBlock(void)
{
    disable();
    voiceRate = 0.0;
    voiceLeft = 0;
    enable();
}
