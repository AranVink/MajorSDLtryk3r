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
 *                    MAJOR STRYKER "3ADE" UNIT (2ADE3-2BA9F)                *
 *                                                                           *
 * Sound Blaster digitized sound driver. Most of this file appears to have   *
 * been copied, with modification, from id Software's "Sound Manager" by     *
 * Jason Blochowiak: the SoundBlaster half of ID_SD.C as it existed around   *
 * Wolfenstein 3-D. The DMA page/address/count tables, the IRQ vector table, *
 * the port scan order and the BLASTER error strings all match id's code     *
 * exactly. The SB Pro mixer handling was left out. The following were       *
 * added:                                                                    *
 *  - IRQs 8-15 (the second PIC) and IRQ 10;                                 *
 *  - a selectable DSP time constant and ADPCM packing;                      *
 *  - an AdLib port that follows the Sound Blaster's (base+8);               *
 *  - a player for Creative Voice (.VOC) files;                              *
 *  - its own copies of getvect(), setvect() and strtol().                   *
 *                                                                           *
 * Unlike the rest of the game, this unit was built with Borland C++ 3.1     *
 * and its optimizer (-O2); it rebuilds byte-identically. Writing it as id   *
 * did (the sbIn/sbOut/sbWriteDelay macros, a volatile huge sbNextSegPtr)    *
 * is what lets the optimizer produce the original code.                     *
 *                                                                           *
 * The original had no prototypes. TryInitSB() reaches                       *
 * DetectAndInitAdLib(), which is defined later, through a far call with a   *
 * fixup, exactly as an undeclared function would.                           *
 *                                                                           *
 * Duke Nukem II (Apogee, 1993) links the same library, "!AGDR13" signature  *
 * string and all, also built with Borland C++ 3.1 -O2. Nikolai Wuttke's     *
 * Duke2Reconstructed rebuilds it as DIGISND.C: the same 32 functions in the *
 * same order, using the same tables. This unit uses that project's function *
 * names, and its variable names wherever id's code has none, so the two     *
 * reconstructions can be read side by side; [DUKE2] marks each function.    *
 * The two builds are not quite identical: Duke II's copy polls the DSP up   *
 * to 50 more times before it stops a sample, and its VOC terminator case    *
 * returns only when a section callback is set.                              *
 *                                                                           *
 * References:                                                               *
 * - [ID_SD]: ID_SD.C from the source release of Wolfenstein 3-D.            *
 *   https://github.com/id-Software/wolf3d/blob/master/WOLFSRC/ID_SD.C       *
 * - [DUKE2]: SRC/DIGISND/SRC/DIGISND.C of Duke2Reconstructed, the Duke      *
 *   Nukem II reconstruction.                                                *
 *   https://github.com/lethal-guitar/Duke2Reconstructed                     *
 * - [VOC]: Creative Voice File format (block types 0-7).                    *
 *****************************************************************************/
/* build: BC31 -ml -c -N- -1- -k- -O2 */
#include "platform.h"
#ifdef PLATFORM_DOS
#include <dos.h>
#endif

#define nil ((void *)0)

/*
CLI_BEGIN and CLI_END keep the end-of-block interrupt out. On Linux that is the
audio thread. VOC_WORD and VOC_LENGTH read a little-endian word and 24-bit length.
*/
#ifdef PLATFORM_DOS
#define CLI_BEGIN       asm pushf; asm cli;
#define CLI_END         asm popf;
#define VOC_WORD(p)     *(word huge *)(p)
#define VOC_LENGTH(p)   0xffffffL & *(dword huge *)p
#else
#define CLI_BEGIN       disable();
#define CLI_END         enable();
#define VOC_WORD(p)     ((word)((p)[0] | (p)[1] << 8))
#define VOC_LENGTH(p)   ((dword)((p)[0] | (p)[1] << 8 | (p)[2] << 16))
#endif

/*
Sound Blaster DSP I/O ports, relative to sbLocation (which holds the base port
minus 200h, so a card at 220h has sbLocation == 20h). [ID_SD]
*/
#define sbReset     0x206
#define sbReadData  0x20a
#define sbWriteCmd  0x20c
#define sbWriteData 0x20c
#define sbWriteStat 0x20c
#define sbDataAvail 0x20e

