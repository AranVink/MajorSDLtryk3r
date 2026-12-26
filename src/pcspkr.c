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
PC SPEAKER

PC speaker sound effects, driven by the timer interrupt in music.c.

Included by unit1.c (module 1135); see there.
*/

/* 02D2F: start a PC speaker sound unless a higher-priority one is playing */
void pascal StartPCSpeakerSound(word sound_num)
{
    disable();

    if (soundPriority[sound_num] >= activeSoundPriority) {
        activeSoundPriority = soundPriority[sound_num];
        isNewSound = true;
        activeSoundIndex = sound_num;
        enableSpeaker = false;
    }

    enable();
}

/* 02D5C: called from the timer interrupt. On Linux that is the audio thread, so
   there PlatformIdle() advances gameTickCount, and the timer may run before the
   sounds are loaded. */
void PCSpeakerService(void)
{
#ifdef PLATFORM_SDL
    if (soundDataPtr[activeSoundIndex] == NULL) return;
#endif

    if (isNewSound) {
        isNewSound = false;
        soundCursor = 0;
        enableSpeaker = true;
    }

    if (*(soundDataPtr[activeSoundIndex] + soundCursor) == END_SOUND) {
        enableSpeaker = false;
        activeSoundPriority = 0;

        outportb(0x0061, inportb(0x0061) & ~0x02);
    }

    if (enableSpeaker) {
        word sample = *(soundDataPtr[activeSoundIndex] + soundCursor);

        if (sample == 0 && isSoundEnabled) {
            outportb(0x0061, inportb(0x0061) & ~0x03);
        } else if (isSoundEnabled) {
            outportb(0x0043, 0xb6);
            outportb(0x0042, (byte) (sample & 0xff00)  /* sic: low byte always 0 */);
            outportb(0x0042, (byte) (sample >> 8));
            outportb(0x0061, inportb(0x0061) | 0x03);
        }

        soundCursor++;
    } else {
        outportb(0x0061, inportb(0x0061) & ~0x02);
    }

#ifdef PLATFORM_DOS
    gameTickCount++;
#endif
}

/* 02E04 */
void InitializeSpeaker(void)
{
    disable();

    enableSpeaker = false;
    activeSoundPriority = 0;
    gameTickCount = 0;
    isSoundEnabled = true;

    enable();
}

/* 02E1C */
void SilenceSpeaker(void)
{
    outportb(0x0061, inportb(0x0061) & ~0x02);
}
