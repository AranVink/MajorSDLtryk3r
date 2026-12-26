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

/*****************************************************************************
 *                    MAJOR STRYKER "3A9C" UNIT (2A9CC-2ADE2)                *
 *                                                                           *
 * AdLib music playback, the timer interrupt, and the glue to the digitized  *
 * sound driver in digisnd.c. The AdLib/timer functions appear to have been  *
 * copied, with slight modification, from id Software's "Sound Manager" by   *
 * Jason Blochowiak. Cosmore's GAME2 documents a slightly later copy of the  *
 * same code, and Duke2Reconstructed's MUSIC.C a later one still: Duke II    *
 * adds the loading-screen progress bar to the interrupt and runs the timer  *
 * at a fixed 280 Hz. The functions keep Cosmore's names; [DUKE2] gives the  *
 * Duke II name. They are the only functions in this unit that use inline    *
 * assembly, so Turbo C compiles the unit via TASM, and a forward jmp gets   *
 * TASM's NOP padding.                                                       *
 *                                                                           *
 * References:                                                               *
 * - [ID_SD]: ID_SD.C from the source release of Wolfenstein 3-D.            *
 *   https://github.com/id-Software/wolf3d/blob/master/WOLFSRC/ID_SD.C       *
 * - [COSMORE]: src/game2.c of Cosmore, the Cosmo reconstruction.            *
 * - [DUKE2]: SRC/MUSIC.C of Duke2Reconstructed, the Duke Nukem II           *
 *   reconstruction. https://github.com/lethal-guitar/Duke2Reconstructed     *
 *****************************************************************************/
#include "stryker.h"

/* ds:413C: the module's only initialized variable */
word adlibInterruptRate = 560;

/*
Write `data` to the AdLib register at OPL2 address `addr`. The long string of
`in`s after each `out` is for timing: that is how long the hardware takes to
process the write and be ready for the next one. [ID_SD, alOut()]
[DUKE2, WriteAdLibReg()]
*/
#ifdef PLATFORM_DOS
void SetAdLibRegister(byte addr, byte data)
{
    asm pushf

    disable();

    asm mov   dx,0x0388
    asm mov   al,[addr]
    asm out   dx,al
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm mov   dx,0x0389
    asm mov   al,[data]
    asm out   dx,al
    asm popf
    asm mov   dx,0x0388
    asm in    al,dx  /* 35 `in` instructions for a 23 us delay */
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
    asm in    al,dx
}
#else
void SetAdLibRegister(byte addr, byte data)
{
    SoundWriteOpl(addr, data);
}
#endif

/*
Load PIT channel 0 with `value` (0 = 65536, the BIOS's 18.2 Hz). Mode 3, lobyte
then hibyte. [ID_SD, SDL_SetTimer0()] [DUKE2, SetPIT0Value()]
*/
void SetPIT0Value(int16 value)
{
#ifdef PLATFORM_DOS
    outportb(0x0043, 0x36);
    outportb(0x0040, value);
    outportb(0x0040, value >> 8);
#else
    SoundSetTimerRate(value);
#endif
}

/*
Play the AdLib music that is due at the current tick. Each 4-byte chunk is a
register/data word followed by a delay word. Loops at the end of the data.
[ID_SD, SDL_ALService()] [DUKE2, MusicService()]
*/
void AdLibService(void)
{
    register int16 chunk;

    if (!enableAdLib) return;

    while (musicDataLeft != 0 && musicNextDue <= musicTickCount) {
        chunk = *musicDataPtr++;
        musicNextDue = musicTickCount + *musicDataPtr++;

        SetAdLibRegister(chunk, chunk >> 8);

        musicDataLeft -= 4;
    }

    musicTickCount++;

    if (musicDataLeft == 0) {
        musicDataPtr = musicDataHead;
        musicDataLeft = musicDataLength;
        musicTickCount = musicNextDue = 0;
    }
}

/*
Respond to timer interrupts by calling the AdLib and PC speaker services at
their rates, and chain to the BIOS handler at 18.2 Hz. The timer runs faster
when the AdLib is in use, hence the count division. [ID_SD, SDL_t0Service()]
[DUKE2, TimerInterruptHandler()]
*/
#ifdef PLATFORM_DOS
static void interrupt TimerInterruptService(void)
{
    timerCountAdLib++;
    timerCountChain++;

    if (AdLibPresent) {
        AdLibService();

        if (timerCountAdLib % (adlibInterruptRate / 140) == 0) {
            PCSpeakerService();

            if (timerCountChain == 32) {
                timerCountChain = 0;
                savedInt8();
            }
        }
    } else {
        PCSpeakerService();

        if (timerCountChain == 8) {
            timerCountChain = 0;
            savedInt8();
        }
    }

    outportb(0x0020, 0x20);
}
#else
/* Called on the audio thread, once per timer period of generated sound. */
void TimerInterruptService(void)
{
    timerCountAdLib++;

    if (AdLibPresent) {
        AdLibService();

        if (timerCountAdLib % (adlibInterruptRate / 140) == 0) PCSpeakerService();
    } else {
        PCSpeakerService();
    }
}
#endif