#define sbOut(n,b)      outportb((n) + sbLocation, b)
#define sbIn(n)         inportb((n) + sbLocation)
#define sbWriteDelay()  while (sbIn(sbWriteStat) & 0x80);

/*
VOC block types handled by PlayNextVocSection(). [VOC]
*/
#define VOC_TERMINATOR  0
#define VOC_SOUND_DATA  1
#define VOC_SOUND_CONT  2
#define VOC_SILENCE     3
#define VOC_REPEAT      6
#define VOC_REPEAT_END  7

#define VOC_MAX_REPEAT  8

/* ---- initialized data (ds:414C-418B) ---- */

/* signature strings, not referenced by the code (ds:414C, 4150) */
char far *sbSignature = "!AGDR13";
char far *sbCopyright = "Digital playback routines, Copyright 1992,1993 by Jason Blochowiak";

#ifdef PLATFORM_DOS
/* AdLib base port; moved to sbLocation+208h once a Sound Blaster is found */
word sbAlAddress = 0x388;

/* PIC mask registers as they were before our IRQ was unmasked [ID_SD] */
byte sbOldIntMask = 0xff;
byte sbOldIntMask2 = 0xff;

/*
DMA channel and its 8237 page, address and count registers, set from the
tables by SetDmaChannel(). Only channels 0, 1 and 3 are usable for 8-bit DMA.
[ID_SD, sbDMA/sbDMAa1-sbDMAa3/sba1Vals-sba3Vals]
*/
byte sbDMA = 1;
byte sbDMAa1 = 0x83;
byte sbDMAa2 = 0x02;
byte sbDMAa3 = 0x03;
byte sba1Vals[4] = {0x87, 0x83, 0x00, 0x82};
byte sba2Vals[4] = {0x00, 0x02, 0x00, 0x06};
byte sba3Vals[4] = {0x01, 0x03, 0x00, 0x07};

/*
DSP single-cycle DMA output commands, by VOC packing method:

Pack | Format         | First block | Continuation
-----|----------------|-------------|-------------
  0  | 8-bit PCM      | 14h         | 14h
  1  | 4-bit ADPCM    | 75h         | 74h
  2  | 2.6-bit ADPCM  | 77h         | 76h
  3  | 2-bit ADPCM    | 17h         | 16h

The first block of an ADPCM stream begins with an uncompressed reference
byte, which the odd-numbered commands consume.
*/
byte sbPlayCmdsRef[4] = {0x14, 0x75, 0x77, 0x17};
byte sbPlayCmds[4]    = {0x14, 0x74, 0x76, 0x16};

/*
Card location, IRQ and interrupt vector. sbIntVectors maps IRQ -> vector
(-1 for unusable IRQs); id's table stops at IRQ 7, this one adds IRQ 10.
[ID_SD]
*/
int16 sbLocation = -1;
int16 sbInterrupt = 7;
int16 sbIntVec = 0x0f;
int16 sbIntVectors[11] = {-1, -1, 0x0a, 0x0b, -1, 0x0d, -1, 0x0f, -1, -1, 0x72};
#endif

/* ---- uninitialized data (ds:726C-72C8) ----
   BC++ 3.1 lays _BSS out in reverse order of definition: AdLibPresent
   ends up last (72C7), sbVocData first (726C). */

int16  AdLibPresent;                          /* AdLib or Sound Blaster; the game */
                                            /* reads these two as bytes [DUKE2] */
int16  SoundBlasterPresent;
char far *sndParseEnvError;
int16  sndInitialized;
void (far *sbSoundFinishedCallback)(void);
void (far *sbNewVocSectionCallback)(int16 type, dword length, byte huge *data);
#ifdef PLATFORM_DOS
byte sbIntMask;
byte sbIntMask2;                            /* our bit(s) in each PIC's mask */
void interrupt (far *sbOldIntHand)(void);   /* [ID_SD] */
#endif
int16  sbCodecType;                           /* VOC packing of the current sample */
byte sbTimeValue;                           /* DSP time constant in effect */
int16  sbSamplePlaying;                       /* [ID_SD] */
volatile byte huge *sbNextSegPtr;           /* [ID_SD] */
dword sbNextSegLen;                         /* [ID_SD] */
int16  sbVocRepeatIndex;
byte huge *sbVocToRepeat[VOC_MAX_REPEAT];
int16  sbVocRepeatCounts[VOC_MAX_REPEAT];     /* repeat loop stack */
int16  sbVocPlaying;
byte huge *sbVocData;                       /* next VOC block to play */

#ifdef PLATFORM_DOS
/*
Private copy of Borland's getvect(): return the handler for interrupt
`vector`. [DUKE2]
*/
void interrupt (far *SNDLIB_getvect(int16 vector))(void)
{
    _AH = 0x35;
    _AL = vector;
    geninterrupt(0x21);
asm xchg ax,bx
    return MK_FP(_ES, _AX);
}

/*
Private copy of Borland's setvect(): install `isr` as the handler for
interrupt `vector`. [DUKE2]
*/
void SNDLIB_setvect(int16 vector, void interrupt (far *isr)(void))
{
    _AH = 0x25;
    _AL = vector;
    __emit__(0x1e);             /* push ds */
    __emit__(0xc5, 0x56, 0x08); /* lds dx,[bp+8] */
    geninterrupt(0x21);
    __emit__(0x1f);             /* pop ds */
}

/*
Save both PIC masks and unmask the Sound Blaster's IRQ. For IRQs 8-15, also
unmask the cascade input (IRQ 2) on the first PIC.
[ID_SD, SDL_SBPlaySample()] [DUKE2]
*/
void EnableSbInterrupts(void)
{
    sbOldIntMask = inportb(0x21);
    outportb(0x21, sbOldIntMask & ~sbIntMask);
    if (sbInterrupt >= 8) {
        sbOldIntMask2 = inportb(0xa1);
        outportb(0xa1, sbOldIntMask2 & ~sbIntMask2);
    }
}

/*
Return the Sound Blaster's PIC mask bits to the state EnableSbInterrupts()
saved. [ID_SD, SDL_SBStopSample()] [DUKE2]
*/
void DisableSbInterrupts(void)
{
    byte is;

    is = inportb(0x21);
    if (sbOldIntMask & sbIntMask) is |= sbIntMask;
    else is &= ~sbIntMask;
    outportb(0x21, is);
    if (sbInterrupt >= 8) {
        is = inportb(0xa1);
        if (sbOldIntMask2 & sbIntMask2) is |= sbIntMask2;
        else is &= ~sbIntMask2;
        outportb(0xa1, is);
    }
}

/*
Send a DSP command followed by a 16-bit parameter, low byte first, waiting
for the write buffer to be ready before each byte. id writes this sequence
inline after programming the DMA controller. [ID_SD, SDL_SBPlaySeg()] [DUKE2]
*/
void OutputCommand(byte command, word value)
{
    sbWriteDelay();
    sbOut(sbWriteCmd, command);
    sbWriteDelay();
    sbOut(sbWriteData, value);
    sbWriteDelay();
    sbOut(sbWriteData, value >> 8);
}
#endif

/*
Halt DSP DMA, restore the PIC mask and call the sample-done hook (which is
how VOC playback chains to its next block).
[ID_SD, SDL_SBStopSample()] [DUKE2]
*/
#ifdef PLATFORM_DOS
void StopSbSound_Private(void)
{
asm pushf
asm cli
    if (sbSamplePlaying) {
        sbSamplePlaying = 0;
        sbWriteDelay();
        sbOut(sbWriteCmd, 0xd0);    /* turn off DSP DMA */
        DisableSbInterrupts();
        if (sbSoundFinishedCallback) sbSoundFinishedCallback();
    }
asm popf
}
#else
void StopSbSound_Private(void)
{
    disable();
    if (sbSamplePlaying) {
        sbSamplePlaying = 0;
        SoundStopBlock();
        if (sbSoundFinishedCallback) sbSoundFinishedCallback();
    }
    enable();
}
#endif