/*
Program the PIT for the AdLib rate, or 140 Hz without an AdLib.
[ID_SD, SDL_SetIntsPerSec()] [DUKE2, SetupTimerFrequency()]
*/
void SetInterruptRate(void)
{
    register int16 rate;

    if (AdLibPresent) {
        rate = adlibInterruptRate;
    } else {
        rate = 140;
    }

    SetPIT0Value(1192030L / rate);
}

/*
Allow AdLibService() to play music. [ID_SD, SD_MusicOn()]
*/
void StartAdLibPlayback(void)
{
    enableAdLib = true;
#ifdef PLATFORM_SDL
    RecordingResume();
#endif
}

/*
Stop music: clear the rhythm register and key off all nine channels.
[ID_SD, SD_MusicOff()]
[DUKE2, ResetAdLibMusicChannels() and StopMusic_Internal()]
*/
void StopAdLibPlayback(void)
{
    register int16 addr;

#ifdef PLATFORM_SDL
    disable();      /* no key-on between here and enableAdLib = false */
#endif
    SetAdLibRegister(0xbd, 0);

    for (addr = 0; addr < 10; addr++) {
        SetAdLibRegister(addr + 0xb1, 0);
    }

    enableAdLib = false;
#ifdef PLATFORM_SDL
    enable();
    RecordingPause();
#endif
}

/*
Install the timer interrupt handler and set the interrupt rate.
[ID_SD, SD_Startup()] [DUKE2, InstallTimerInterrupt()]
*/
void StartAdLib(void)
{
#ifdef PLATFORM_DOS
    savedInt8 = getvect(8);
    setvect(8, TimerInterruptService);
#endif

    musicTickCount = 0;

    SetInterruptRate();
}

/*
Silence the AdLib and restore the BIOS timer rate and handler.
[ID_SD, SD_Shutdown()] [DUKE2, RestoreTimerInterrupt()]
*/
void StopAdLib(void)
{
    StopAdLibPlayback();
    SetPIT0Value(0);
#ifdef PLATFORM_DOS
    setvect(8, savedInt8);
#endif
}

/*
Start playback of a new piece of music already in memory.
[ID_SD, SD_StartMusic()] [DUKE2, StartMusicPlayback()]
*/
void SwitchMusic(int16 far *music)
{
    StopAdLibPlayback();

    disable();

    if (musicEnabled) {
        musicDataPtr = musicDataHead = music;
        musicDataLength = musicDataLeft = musicLength;
        musicNextDue = 0;
        musicTickCount = 0;
        enableAdLib = true;
    }

    enable();
}

/*
Stop the music (abruptly). [ID_SD, SD_FadeOutMusic()] [DUKE2, StopMusic()]
*/
void StopMusic(void)
{
    if (AdLibPresent) {
        StopAdLibPlayback();
    }
}

/*
Load the music `name` from the group file into musicBuffer and start it.
[DUKE2, PlayMusic()]
*/
void StartMusic(char *name)
{
    FILE *fp;
    dword length;

    if (!AdLibPresent) return;
    if (!musicEnabled) return;

    fp = OpenGroupEntry(name, "rb");
    if (fp == NULL) return;

    StopMusic();

    length = groupEntryLength;
    fread(musicBuffer, 1, length, fp);
    musicLength = length;
    fclose(fp);

    SwitchMusic((int16 far *)musicBuffer);
#ifdef PLATFORM_SDL
    RecordingPlay(name);
#endif
}

/*
Stop the digitized sound (VOC) that is playing; see digisnd.c.
Was sub_2accc; name confidence: high.
*/
void StopDigitizedSound(void)
{
    SB_StopSound();
}

/*
Load the digitized sound `name` from the group file into a newly allocated
buffer, keeping 2500 bytes of the heap free. Record its length in
soundSampleLength[slot]. Return NULL on failure.
Was sub_2acd2; name confidence: high.
*/
void far *LoadDigitizedSound(char *name, int16 slot)
{
    word got;
    byte far *buf;
    dword length;
    dword avail;
    FILE *fp;

    fp = OpenGroupEntry(name, "rb");
    if (fp == NULL) return NULL;

    length = groupEntryLength;
    avail = coreleft();

    if (length + 2500 > avail) {
        fclose(fp);
        return NULL;
    }

    if (length > 0xfffeL) return NULL;

    buf = malloc(length);
    if (buf == NULL) {
        fclose(fp);
        return NULL;
    }

    got = fread(buf, length, 1, fp);
    fclose(fp);

    soundSampleLength[slot] = length;

    return buf;
}

/*
Play a digitized sound. `sample` points past the 32-byte header of a VOC file,
so step back over it, as SB_PlayVoc() expects.
Was sub_2ada6; name confidence: high.
*/
void PlayDigitizedSound(byte huge *sample)
{
    sample -= 32;
    SB_PlayVoc(sample, 1);
}

/*
Start the Sound Blaster driver using the BLASTER environment variable.
[ID_SD, SD_Startup()] [DUKE2, InitSubsystems() calls SB_Init() this way]
*/
void StartSoundBlaster(void)
{
    SB_Init(getenv("BLASTER"));
}