#ifdef PLATFORM_DOS
/*
Program the DMA controller for as much of `data` as fits before the next 64K
physical page boundary, and start the DSP. `first` selects the
reference-byte variant of the play command. Return the number of bytes
queued. [ID_SD, SDL_SBPlaySeg()] [DUKE2]
*/
dword SubmitSampleChunk(volatile byte huge *data, dword length, int16 first)
{
    word datapage;
    dword dataofs;
    dword uselen;

    uselen = length;
    datapage = FP_SEG(data) >> 12;
    dataofs = (word)(((FP_SEG(data) & 0xfff) << 4) + FP_OFF(data));
    if (dataofs >= 0x10000L) {
        datapage++;
        dataofs -= 0x10000L;
    }
    if (dataofs + uselen > 0x10000L) uselen = 0x10000L - dataofs;
    uselen--;

asm pushf
asm cli
    outportb(0x0a, sbDMA | 4);                  /* mask off DMA on channel sbDMA */
    outportb(0x0c, 0);                          /* clear byte ptr flip-flop to lower byte */
    outportb(0x0b, 0x49);                       /* set transfer mode for D/A conv */
    outportb(sbDMAa2, (byte)dataofs);           /* give LSB of address */
    outportb(sbDMAa2, (byte)(dataofs >> 8));    /* give MSB of address */
    outportb(sbDMAa1, (byte)datapage);          /* give page of address */
    outportb(sbDMAa3, (byte)uselen);            /* give LSB of length */
    outportb(sbDMAa3, (byte)(uselen >> 8));     /* give MSB of length */
    outportb(0x0a, sbDMA);                      /* re-enable DMA on channel sbDMA */
    OutputCommand(first ? sbPlayCmdsRef[sbCodecType] : sbPlayCmds[sbCodecType],
        uselen);
asm popf
    return uselen + 1;
}

/*
Sound Blaster interrupt handler, called at the end of each DMA transfer.
Queue the next segment of the sample, or stop if none is left.
[ID_SD, SDL_SBService()] [DUKE2]
*/
void interrupt SBService(void)
{
    dword used;

    inportb(sbLocation + sbDataAvail);  /* acknowledge interrupt to SB */
    if (sbNextSegPtr) {
        used = SubmitSampleChunk(sbNextSegPtr, sbNextSegLen, 0);
        if (sbNextSegLen <= used) sbNextSegPtr = 0;
        else {
            sbNextSegPtr += used;
            sbNextSegLen -= used;
        }
    } else StopSbSound_Private();
    outportb(0x20, 0x20);               /* acknowledge interrupt to PIC(s) */
    if (sbInterrupt >= 8) outportb(0xa0, 0x20);
}
#else
/*
Called on the audio thread at the end of each block. The model plays a sample
as one block, whatever its length, so there is no next segment to queue.
*/
void SBService(void)
{
    StopSbSound_Private();
}
#endif

/*
Set the DSP time constant (DSP command 40h). id sets this once, for a fixed
7 kHz, in SDL_StartSB(). [ID_SD, SDL_StartSB()] [DUKE2]
*/
#ifdef PLATFORM_DOS
void SetTimeConstant(byte timevalue)
{
asm pushf
asm cli
    sbTimeValue = timevalue;
    sbWriteDelay();
    sbOut(sbWriteCmd, 0x40);
    sbWriteDelay();
    sbOut(sbWriteData, timevalue);
asm popf
}
#else
void SetTimeConstant(byte timevalue)
{
    sbTimeValue = timevalue;    /* passed along with each block */
}
#endif

/*
Convert a sample rate in Hz to a DSP time constant.
[ID_SD, SDL_StartSB(): timevalue = 256 - (1000000 / 7000)] [DUKE2]
*/
byte ComputeTimeValue(int32 rate)
{
    byte timevalue;

    timevalue = 256 - 1000000L / rate;
    return timevalue;
}

/*
Start playback of `len` bytes of sample data at time constant `timevalue`,
stored with packing method `pack`. Segments after the first are queued in
sbNextSegPtr/sbNextSegLen for SBService(). [ID_SD, SDL_SBPlaySample()] [DUKE2]
*/
#ifdef PLATFORM_DOS
void PlaySample_Private(byte huge *data, byte timevalue, int16 pack, int16 first, dword len)
{
    dword used;

    StopSbSound_Private();
    SetTimeConstant(timevalue);
asm pushf
asm cli
    sbCodecType = pack;
    used = SubmitSampleChunk(data, len, first);
    if (len <= used) sbNextSegPtr = 0;
    else {
        sbNextSegPtr = data + used;
        sbNextSegLen = len - used;
    }
    sbSamplePlaying = 1;
    EnableSbInterrupts();
asm popf
}
#else
void PlaySample_Private(byte *data, byte timevalue, int16 pack, int16 first, dword len)
{
    StopSbSound_Private();
    disable();
    SetTimeConstant(timevalue);
    sbCodecType = pack;
    SoundPlayBlock(data, len, timevalue, pack, first);
    sbSamplePlaying = 1;
    enable();
}
#endif

/*
Play raw unsigned 8-bit samples at `rate` Hz. [DUKE2]
*/
void SB_PlaySample(byte huge *data, int32 rate, dword len)
{
    PlaySample_Private(data, ComputeTimeValue(rate), 0, 1, len);
}

/*
Have the DSP produce `length` samples of silence (DSP command 80h). The
interrupt at the end works like that of a sample. [VOC, block type 3] [DUKE2]
*/
#ifdef PLATFORM_DOS
void PlaySilence_Private(byte timevalue, int32 length)
{
asm pushf
asm cli
    SetTimeConstant(timevalue);
    OutputCommand(0x80, length);
    sbSamplePlaying = 1;
    EnableSbInterrupts();
asm popf
}
#else
void PlaySilence_Private(byte timevalue, int32 length)
{
    disable();
    SetTimeConstant(timevalue);
    SoundPlaySilence((word)length + 1, timevalue);
    sbSamplePlaying = 1;
    enable();
}
#endif

/*
Play `length` samples of silence at `rate` Hz. [DUKE2]
*/
void SB_PlaySilence(int32 rate, int32 length)
{
    PlaySilence_Private(ComputeTimeValue(rate), length);
}

/*
Return true while a sample (or silence) is playing. [DUKE2]
*/
int16 SB_IsSamplePlaying(void)
{
    return sbSamplePlaying;
}

/*
Set the function StopSbSound_Private() calls when a sample ends. [DUKE2]
*/
void SB_SetSoundFinishedCallback(void (far *hook)(void))
{
    CLI_BEGIN
    sbSoundFinishedCallback = hook;
    CLI_END
}

/*
Stop any VOC playback and reset the player's state. [DUKE2]
*/
void SB_StopSound(void)
{
    SB_SetSoundFinishedCallback(0L);
    StopSbSound_Private();
    CLI_BEGIN
    sbVocData = 0;
    sbVocPlaying = 0;
    sbVocRepeatIndex = 0;
    CLI_END
}

/*
Interpret VOC blocks from sbVocData until one produces sound (or silence),
then return. This is also the sample-done hook during VOC playback, so each
block's end interrupt starts the next one. Each block header is a type byte
followed by a 24-bit length:

Type | Block         | Body
-----|---------------|---------------------------------------------
  0  | Terminator    | (no length)
  1  | Sound data    | time constant, pack method, samples
  2  | Sound continue| samples, same format as the previous block
  3  | Silence       | word length, time constant
  6  | Repeat start  | word count (FFFFh = endless)
  7  | Repeat end    | (empty)
other| (skipped)     |

The block hook, if set, sees every block before it is handled. [VOC] [DUKE2]
*/
void PlayNextVocSection(void)
{
    dword length;
    register int16 more;
    register int16 type;

    do {
        more = 0;
        type = *sbVocData;
        sbVocData++;
        if (type == VOC_TERMINATOR) {
            SB_StopSound();
            if (sbNewVocSectionCallback) sbNewVocSectionCallback(type, 0L, 0L);
            return;
        }
        length = VOC_LENGTH(sbVocData);
        sbVocData += 3;
        if (sbNewVocSectionCallback) sbNewVocSectionCallback(type, length, sbVocData);
        switch (type) {
        case VOC_SOUND_DATA:
            PlaySample_Private(sbVocData + 2, sbVocData[0], sbVocData[1], 1, length + -2);
            break;
        case VOC_SOUND_CONT:
            PlaySample_Private(sbVocData, sbTimeValue, sbCodecType, 0, length);
            break;
        case VOC_SILENCE:
            PlaySilence_Private(sbVocData[2], VOC_WORD(sbVocData));
            break;
        case VOC_REPEAT:
            if (sbVocRepeatIndex < VOC_MAX_REPEAT) {
                sbVocToRepeat[sbVocRepeatIndex] = sbVocData + length;
                sbVocRepeatCounts[sbVocRepeatIndex] = VOC_WORD(sbVocData);
            }
            sbVocRepeatIndex++;
            more = 1;
            break;
        case VOC_REPEAT_END:
            if (sbVocRepeatIndex == 0) break;
            sbVocRepeatIndex--;
            if (sbVocRepeatIndex < VOC_MAX_REPEAT && sbVocRepeatCounts[sbVocRepeatIndex]-- != 0) {
                sbVocData = sbVocToRepeat[sbVocRepeatIndex];
                length = 0;
                sbVocRepeatIndex++;
            }
            more = 1;
            break;
        default:
            more = 1;
        }
        sbVocData += length;
    } while (more);
}

/*
Start playing a VOC image. If `header` is true, `voc` points at the file
header ("Creative Voice File\x1a"), whose word at 14h gives the offset of the
first block. Otherwise it points straight at a block. [VOC] [DUKE2]
*/
void SB_PlayVoc(byte huge *voc, int16 header)
{
    if (header) voc += VOC_WORD(voc + 0x14);
    SB_StopSound();
    SB_SetSoundFinishedCallback(PlayNextVocSection);
    CLI_BEGIN
    sbVocData = voc;
    sbVocPlaying = 1;
    PlayNextVocSection();
    CLI_END
}

/*
Return true while a VOC is playing. [DUKE2]
*/
int16 SB_IsVocPlaying(void)
{
    return sbVocPlaying;
}

/*
Set the function PlayNextVocSection() calls for each block it reads. [DUKE2]
*/
void SB_SetNewVocSectionCallback(void (far *hook)(int16 type, dword length, byte huge *data))
{
    CLI_BEGIN
    sbNewVocSectionCallback = hook;
    CLI_END
}

#ifdef PLATFORM_DOS
/*
Check for a Sound Blaster at base port 200h + (`port` << 4): reset the DSP and
wait for it to answer AAh. Unlike id's version, an AdLib at base+8 must be
found first; on success sbAlAddress stays there. [ID_SD, SDL_CheckSB()] [DUKE2]
*/
int16 TryInitSB(int16 port)
{
    register int16 i;
    register word originalAddress = sbAlAddress;

    sbLocation = port << 4;
    sbAlAddress = sbLocation + 0x208;
    if (!DetectAndInitAdLib()) {
        sbAlAddress = originalAddress;
        sbLocation = -1;
        return 0;
    }
    sbOut(sbReset, 1);                  /* reset the DSP */
asm mov dx,[sbAlAddress]                     /* wait > 4 us */
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
    sbOut(sbReset, 0);                  /* turn off DSP reset */
asm mov dx,[sbAlAddress]                     /* wait > 100 us */
asm mov cx,100
usecloop:
asm in al,dx
asm loop usecloop
    for (i = 0; i < 100; i++) {
        if (sbIn(sbDataAvail) & 0x80) {         /* data available? */
            if (sbIn(sbReadData) == 0xaa) return 1;     /* it matches */
            else goto notsb;                        /* id: sbLocation = -1; return(false); */
        }
    }
notsb:
    sbLocation = -1;
    sbAlAddress = originalAddress;
    return 0;
}

/*
Look for a Sound Blaster. A `port` of -1 scans: first 2 (220h), then 4
(240h), then 1-6. A `port` of 0 means the default, 2. Any other value is
checked directly. [ID_SD, SDL_DetectSoundBlaster()] [DUKE2]
*/
int16 DetectSoundBlaster(int16 port)
{
    register int16 i;

    if (port == 0) port = 2;
    if (port == -1) {
        if (TryInitSB(2)) return 1;
        if (TryInitSB(4)) return 1;
        for (i = 1; i <= 6; i++) {
            if (i == 2 || i == 4) continue;
            if (TryInitSB(i)) return 1;
        }
        return 0;
    }
    return TryInitSB(port);
}

/*
Select the DMA channel and look up its 8237 registers. Unlike id's version,
this one does not range-check `channel`. [ID_SD, SDL_SBSetDMA()] [DUKE2]
*/
void SetDmaChannel(byte channel)
{
asm pushf
asm cli
    sbDMA = channel;
    sbDMAa1 = sba1Vals[channel];
    sbDMAa2 = sba2Vals[channel];
    sbDMAa3 = sba3Vals[channel];
asm popf
}

/*
Install SBService() on the Sound Blaster's interrupt vector, compute the PIC
mask bits and turn on the DSP speaker (DSP command D1h). sbIntMask2 is the
cascade input, IRQ 2. [ID_SD, SDL_StartSB()] [DUKE2]
*/
void InitSoundBlaster(void)
{
    sbIntVec = sbIntVectors[sbInterrupt];
    sbIntMask = 1 << (sbInterrupt & 7);
    sbIntMask2 = 1 << 2;
    sbOldIntHand = SNDLIB_getvect(sbIntVec);
    SNDLIB_setvect(sbIntVec, SBService);
asm pushf
asm cli
    sbWriteDelay();
    sbOut(sbWriteCmd, 0xd1);    /* turn on DSP speaker */
asm popf
}

/*
Stop all playback and put the old interrupt handler back.
[ID_SD, SDL_ShutSB()] [DUKE2]
*/
void ShutdownSoundBlaster(void)
{
    SB_StopSound();
    SNDLIB_setvect(sbIntVec, sbOldIntHand);
}

/*
Write `data` to the OPL2 `addr` at sbAlAddress. This is the game's
SetAdLibRegister(), except that it uses the movable sbAlAddress and reaches the
data port with inc dx. [ID_SD, alOut()] [DUKE2]
*/
void WriteSBAdLibReg(byte addr, byte data)
{
asm pushf
asm cli
asm mov dx,[sbAlAddress]
asm mov al,[addr]
asm out dx,al
asm in al,dx        /* 6 `in` instructions for a 3.4 us delay */
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm inc dx
asm mov al,[data]
asm out dx,al
asm popf
asm dec dx
asm in al,dx        /* 35 `in` instructions for a 23.5 us delay */
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
asm in al,dx
}

/*
Detect and reset the AdLib at sbAlAddress by checking that its OPL2 timer 1
runs. Same as DetectAdLib() in Cosmore's GAME2, but using the movable port
and an inline 100-`in` wait instead of WaitWallclock().

Bit Pattern | Interpretation (04h)
------------|---------------
x1xxxxxx    | Enable T1 MASK
xx1xxxxx    | Enable T2 MASK
xxxxxx0x    | Disable T2 START
xxxxxxx0    | Disable T1 START
1xxxxxxx    | Reset IRQ/FLAG bits (must be set in isolation!)

[ID_SD, SDL_DetectAdLib()] [DUKE2]
*/
int16 DetectAndInitAdLib(void)
{
    byte oplstatus1, oplstatus2;
    int16 addr;

    WriteSBAdLibReg(0x04, 0x60);  /* mask off and disable both timers */
    WriteSBAdLibReg(0x04, 0x80);  /* reset timer flags */
    oplstatus1 = inportb(sbAlAddress);
    WriteSBAdLibReg(0x02, 0xff);  /* timer 1 preset */
    WriteSBAdLibReg(0x04, 0x21);  /* start timer 1 */
asm mov dx,[sbAlAddress]             /* wait > 80 us */
asm mov cx,100
usecloop:
asm in al,dx
asm loop usecloop
    oplstatus2 = inportb(sbAlAddress);
    WriteSBAdLibReg(0x04, 0x60);
    WriteSBAdLibReg(0x04, 0x80);
    /* T1 FLAG (but not T2) must have come on */
    if ((oplstatus1 & 0xe0) == 0 && (oplstatus2 & 0xe0) == 0xc0) {
        for (addr = 0x01; addr <= 0xf5; addr++) WriteSBAdLibReg(addr, 0);
        WriteSBAdLibReg(0x01, 0x20);  /* enable WSE */
        WriteSBAdLibReg(0x08, 0);     /* disable CSM, NOTE_SEL = 0 */
        return 1;
    }
    return 0;
}

/*
Minimal strtol(): parse digits in `base` (up to 16) from `s`, storing a
pointer to the first unparsed character in *end. No sign or whitespace
handling. [ID_SD, SD_Startup() calls the RTL's strtol() instead] [DUKE2]
*/
int32 SNDLIB_strtol(char far *s, char far * far *end, int16 base)
{
    int32 value;
    register int16 digit;
    register int16 radix = base;
    char c;

    value = 0;
    while (*s) {
        c = *s;
        if (c >= '0' && c <= '9') digit = c - '0';
        else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
        else break;
        value *= radix;
        value += digit;
        s++;
    }
    if (end) *end = s;
    return value;
}

/*
Parse a BLASTER environment string such as "A220 I7 D1 T3". A, I and D set
the port, IRQ and DMA channel; other fields are skipped. Return the port
setting for DetectSoundBlaster() (-1 if there was no A field). On a bad value,
set sndParseEnvError and return -1. id's code calls Quit() with these same
messages instead. [ID_SD, SD_Startup()] [DUKE2]
*/
int16 ParseBlasterConfig(char far *env)
{
    int32 temp;
    register int16 port = -1;
    char c;

    while (*env) {
        while (*env == ' ' || *env == '\t') env++;
        c = *env;
        if (c >= 'a' && c <= 'z') c += 'A' - 'a';
        switch (c) {
        case 'A':
            temp = SNDLIB_strtol(env + 1, &env, 16);
            if (temp >= 0x210 && temp <= 0x260 && !(temp & 0x00f))
                port = (temp - 0x200) >> 4;
            else {
                sndParseEnvError = "Unsupported address value";
                return -1;
            }
            break;
        case 'I':
            temp = SNDLIB_strtol(env + 1, &env, 10);
            if (temp >= 0 && temp <= 10 && sbIntVectors[temp] != -1) {
                sbInterrupt = temp;
                sbIntVec = sbIntVectors[temp];
            } else {
                sndParseEnvError = "Unsupported interrupt value";
                return -1;
            }
            break;
        case 'D':
            temp = SNDLIB_strtol(env + 1, &env, 10);
            if (temp == 0 || temp == 1 || temp == 3)
                SetDmaChannel(temp);
            else {
                sndParseEnvError = "Unsupported DMA channel";
                return -1;
            }
            break;
        default:
            while (*env && *env != ' ' && *env != '\t') env++;
        }
    }
    return port;
}
#endif

/*
Perform all startup tasks for digitized sound. Look for an AdLib, then, using
the BLASTER string `blaster` (may be NULL), for a Sound Blaster, and hook its
interrupt. Return an error message, or NULL. [ID_SD, SD_Startup()] [DUKE2]
*/
#ifdef PLATFORM_DOS
char far *SB_Init(char far *blaster)
{
    int16 port;

    if (sndInitialized) return 0;
    sbSoundFinishedCallback = 0;
    sbNewVocSectionCallback = 0;
    if (DetectAndInitAdLib()) AdLibPresent = 1;
    port = -1;
    if (blaster) {
        port = ParseBlasterConfig(blaster);
        if (sndParseEnvError) return sndParseEnvError;
    }
    SoundBlasterPresent = DetectSoundBlaster(port);
    if (SoundBlasterPresent) {
        AdLibPresent = 1;
        InitSoundBlaster();
    }
    sndInitialized = 1;
    return 0;
}
#else
char *SB_Init(char *blaster)
{
    (void)blaster;
    if (sndInitialized) return 0;
    sbSoundFinishedCallback = 0;
    sbNewVocSectionCallback = 0;
    if (SoundOpen()) AdLibPresent = SoundBlasterPresent = 1;
    sndInitialized = 1;
    return 0;
}
#endif

/*
Perform all shutdown tasks for digitized sound. [ID_SD, SD_Shutdown()] [DUKE2]
*/
void SB_Shutdown(void)
{
    if (sndInitialized) {
#ifdef PLATFORM_DOS
        if (SoundBlasterPresent) ShutdownSoundBlaster();
#else
        SB_StopSound();
#endif
        AdLibPresent = SoundBlasterPresent = 0;
        sndInitialized = 0;
    }
}
