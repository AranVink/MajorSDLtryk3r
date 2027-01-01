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
 * STRYKORE shared declarations.
 * Addresses are segment:offset in STRYKER_UNPACKED.EXE (load segment 0) or
 * ds:offset in DGROUP (segment 2EC1).
 */
#ifndef STRYKER_H
#define STRYKER_H

#include "platform.h"

#ifdef PLATFORM_DOS
#include <stdio.h>
#include <dos.h>
#ifndef UNIT3   /* 2D41 calls atol/malloc undeclared */
#include <stdlib.h>
#include <alloc.h>
#endif
#include <string.h>
#endif

typedef unsigned char bbool;

/*
 * The original's C units did not all see the same prototypes, which shows in
 * how they push arguments. LOOSE_PROTOTYPES marks what each unit must see on
 * DOS; elsewhere every unit gets the full prototype.
 */
#ifdef PLATFORM_DOS
#define LOOSE_PROTOTYPES
#define TOGGLE_DRAW_PAGE()  ToggleDrawPage(drawPageNumber)
#else
#define TOGGLE_DRAW_PAGE()  ToggleDrawPage()
#endif

#define false 0
#define true  1

/* ---- globals (DGROUP) ---- */
extern int16  drawPageNumber;     /* ds:0104 */
extern word drawPageOffset;     /* ds:0124, 0 or 2000h */
extern int16  gameTickCount;      /* ds:0B26, incremented by the timer ISR */

/* module 1135, unit1.c */
extern byte far *fullscreenImage;       /* ds:5A9E 4 planes x 8000 bytes */
extern byte far *fontBackground;        /* ds:670A [g_670a, high]:
                                           fontback.dr1: 40x25 8x8 tiles
                                           behind text */
extern byte far *fontTiles;             /* ds:4858 8x8 font glyphs */
extern byte far *mapData;               /* ds:4C7C [g_4c7c, high]: map, two
                                           layers, 2 x 16764 bytes
                                           (farcalloc'd 33528) */
extern byte far *introTiles;            /* ds:486A [g_486a, medium]: 38400
                                           bytes: xmsk.dr1, xintro.dr1 and
                                           the ending images */
extern byte far *actors2Tiles;          /* ds:484C [g_484c, high]:
                                           actors2.drN masked tiles, 38400
                                           bytes (sprites 400..799) */
extern byte far *actors3Tiles;          /* ds:4850 [g_4850, high]:
                                           actors3.drN masked tiles, 28800
                                           bytes (sprites 800..) */
extern byte far *maskedTiles;           /* ds:598A [g_598a, high]: masked
                                           map tiles (level header name 1),
                                           38400 bytes */
extern char *loadedMaskedTilesName;     /* ds:014A [g_014a, high]: name of
                                           the loaded masked map tiles */
extern char *currentTileset;            /* ds:0152 */
extern char *loadedTileset2Name;        /* ds:015A [g_015a, medium]: name of
                                           the loaded second EGA tile set */
extern char *levelMusicName;            /* ds:016A [g_016a, high]: music
                                           file of the level (level header
                                           name 6) */
extern char *levelName7;                /* ds:0172 [g_0172, low]: copy of
                                           level header name 7, never read */
/* level header names, 12 chars each */
extern char *headerMaskedTilesName;     /* ds:0BDE [g_0bde, high]: level
                                           header name 1: masked map tiles
                                           (maskedTiles) */
extern char *headerTilesetName;         /* ds:0BE6 [g_0be6, medium]: level
                                           header name 2: tileset */
extern char *headerTileset2Name;        /* ds:0BEE [g_0bee, medium]: level
                                           header name 3: second EGA tile
                                           set (LoadTilesToEGA2) */
extern char *headerName4;               /* ds:0BF6 [g_0bf6, low]: level
                                           header name 4, never read */
extern char *headerName5;               /* ds:0BFE [g_0bfe, low]: level
                                           header name 5, never read */
extern char *headerMusicName;           /* ds:0C06 [g_0c06, high]: level
                                           header name 6: music */
extern char *headerName7;               /* ds:0C0E [g_0c0e, low]: level
                                           header name 7 (copied to
                                           levelName7) */
extern char *levelNames[];              /* ds:0B4A */
extern byte levelNum;                   /* ds:01AE */
extern int16 mapHeight;                   /* ds:0148 [g_0148, high]: map
                                           height in rows (16764 / mapWidth
                                           + 1) */
extern word mapEnemyCount;              /* ds:00C8 [g_00c8, medium]: enemies
                                           in the map, count / 3 (KILL RATIO
                                           default) */
extern word levelFlags;                 /* ds:4848 [g_4848, high]: level
                                           header flag bits
                                           (bossLevelFlagBit,
                                           lightningFlagBit, ...) */
extern word levelHeaderByte2;           /* ds:484A [g_484a, medium]: second
                                           level header byte, never read */
extern byte tileAttributes[];           /* ds:4C88 [g_4c88, high]: tile
                                           attribute bytes, 480 (from the
                                           level file) */
extern byte episode;                    /* ds:00C4 1..3, selects *.drN files */
extern byte isLogoEnabled;              /* ds:0094 [g_0094, medium]: show
                                           the Apogee logo at startup */
extern byte isStartupAborted;           /* ds:0096 [g_0096, high]: set when
                                           no EGA card is found: skip the
                                           game and the exit text */
int16  IsVideoModeEGA(void);              /* 2D41: INT 10h AH=0Fh, mode == 0Dh */
void LoadDigitizedSounds(void);                   /* 2D41 */
void SetVideoMode(int16 mode);            /* 0000:0211 */
extern EGA_PTR egaMemory;               /* ds:4E7C [g_4e7c, high]: A000:0000 */
extern EGA_PTR egaTileMem;              /* ds:6674 A000:4000 */

/* keyboard (module 1135) */
#define SCANCODE_ESC   0x01
#define SCANCODE_1     0x02
#define SCANCODE_2     0x03
#define SCANCODE_3     0x04
#define SCANCODE_4     0x05
#define SCANCODE_5     0x06
#define SCANCODE_6     0x07
#define SCANCODE_ENTER 0x1c
#define SCANCODE_J     0x24
#define SCANCODE_B     0x30
#define SCANCODE_SPACE 0x39
#define SCANCODE_LSHIFT 0x2a
#define SCANCODE_RSHIFT 0x36
#define SCANCODE_BACKSPACE 0x0e
#define SCANCODE_Q         0x10
#define SCANCODE_E         0x12
#define SCANCODE_P         0x19
#define SCANCODE_S         0x1f
#define SCANCODE_Y         0x15
#define SCANCODE_C         0x2e
#define SCANCODE_N         0x31
#define SCANCODE_M         0x32
#define SCANCODE_F1        0x3b
#define SCANCODE_F10       0x44
#define SCANCODE_F11       0x57
#define SCANCODE_F12       0x58
#define DEMO_STATE_PLAY 2
extern word demoState;                  /* ds:0760 */
extern byte isDemoInterrupted;          /* ds:00CD */
extern byte isShiftDown;                /* ds:0B32 */
extern int16  spinnerFrame;               /* ds:00BE */
extern int16 invulnerableTime;            /* ds:0C22 [g_0c22, medium]: frames
                                           of blinking invulnerability; 0 =
                                           vulnerable */
extern int16 deathState;                  /* ds:0C26 [g_0c26, high]: 0 =
                                           alive, 2 = hit, 3 = exploding, 1
                                           = respawning, >= 10 = game over */
extern int16 playerX;                     /* ds:0C1A [g_0c1a, high]: player x */
extern int16 playerY;                     /* ds:0C1C [g_0c1c, high]: player y */
extern byte logoShiftY;                 /* ds:0B33 [g_0b33, medium]: Apogee
                                           logo sprites shifted up by this */
extern byte logoSpriteX[];              /* ds:0B34 [g_0b34, medium]: Apogee
                                           logo sprite x (11 entries) */
extern byte logoSpriteY[];              /* ds:0B3F [g_0b3f, medium]: Apogee
                                           logo sprite y (11 entries) */
extern byte isNorthKeyDown;             /* ds:5A44 */
extern byte isSouthKeyDown;             /* ds:66F1 */
extern byte isWestKeyDown;              /* ds:6716 */
extern byte isEastKeyDown;              /* ds:676F */
extern byte isBombKeyDown;              /* ds:670E */
extern byte isFireKeyDown;              /* ds:66F3 */
extern byte isKeyG;                     /* ds:4C74 */
extern byte isKeyO;                     /* ds:4C86 */
extern byte isKeyD;                     /* ds:4C62 */
extern byte isKeyTab;                   /* ds:0B2A */
extern byte isKeyBackspace;             /* ds:0B2B */
extern byte isKeyH;                     /* ds:0B2C */
extern byte isKeyS;                     /* ds:0B2D */
extern byte isKeyA;                     /* ds:0B2E */
extern byte isKeyD2;                    /* ds:0B2F */
extern byte isKeyG2;                    /* ds:0B30 */
extern byte isKeyJ;                     /* ds:0B31 */
extern byte isCheatModeOn;              /* ds:0095 [g_0095, medium]: toggled
                                           by the cheat keys (" CHEAT MODE
                                           ON/OFF ") */
extern byte isShareware;                /* ds:00BA [g_00ba, medium]: never
                                           set: shareware build (no episodes
                                           2/3, no cheats, previews shown) */
extern byte cheatCodeStep;              /* ds:00F0 [g_00f0, medium]:
                                           progress of the first cheat code;
                                           10 = cheats unlocked, 20 = done */
extern byte cheatCode2Step;             /* ds:00F1 [g_00f1, medium]:
                                           progress of the second cheat code
                                           (4 = complete) */
extern byte isCheatAllowed;             /* ds:00F2 [g_00f2, medium]: cheats
                                           allowed */
extern char keyNames[][6];              /* ds:087E "NULL", ... */
extern byte scancodeNorth;              /* ds:0B1E */
extern byte scancodeSouth;              /* ds:0B1F */
extern byte scancodeWest;               /* ds:0B20 */
extern byte scancodeEast;               /* ds:0B21 */
extern byte scancodeFire;               /* ds:0B22 */
extern byte scancodeBomb;               /* ds:0B23 */
extern byte lastScancode;               /* ds:4FFC */
extern byte isJoystickReady;            /* ds:66F0 */
void DrawTextFrame(int16, int16, int16, int16, int16, int16, int16);
byte WaitSpinner(int16, int16, int16);

/* joystick (module 1135) */
#define JOYSTICK_A 1
#define JOYSTICK_B 2
typedef struct {
    word unknown;
    word button1;
    word button2;
} JoystickState;
extern byte cmdNorth;                   /* ds:4AB2 */
extern byte cmdSouth;                   /* ds:4C75 */
extern byte cmdWest;                    /* ds:4C87 */
extern byte cmdEast;                    /* ds:4FFB */
extern int16  joystickBandRight[];        /* ds:4C68 */
extern int16  joystickBandBottom[];       /* ds:4C6E */
extern int16  joystickBandLeft[];         /* ds:4EEA */
extern int16  joystickBandTop[];          /* ds:4EF0 */
extern word joystickBtn1Bombs;          /* ds:5994 */
extern byte cmdFire;                    /* ds:4C76 */
extern byte cmdBomb;                    /* ds:4C80 */
void WaitSpinnerRow(int16 row, int16 x, int16 y);

/* PC speaker sound (module 1135) */
#define END_SOUND 0xffff
extern byte isSoundEnabled;             /* ds:0874 */
extern word soundCursor;                /* ds:0B28 */
extern byte soundPriority[];            /* ds:3A79 */
extern byte isNewSound;                 /* ds:4838 */
extern byte activeSoundIndex;           /* ds:4840 */
extern byte enableSpeaker;              /* ds:5061 */
extern word far *soundDataPtr[];        /* ds:6532 */
extern byte activeSoundPriority;        /* ds:6B48 */
extern word far *soundData1;            /* ds:510E drsound.snd */
extern word far *soundData2;            /* ds:4A54 drsound2.snd */
extern byte soundFilePriority[];        /* ds:4752 [g_4752, medium]:
                                           priority byte of each PC speaker
                                           sound from drsound*.snd, never
                                           read */
#ifdef PLATFORM_DOS
extern void interrupt (*savedInt9)(void); /* ds:4860 */
#endif
extern byte far *statusFontTiles;       /* ds:4AAE [g_4aae, high]:
                                           status-bar font tiles */
void pascal LoadSoundData(char *entry_name);
void pascal LoadSoundData2(char *entry_name);

/* music / timer (module 3A9C) */
extern word  musicEnabled;              /* ds:01A6 option: music on */
extern word  adlibInterruptRate;        /* ds:413C timer Hz while AdLib runs */
extern byte  far *musicBuffer;          /* ds:4C64 */
extern dword groupEntryLength;          /* ds:70D8 size of last GroupEntryFp entry */
extern char  groupEntryName[20];         /* ds:6B4C */
#ifdef PLATFORM_DOS
extern char  groupHeader[1400];         /* ds:6B60 */
#else
extern char  groupHeader[1420];         /* GroupEntryFp() looks one entry past 1400 */
#endif
extern byte  timerCountAdLib;           /* ds:71D2 */
extern byte  timerCountChain;           /* ds:71D4 */
extern int16   far *musicDataHead;        /* ds:71D5 */
extern byte  enableAdLib;               /* ds:71D9 */
extern int32  musicNextDue;              /* ds:71DA */
extern word  musicDataLeft;             /* ds:71DE */
extern dword soundSampleLength[];       /* ds:71E0 */
extern int16   far *musicDataPtr;         /* ds:725C */
#ifdef PLATFORM_DOS
extern void  interrupt (*savedInt8)(void); /* ds:7260 */
#endif
extern int32  musicTickCount;            /* ds:7264 */
extern word  musicDataLength;           /* ds:7268 */
extern word  musicLength;               /* ds:726A */
#ifdef PLATFORM_DOS
extern byte  AdLibPresent;    /* ds:72C7  int in digisnd.c */
#else
extern int16 AdLibPresent;
#endif

/* actors and map-actor spawning (module 3727) */
typedef struct { int16 type, x, y; } QueuedActor;
typedef struct { int16 x, y, active, timer; } Thing4A5A;
extern word mapMenCount;                /* ds:00B8 [g_00b8, medium]: number
                                           of type-238 (stranded men) map
                                           actors in the level */
extern byte difficulty;                 /* ds:00C1 [g_00c1, high]: 1 = easy
                                           .. 3 = hard */
extern dword bonusPoints;      /* 00E4 */
extern word frontLayerColumn;           /* ds:087A [g_087a, high]: front
                                           layer: column offset into the map
                                           (x 2) */
extern byte turretWeaponKind;           /* ds:00C6 [g_00c6, medium]: what
                                           turrets fire (1..7), set by map
                                           actors 251..257 */
extern word frontLoopEndRow;            /* ds:00D2 [g_00d2, medium]: front
                                           layer: the map loops when the row
                                           offset drops below this (map
                                           actor 231) */
extern word frontLoopStartRow;          /* ds:00D4 [g_00d4, medium]: front
                                           layer: row offset to loop back to
                                           (map actor 236) */
extern int16 backLoopEndRow;              /* ds:00D6 [g_00d6, medium]: back
                                           layer: the map loops when the row
                                           offset drops below this (map
                                           actor 232) */
extern word backLoopStartRow;           /* ds:00D8 [g_00d8, medium]: back
                                           layer: row offset to loop back to
                                           (map actor 237) */
extern int16   enemyTotal;        /* 00DC: KILL RATIO denominator */
extern int16 menTotal;                    /* ds:00E0 [g_00e0, high]: stranded
                                           men in this level (MEN SAVED
                                           denominator) */
extern byte isBossDefeated;             /* ds:00E9 [g_00e9, medium]: boss
                                           destroyed: the player flies out
                                           of the level */
extern byte isBackScrollHalved;         /* ds:00F4 [g_00f4, medium]: back
                                           layer scrolls every other frame
                                           (map actor 121) */
extern byte isLightning1On;             /* ds:0112 [g_0112, medium]:
                                           lightning effect 1 on (map actors
                                           98 / 249) */
extern byte isLightning2On;             /* ds:0113 [g_0113, medium]:
                                           lightning effect 2 on (map actors
                                           99 / 250) */
extern byte bossLevelState;             /* ds:0114 [g_0114, medium]: 0 =
                                           normal, 1 = boss level
                                           (no map collisions), 2 = boss
                                           gates destroyed (map actor 186) */
extern int16 animTileOffset;              /* ds:010A [g_010a, high]: animated
                                           tile frame offset (0..0x60 in
                                           steps of 0x20) */
extern word shotHitAttrMask;            /* ds:0126 [g_0126, high]: attribute
                                           bits: player shots hit the tile */
extern word shotChangeAttrMask;         /* ds:0128 [g_0128, high]: attribute
                                           bits: a shot changes the tile */
extern word animTileAttrMask;           /* ds:012A [g_012a, medium]:
                                           attribute bits: the tile is
                                           animated */
extern word trackAttrMask;              /* ds:012C [g_012c, medium]:
                                           attribute bits: vehicle track */
extern int16 isLightningLevel;            /* ds:0110 [g_0110, medium]: level
                                           flag (bit lightningFlagBit):
                                           playfield flashes with sound 26 */
extern int16 unusedLevelFlag;             /* ds:0116 [g_0116, medium]: set
                                           from level flag bit
                                           unusedLevelFlagBit, never read */
extern word bossLevelFlagBit;           /* ds:0130 [g_0130, medium]: level
                                           flag bit: boss level
                                           (bossLevelState = 1) */
extern word lightningFlagBit;           /* ds:0132 [g_0132, medium]: level
                                           flag bit: lightning
                                           (isLightningLevel) */
extern word unusedLevelFlagBit;         /* ds:0134 [g_0134, medium]: level
                                           flag bit for unusedLevelFlag */
extern word borderAnimOffset;           /* ds:0120 [g_0120, medium]:
                                           playfield border animation offset */
extern word mapWidth;                   /* ds:0146 [g_0146, high]: map width
                                           in cells (row stride of the map
                                           layers) */
extern int16 frontFineScroll;             /* ds:017E [g_017e, high]: front
                                           layer fine scroll: pixel rows x
                                           40 (0..639) */
extern int16 backFineScroll;              /* ds:0180 [g_0180, high]: back
                                           layer fine scroll: pixel rows x
                                           40 (0..639) */
extern int16 backdropFineScroll;          /* ds:0182 [g_0182, medium]:
                                           backdrop fine scroll: pixel rows
                                           x 40 (0..639) */
extern int16 backdropTileOffset;          /* ds:0184 [g_0184, medium]:
                                           backdrop tile offset, counts down
                                           from 0x1200 in steps of 0x200 */
extern int16 backLayerColumn;             /* ds:0188 [g_0188, high]: back
                                           layer: column offset into the map
                                           (x 2) */
extern int16 backLayerRow;                /* ds:018A [g_018a, high]: back
                                           layer: row offset into the map
                                           (counts down by mapWidth) */
extern word backScrollSpeed;            /* ds:018C [g_018c, high]: back
                                           layer scroll speed */
extern int16 frontScrollSpeed;            /* ds:018E [g_018e, high]: front
                                           layer scroll speed */
extern int16 shotLimit;                   /* ds:01A2 [g_01a2, medium]: shot
                                           power: the player fires while
                                           playerShotCount <= shotLimit x
                                           shots per volley (shown + 1) */
extern byte maxShotLimit;               /* ds:01A5 [g_01a5, medium]: highest
                                           shotLimit from power-ups */
extern int16   numQueuedA;        /* 01B0 */
extern int16   numQueuedB;        /* 01B2 */
extern byte miniBossState;              /* ds:06AD [g_06ad, medium]:
                                           mini-boss state, 0 = none */
extern word frontLayerRow;              /* ds:087C [g_087c, high]: front
                                           layer: row offset into the map
                                           (counts down by mapWidth) */
extern int16 invulnerableDuration;        /* ds:0C24 [g_0c24, medium]:
                                           invulnerability length (by
                                           difficulty) */
extern int16 curtainKind;                 /* ds:0C30 [g_0c30, medium]: curtain
                                           effect after a death (map actor
                                           130) */
extern word curtainColor;               /* ds:0C32 [g_0c32, medium]: curtain
                                           colour */
extern byte isGameOverSoundPlayed;      /* ds:0C62 [g_0c62, high]: the game
                                           over sound was started */
#ifdef PLATFORM_SDL
extern byte isQuickLoadChosen;          /* load the quick save, see GameLoop() */
#endif
extern byte isGameOver;                 /* ds:00DA [g_00da, high]: the
                                           player has no lives left (also
                                           set by RESTART LEVEL) */
extern int16 deathCountdown;              /* ds:00D0 [g_00d0, high]: frames
                                           left in the death sequence */
extern int16 lives;                       /* ds:0C2C [g_0c2c, high]: lives */
extern byte startBombs;                 /* ds:0C5E [g_0c5e, high]: bombs at
                                           the start of a game and after a
                                           death (by difficulty) */
extern byte startShotLimit;             /* ds:01A4 [g_01a4, medium]:
                                           shotLimit at the start of a game
                                           and after a death (by difficulty) */
extern byte isLevelReloadPending;       /* ds:00CE [g_00ce, high]: reload
                                           the level after the player died
                                           (InitializeLevelQuiet) */
extern byte isPlayerControlOn;          /* ds:00FB [g_00fb, high]: player
                                           input moves the ship (off while
                                           flying out) */
extern byte isFirePressed;              /* ds:00FD [g_00fd, high]: fire key
                                           or button held this frame */
extern byte isBombPressed;              /* ds:00FE [g_00fe, high]: bomb key
                                           or button held this frame */
extern byte isBombKeyHeld;              /* ds:0122 [g_0122, low]: set while
                                           the bomb input is held, never
                                           read */
extern byte isFlyingIn;                 /* ds:0C2A [g_0c2a, high]: player is
                                           flying into the level */
extern byte isLevelComplete;            /* ds:00EA [g_00ea, high]: the
                                           player left the level (save-game
                                           prompt, next level) */
extern word playerBankFrame;            /* ds:0C34 [g_0c34, high]: player
                                           tile: 0 level, 2 banking left, 4
                                           banking right */
extern word isMapCollisionOff;          /* ds:0C28 [g_0c28, medium]: player
                                           ignores the map (flying in or
                                           out) */
extern word canBomb;                    /* ds:019C [g_019c, high]: bomb is
                                           ready (bomb released) */
extern word canFire;                    /* ds:0198 [g_0198, high]: fire is
                                           ready (fire released, or
                                           autofire/rapid fire) */
extern word hasFired;                   /* ds:019A [g_019a, medium]: set
                                           when a shot is fired, never read */
extern word isLevelEnding;              /* ds:4A58 [g_4a58, high]: fade out
                                           and leave the level (exit, quit,
                                           demo end) */
extern int16 rapidFire;                   /* ds:0C60 [g_0c60, high]: rapid
                                           fire: 1 = power-up, 10 = cheat */
extern int16 kills;                       /* ds:00DE [g_00de, high]: kills
                                           this level (KILL RATIO numerator) */
extern word savedBackScrollSpeed;       /* ds:0190 [g_0190, high]:
                                           backScrollSpeed while scrolling
                                           is stopped by power-up 3 */
extern word savedFrontScrollSpeed;      /* ds:0192 [g_0192, high]:
                                           frontScrollSpeed while scrolling
                                           is stopped by power-up 3 */
extern word rapidFireTimer;             /* ds:011C [g_011c, high]: power-up
                                           5: frames of rapid fire */
int16  CountHitsByPlayerShots(int16 x, int16 y, int16 w, int16 h);
void DrawLivesBombsPower(void);
extern int16 maxPowerLevel;               /* ds:0C44 [g_0c44, high]: highest
                                           power level (6) */
extern byte statusIconKind;             /* ds:00BD [g_00bd, low]: 20 =
                                           default status icon/portrait
                                           shown (see ResetStatusIcon) */
extern int16 specialWeaponX[2];           /* ds:4C78 [g_4c78, medium]: special
                                           weapon carrier/pickup x (2 slots) */
extern int16 specialWeaponY[2];           /* ds:4C82 [g_4c82, medium]: special
                                           weapon carrier/pickup y */
extern int16 specialWeaponState[2];       /* ds:4EBE [g_4ebe, medium]: special
                                           weapon slot: 1 = carrier flying,
                                           2 = pickup released */
extern int16 specialWeaponPathPos[2];     /* ds:5990 [g_5990, medium]:
                                           position in specialWeaponPath */
extern int16 specialWeaponSubStep[2];     /* ds:5006 [g_5006, medium]: special
                                           weapon path step divider */
extern int16 specialWeaponKind[2];        /* ds:50B4 [g_50b4, medium]: special
                                           weapon slot kind (power level), 0
                                           = free */
#if defined(UNIT2) && defined(LOOSE_PROTOTYPES)
void DrawStatusIcon(byte x1, byte y1, byte x2, byte y2);
#else
#ifdef PLATFORM_DOS
void DrawStatusIcon();   /* 0AE5F: byte params; callers before it in module 1135 push words, so no prototype */
#endif
#endif
extern int16 specialWeaponPath[];         /* ds:06E8 [g_06e8, medium]: special
                                           weapon carrier path */
extern int16 blinkColors[7];              /* ds:071E [g_071e, medium]: blink
                                           colours */
void AddPlayerShot(int16 x, int16 y, int16 w, int16 h, int16 kind);  /* 094D5 */
void SetPowerLevel(int16 level);
extern int16 unusedPlayerBoxX;            /* ds:0C52 [g_0c52, medium]: reset
                                           with playerWidth, never read */
extern int16 unusedPlayerBoxY;            /* ds:0C54 [g_0c54, medium]: reset
                                           with playerHeight, never read */
extern int16 specialWeaponTimer;          /* ds:06E6 [g_06e6, medium]: frames
                                           since the last special weapon
                                           carrier */
extern int16 maxPlayerShots;              /* ds:01A0 [g_01a0, medium]:
                                           shotLimit times the shot count of
                                           the power level, never read */
extern int16 optionTimer;                 /* ds:0696 [g_0696, high]: frames
                                           left for options 2 and 3 */
extern int16 optionDuration2;             /* ds:0692 [g_0692, medium]: frames
                                           option type 2 lasts (by
                                           difficulty) */
extern int16 optionDuration3;             /* ds:0694 [g_0694, medium]: frames
                                           option type 3 lasts (by
                                           difficulty) */
extern byte optionStartHP;              /* ds:0690 [g_0690, medium]: hit
                                           points of option type 1 (by
                                           difficulty) */
void ResetLevelForRestart(void);
void FillPlayfieldPattern(int16 even, int16 odd, int16 a, int16 b, int16 c);
extern int16 powerLevel;                  /* ds:0C42 [g_0c42, high]: weapon
                                           power level 0..6, 20 = level exit */
extern byte actorDir[];                 /* ds:46D4 [g_46d4, medium]: actor
                                           direction or frame (per type; set
                                           to 0 by NewActor) */
extern byte actorRate[];                /* ds:46FC [g_46fc, low]: NewActor
                                           arg 5: speed, period or parent
                                           slot (per type) */
extern int16 actorHP[];                   /* ds:47E0 [g_47e0, high]: actor hit
                                           points (NewActor arg 6) */
extern Thing4A5A turrets[10];           /* ds:4A5A [g_4a5a, medium]: turret
                                           slots {x, y, kind, timer}
                                           (UpdateTurrets) */
extern Thing4A5A enemyBullets[20]; /* 4F26 {x, y, direction+1, timer} */
typedef struct { int16 x, y, active, w, h, unknown; } PlayerShot;
extern PlayerShot playerShots[35]; /* 4AB4 */
extern word bombFlashState;             /* ds:0C5A [g_0c5a, high]: bomb
                                           flash: 2 = start, 1 = flash on, 0
                                           = none */
extern byte optionType;                 /* ds:0698 [g_0698, high]: player
                                           option type 0..3 */
extern byte  optionHP[2];       /* 5A9C */
extern int16   optionX[2];        /* 519E */
extern int16   optionY[2];        /* 597E */
extern byte  optionPathPos[2];  /* 6754 index into optionPath */
extern byte  optionPath[];      /* 069A directions 1..8, 0 = restart */
extern word isPlayerHidden;             /* ds:0C36 [g_0c36, medium]: never
                                           set: don't draw the player */
extern word speedUpTimer;               /* ds:011A [g_011a, high]: power-up
                                           4: frames the player moves at
                                           double speed */
extern word scrollStopTimer;            /* ds:0118 [g_0118, high]: power-up
                                           3: frames the map stops scrolling */
extern int16 playerWidth;                 /* ds:0C4E [g_0c4e, high]: player
                                           width (collision) */
extern int16 playerHeight;                /* ds:0C50 [g_0c50, high]: player
                                           height (collision) */
extern int16 sceneryX[];                  /* ds:4EC2 [g_4ec2, medium]: scenery
                                           object x */
extern int16 sceneryY[];                  /* ds:4EF6 [g_4ef6, medium]: scenery
                                           object y */
extern int16 sceneryKind[];               /* ds:4FCE [g_4fce, medium]: scenery
                                           object kind, 0 = free slot */
extern int16 scenerySpeed[];              /* ds:50BA [g_50ba, low]: scenery
                                           object scroll speed argument,
                                           never read */
extern int16 sceneryUnused[];             /* ds:50E2 [g_50e2, medium]: scenery
                                           object field set to 0, never read */
extern int16 sceneryTile1[];              /* ds:486E [g_486e, medium]: scenery
                                           object: first tile (20 slots) */
extern int16 sceneryTile2[];              /* ds:4896 [g_4896, medium]: scenery
                                           object: second tile */
#if defined(UNIT3) && defined(LOOSE_PROTOTYPES)    /* 2D41 sees an int last parameter */
int16  IsTouching(int16 x1, int16 y1, int16 w1, int16 h1, int16 x2, int16 y2, int16 w2, int16 h2, int16 force);
#else
int16  IsTouching(int16 x1, int16 y1, int16 w1, int16 h1, int16 x2, int16 y2, int16 w2, int16 h2, byte force);
#endif
extern word playerShotSpeedX;           /* ds:068C [g_068c, medium]: player
                                           shot x speed */
extern word playerShotSpeedY;           /* ds:068E [g_068e, medium]: player
                                           shot y speed */
#if defined(UNIT2) && defined(LOOSE_PROTOTYPES)
int16 GetFrontTileAttributes(int16 x, int16 y);    /* 0A29B: 1D47 uses the whole of AX */
#else
byte GetFrontTileAttributes(int16 x, int16 y);   /* 0A29B */
#endif
byte GetBackTileAttributes(int16 x, int16 y);   /* 0A334 */
int16  IsMapHitByPlayerShot(int16 x, int16 y);   /* 0A3CD */
extern int16 playerShotCount;             /* ds:019E [g_019e, high]: count of
                                           active playerShots entries */
extern byte isInvincible;               /* ds:00EF [g_00ef, high]:
                                           invincibility cheat */
extern word isPlayerHit;                /* ds:0C2E [g_0c2e, high]: set by
                                           IsTouchingPlayer /
                                           IsHitByEnemyBullet */
extern word actorTile[];                /* ds:5010 [g_5010, high]: actor
                                           base sprite tile (NewActor arg 7) */
extern word actorTile2[];               /* ds:5062 [g_5062, medium]: actor
                                           second tile or parameter
                                           (NewActor arg 8) */
extern int16 miniBossX;                   /* ds:50B2 [g_50b2, high]: mini-boss
                                           x */
extern int16 miniBossY;                   /* ds:50B8 [g_50b8, high]: mini-boss
                                           y */
extern byte miniBossPathPos;            /* ds:598E [g_598e, high]: mini-boss
                                           path index */
extern byte miniBossHP;                 /* ds:598F [g_598f, high]: mini-boss
                                           hit points */
extern byte miniBossFrame;              /* ds:06DE [g_06de, medium]:
                                           mini-boss frame counter 0..15 */
extern byte miniBossPath[];             /* ds:06AE [g_06ae, medium]:
                                           mini-boss path: directions 1..8 */
extern byte miniBossPickupKind;         /* ds:670F [g_670f, high]: mini-boss
                                           pickup kind 1..4 */
extern int16 bombs;                       /* ds:0C5C [g_0c5c, high]: bombs */
void SetOption(int16 kind);
int16  IsTouchingPlayer(int16 x, int16 y, int16 w, int16 h);
void DrawActorTileIntensity(int16 tile, int16 x, int16 y);
extern int16   actorX[];          /* 5998 */
extern int16   actorY[];          /* 59F4 */
extern byte actorDeathState[];          /* ds:5A4A [g_5a4a, medium]: actor
                                           hit/death state: 0 = alive, 1 =
                                           hit or dying, 2 = destroyed */
extern byte actorVariant[];             /* ds:5A72 [g_5a72, low]: NewActor
                                           arg 4: variant, path number or
                                           stage (per type) */
extern QueuedActor queuedA[];   /* 5AA6 */
extern word actorTile3[];               /* ds:65FC [g_65fc, low]: NewActor
                                           arg 9: third tile or a timer (per
                                           type) */
extern byte actorExplosion[];           /* ds:664C [g_664c, medium]:
                                           explosion kind when destroyed
                                           (NewActor arg 10) */
extern word actorScore[];               /* ds:6678 [g_6678, high]: points
                                           for destroying the actor
                                           (NewActor arg 11) */
extern byte actorAnimFrame[];           /* ds:66C8 [g_66c8, medium]: actor
                                           animation frame 0..3 */
extern byte miniBossPickupKind;         /* ds:670F [g_670f, high]: mini-boss
                                           pickup kind 1..4 */
extern int16   lastActor;         /* 6724: slot filled by the last NewActor */
extern byte  actorClass[40];    /* 6728: 0 = free slot */
extern byte  actorType[40];     /* 6770 */
extern byte actorStep[];                /* ds:6844 [g_6844, medium]: actor
                                           frame or script position (per
                                           type) */
extern QueuedActor queuedB[];   /* 686C */

/* level and game state set by InitializeNewGame / InitializeLevelState */
extern byte isMenuFromTitle;            /* ds:00BB [g_00bb, low]: menus
                                           drawn and animated for the title
                                           screen (0 = opened in game) */
extern word gameEnemyTotal;             /* ds:00B0 [g_00b0, high]: sum of
                                           enemyTotal over the levels played
                                           (game totals screen) */
extern word gameKills;                  /* ds:00B2 [g_00b2, high]: sum of
                                           kills over the levels played */
extern word gameMenTotal;               /* ds:00B4 [g_00b4, high]: sum of
                                           menTotal over the levels played */
extern word gameMenSaved;               /* ds:00B6 [g_00b6, high]: sum of
                                           menSaved over the levels played */
extern int16 menSaved;                    /* ds:00E2 [g_00e2, high]: men
                                           picked up this level (MEN SAVED
                                           numerator) */
extern byte isLevelRestart;             /* ds:00E8 [g_00e8, high]: restart
                                           the level from the saved copies
                                           (RESTART LEVEL) */
extern int16 levelExitState;              /* ds:0102 [g_0102, medium]: 1000 =
                                           leave the GameLoop level loop */
extern int16 unused0108;                  /* ds:0108 [g_0108, high]: cleared
                                           by InitializeLevelState, never
                                           read */
extern int16 lightningTimer1;             /* ds:010C [g_010c, medium]: frames
                                           to the next playfield flash of
                                           lightning effect 1 */
extern int16 lightningTimer2;             /* ds:010E [g_010e, medium]: frames
                                           to the next flash of lightning
                                           effect 2 */
extern int16 isPaletteFlashPending;       /* ds:011E [g_011e, medium]: flash
                                           the palette (bomb effect); never
                                           set */
extern int16 unused017a;                  /* ds:017A [g_017a, high]: cleared
                                           by InitializeLevelState, never
                                           read */
extern int16 titleIdleCount;              /* ds:017C [g_017c, medium]: title
                                           screen idle counter; 10000 =
                                           leave the attract loop */
extern int16 backdropScrollCount;         /* ds:0186 [g_0186, medium]: back
                                           layer scroll accumulator for the
                                           backdrop (32 = one step) */
extern int16 startLives;                  /* ds:0194 [g_0194, high]: lives at
                                           the start of a new game */
extern int16 unused06aa;                  /* ds:06AA [g_06aa, high]: cleared
                                           with the level state, never read */
extern int16 frameCount;                  /* ds:06E0 [g_06e0, high]: frame
                                           counter: in a level, and the
                                           title/attract timer */
extern int16 specialWeaponInterval;       /* ds:06E4 [g_06e4, medium]: frames
                                           between special weapon carriers
                                           (by difficulty) */
extern int16 playerSpeedX;                /* ds:0C16 [g_0c16, high]: player x
                                           speed (2 with power-up 4) */
extern int16 playerSpeedY;                /* ds:0C18 [g_0c18, high]: player y
                                           speed (8 with power-up 4) */
extern dword score;             /* ds:0C38 */
extern dword hiScore;           /* ds:0C3C */
extern byte isHiScoreShown;             /* ds:0C40 [g_0c40, medium]: the new
                                           high score message was shown */
extern int16 exitFadeStep;                /* ds:0C56 [g_0c56, high]: level
                                           exit fade step (isLevelEnding) */
extern int16 unused0c58;                  /* ds:0C58 [g_0c58, high]: cleared
                                           by InitializeLevelState, never
                                           read */
extern int16 slowFrameCount;              /* ds:4F24 [g_4f24, medium]: counts
                                           every 13th frame, never read */
extern int16 frameMod13;                  /* ds:5996 [g_5996, medium]: frame
                                           counter 0..12, drives
                                           slowFrameCount */
extern Thing4A5A explosions[50];        /* ds:48C0 [g_48c0, high]: explosion
                                           slots {x, y, kind, timer} */
extern byte actorWidth[];               /* ds:6ACA [g_6aca, medium]: actor
                                           hit box width (NewActor arg 13) */
extern byte actorTimer[];               /* ds:6AF5 [g_6af5, high]: actor
                                           frame counter */
extern byte actorHeight[];              /* ds:6B1D [g_6b1d, medium]: actor
                                           hit box height (NewActor arg 14) */

/* ---- module 3727, spawn.c ---- */
#if (defined(UNIT1) || defined(UNIT2) || defined(UNIT3)) && defined(LOOSE_PROTOTYPES)
void NewActor();    /* modules 1135, 1D47 and 2D41 call it unprototyped: every argument a word */
#else
void NewActor(int16 x, int16 y, byte type, byte a4, byte a5, int16 a6, int16 a7, int16 a8,
    int16 a9, byte a10, int16 a11, byte actor_class, byte a13, byte a14);
#endif
void SpawnMapActor(int16 type, int16 x, int16 y);
void QueueMapActor(int16 type, int16 x, int16 y);
void SpawnQueuedActorsA(void);
void SpawnQueuedActorsB(void);
/* called from 3727, not yet reconstructed */
int16  IsFrontLayerRow(int16 x, int16 y);
int16  IsBackLayerRow(int16 x, int16 y);
void UpdateFallingObject(int16 actor);
void UpdatePowerUp(int16 actor);
void UpdatePendingTank(int16 actor);
void UpdateTank(int16 actor);
void UpdatePendingVehicle(int16 actor);
void UpdateTrackVehicle(int16 actor);
void UpdatePendingBackVehicle(int16 actor);
void UpdateBackTrackVehicle(int16 actor);
void UpdateInvulnerableObject(int16 actor);
void UpdateMovingGroundTarget(int16 actor);
void UpdateOverlayObject(int16 actor);
void UpdateWaitingRocket(int16 actor);
void UpdateRocket(int16 actor);
void UpdateBurstMine(int16 actor);
void UpdatePostBeam(int16 actor);
void UpdateAmbushMissile(int16 actor);
void UpdateTurret(int16 actor);
void UpdateLauncherShip(int16 actor);
void UpdateArmoredBlock(int16 actor);
void UpdateGunEmplacement(int16 actor);
void UpdateGunBattery(int16 actor);
void UpdateWallTurret(int16 actor);
int16 UpdateHomingDrone(int16 actor);
int16 UpdateDivingDrone(int16 actor);
void UpdateCyclingTurret(int16 actor);
void UpdateHoverGun(int16 actor);
void UpdateWideHoverGun(int16 actor);
void UpdateCarrier(int16 actor);
void UpdateLauncherTurret(int16 actor);
void UpdateEnemyGenerator(int16 actor);
int16 UpdatePathEnemy(int16 actor);
void UpdateCollectible(int16 actor);
void UpdateFallingBomb(int16 actor);
void SpawnEndBoss(void);
void UpdateEndBoss(int16 actor);
void UpdateRisingObject(int16 actor);
void SpawnEpisodeBoss(void);
void UpdateEpisodeBoss(int16 actor);
void UpdateFallingMine(int16 actor);
void SpawnMidBoss(void);
void UpdateMidBoss(int16 actor);
void UpdateTwinBoss(int16 actor);
void SetLaserDroneCount(void);
void UpdateLaserShot(int16 actor);
void UpdateLaserDrone(int16 actor);
void UpdateLaserGate(int16 actor);
void StartBoss(void);
void UpdateBoss(int16 actor);
void StartBoss2(void);
void UpdateBossGate(int16 actor);
void UpdateBoss2(int16 actor);
void StartBoss3(void);
void UpdateBoss3Gate(int16 actor);
void UpdateBoss3(int16 actor);

/* ---- lowlevel.asm equivalents (segment 0000) ---- */
void DrawSpriteTile(byte far *src, int16 x, int16 y);
void DrawMaskedTile(byte far *src, int16 x, int16 y);
void DrawSolidTileLeftHalf(word src, word dst);               /* 00266 */
void DrawSolidTile(word src, word dst);                       /* 002CE */
void DrawSolidTileRows(word src, word dst, int16 first, int16 last); /* 003E4 */
void FillLargeCell(int16 fill, int16 x, int16 y, int16 planes);
void DrawLargeGlyphColors(byte far *src, int16 x, int16 y, int16 planes, int16 fill);
void DrawMaskedTileIntensityOnly(byte far *src, int16 x, int16 y);
int16  IsOnScreen(int16 x, int16 y);          /* 057CC */
#if (defined(UNIT2) || defined(UNIT3)) && defined(LOOSE_PROTOTYPES)
int16  IsAreaOnScreen(int16 x, int16 y, int16 w, int16 h);   /* 1D47 and 2D41 push words */
#else
int16  IsAreaOnScreen(int16 x, int16 y, byte w, byte h);
#endif
void DrawSprite2(int16 tile, int16 x, int16 y);
void DrawGlyph(byte far *src, int16 x, int16 y, int16 color);
void DrawGlyphInverse(byte far *src, int16 x, int16 y, int16 color);
void DrawLargeGlyph(byte far *src, int16 x, int16 y, int16 color);
void DrawLargeGlyphInverse(byte far *src, int16 x, int16 y, int16 color);
void SetPaletteRegister(int16 reg, int16 color);    /* 0000:0256 */
void SelectDrawPage(int16 page);                  /* 0000:0D5E */
void SelectActivePage(int16 page);                /* 0000:0D6A */

/* ---- module 1135, unit1.c ---- */
int16  LoadFullscreenImage(char *name);
void pascal CopyFullscreenImageToEGA(void);
void DrawFullscreenImage(char *name);
void WaitUntilTick(int16 delay);
void DrawLogoSprites(void);
void DrawSpriteClipped(int16 tile, int16 x, int16 y);
void DrawSprite(int16 tile, int16 x, int16 y);
void DrawSpriteBlockClipped(int16, int16, int16, int16, int16);       /* 1D47 */
void DrawSprite2x2(int16 tile, int16 x, int16 y);         /* 1D47 */
void NewExplosion(int16 x, int16 y, int16 kind);         /* 1D47 */
void FireEnemyBullet(int16 x, int16 y, int16 dir);
void AddScore(int16 points);
void DrawSpriteBlock(int16 tile, int16 x, int16 y, int16 w, int16 h);  /* 1D47 */
void WaitHard(int16 delay);                       /* 1135:9985 */
void SetDrawPage(int16 page);                     /* 1135:3F10 */
#if (defined(UNIT2) || defined(UNIT3)) && defined(LOOSE_PROTOTYPES)
void LoadGroupEntryData();  /* 1D47/2D41 call it unprototyped: 38400 is pushed as a long */
#else
void LoadGroupEntryData(char *entry_name, void *dest, word length); /* 1135:29B5 */
#endif

/* ---- module 1D47, unit2.c ---- */
FILE *OpenGroupEntry(char *name, char *mode);   /* 1D47:0372 */
#if !defined(UNIT3) || !defined(LOOSE_PROTOTYPES)    /* 2D41 calls it undeclared (int) */
bbool FileExists(char *filename);
#endif
                                                /* FileExists: 1D47:0399 */
void FadeOutCustom(int16 color);                  /* 1D47:D8A9 */

/* ---- module 3A9C, music.c (AdLib music, timer) ---- */
void SetAdLibRegister(byte addr, byte data);
void SetPIT0Value(int16 value);
void AdLibService(void);
void SetInterruptRate(void);
void StartAdLibPlayback(void);
void StopAdLibPlayback(void);
void StartAdLib(void);
void StopAdLib(void);
void SwitchMusic(int16 far *music);
void StopMusic(void);
void StartMusic(char *name);
void StopDigitizedSound(void);
void far *LoadDigitizedSound(char *name, int16 slot);
#if !defined(UNIT3) || !defined(LOOSE_PROTOTYPES)   /* 2D41 calls it undeclared, with (data, rate, length) */
void PlayDigitizedSound(byte huge *sample);
#endif
void StartSoundBlaster(void);

/* ---- module 3ADE (Sound Blaster digital sound, digisnd.c, built with a newer
 *      Borland compiler than the rest) ---- */
void SB_StopSound(void);
void SB_PlayVoc(byte huge *voc, int16 header);
char far *SB_Init(char far *blaster);

/* ---- module 1135, unit1.c ---- */
void PCSpeakerService(void);

/* ---- module 2D41, unit3.c ---- */
void ClearDrawPage(void);                       /* 2D41:0F4E */

/* GameLoop (module 1135) */
extern byte isTitleLoopActive;          /* ds:00C0 [g_00c0, low]: set while
                                           TitleLoop runs from the attract
                                           loop */
extern byte isInLevel;                  /* ds:00C5 [g_00c5, high]: set while
                                           GameLoop runs */
extern byte lastLevelPlayed;            /* ds:00CB [g_00cb, high]: levelNum
                                           when GameLoop last ended */
extern byte isDemoAborted;              /* ds:00CC [g_00cc, medium]: stops
                                           RunDemos */
extern byte restoreSlot;                /* ds:00EB [g_00eb, high]:
                                           saved-game slot to load, 20 =
                                           none */
extern byte isNewGame;                  /* ds:00EC [g_00ec, high]: start a
                                           new game when GameLoop starts */
extern byte isSpawningOff;              /* ds:00ED [g_00ed, high]: no actor
                                           spawning (slow-lock cheat) */
extern byte frameMod6;                  /* ds:00FA [g_00fa, medium]: frame
                                           counter 0..5 */
extern byte autofireCount;              /* ds:00FF [g_00ff, high]: autofire
                                           counter */
extern int16 savedPowerLevel;             /* ds:0098 [g_0098, high]:
                                           level-start copy of powerLevel,
                                           restored on restart */
extern int16 savedLives;                  /* ds:009A [g_009a, high]:
                                           level-start copy of lives */
extern byte savedOptionType;            /* ds:009C [g_009c, high]:
                                           level-start copy of optionType */
extern int16 savedShotLimit;              /* ds:009E [g_009e, high]:
                                           level-start copy of shotLimit */
extern int16 savedBombs;                  /* ds:00A0 [g_00a0, high]:
                                           level-start copy of bombs */
extern byte savedLevelNum;              /* ds:00A2 [g_00a2, high]:
                                           level-start copy of levelNum */
extern int16 savedGameEnemyTotal;         /* ds:00A4 [g_00a4, high]:
                                           level-start copy of
                                           gameEnemyTotal */
extern int16 savedGameKills;              /* ds:00A6 [g_00a6, high]:
                                           level-start copy of gameKills */
extern int16 savedGameMenTotal;           /* ds:00A8 [g_00a8, high]:
                                           level-start copy of gameMenTotal */
extern int16 savedGameMenSaved;           /* ds:00AA [g_00aa, high]:
                                           level-start copy of gameMenSaved */
extern dword savedScore;                /* ds:00AC [g_00ac, high]:
                                           level-start copy of score */
extern int16 frameDelay;                  /* ds:0100 [g_0100, high]: frame
                                           delay in timer ticks */
extern int16 unusedDrawPage;              /* ds:0106 [g_0106, medium]: copy of
                                           drawPageNumber, never read */
extern int16 isSoundOn;                   /* ds:01AA [g_01aa, high]: sound
                                           effects on (S key) */
extern int16 paletteCycleIndex;           /* ds:072E [g_072e, high]: palette
                                           cycle index */
extern byte paletteCycleColors[];       /* ds:0730 [g_0730, high]: palette
                                           cycle colours (register 13) */
extern byte levelPalette[];             /* ds:0740 [g_0740, medium]: palette */
extern byte flashPalette[];             /* ds:0750 [g_0750, medium]: flash
                                           palette */
extern char *levelFileNames[];  /* ds:0768 */
extern int16 prevPlayerX;                 /* ds:0C1E [g_0c1e, medium]: player
                                           x before input, never read */
extern int16 prevPlayerY;                 /* ds:0C20 [g_0c20, medium]: player
                                           y before input, never read */
extern int16 playerMinX;                  /* ds:0C46 [g_0c46, high]: player x
                                           min */
extern int16 playerMaxX;                  /* ds:0C48 [g_0c48, high]: player x
                                           max */
extern int16 playerMinY;                  /* ds:0C4A [g_0c4a, high]: player y
                                           min */
extern int16 playerMaxY;                  /* ds:0C4C [g_0c4c, high]: player y
                                           max */
extern int16 demoInput[];                 /* ds:51AA [g_51aa, high]: demo
                                           input stream: {bits, frames}
                                           pairs */
extern int16 demoHoldCount;               /* ds:5AA2 [g_5aa2, high]: demo
                                           input hold count */
extern int16 isFlipAfterWait;             /* ds:5AA4 [g_5aa4, medium]: flip
                                           pages after the frame wait
                                           instead of before; never set */
extern word demoInputBits;              /* ds:65FA [g_65fa, high]: demo
                                           input bits */
extern int16 demoInputPos;                /* ds:6750 [g_6750, high]: demo
                                           input position */

void LoadGameState(byte slot);
void PromptSaveGame(void);
#if !defined(UNIT3) || !defined(LOOSE_PROTOTYPES)   /* 2D41 calls it undeclared */
void ShowLevelComplete(byte won);
#endif
void CheckHighScoreAndShow(void);
void FillPlayfield(int16 fill, int16 a, int16 b, int16 c);
void UpdateExplosions(void);
void ShowInGameMenu(void);
void DrawDemoBanner(void);
void FinishEpisode(void);
void ShowMissionBriefing(void);
void ShowLevelStartMessage(void);
extern byte demoStartLevel;             /* ds:66F2 [g_66f2, high]: demo
                                           start level */
#ifdef PLATFORM_DOS
void LoadDemoData();    /* 0CD26: byte param; RunDemos calls it before it is defined */
#endif
void PromptSkillLevel(void);
#if !defined(UNIT2) || !defined(LOOSE_PROTOTYPES)
#ifdef PLATFORM_DOS
void ShowPreviews(int16 n);   /* 1D47 defines it with a byte parameter */
#endif
#endif
#if defined(UNIT3) || !defined(LOOSE_PROTOTYPES)
byte IsEpisodeInstalled(byte ep);         /* 2D41: volume files present for episode */
#else
int16  IsEpisodeInstalled(int16 ep);          /* unit1.c sees it as returning int */
#endif
void SelectLowestEpisode(void);
void PlayIntroAnimation(void);
extern int16 titleRequest;                /* ds:06E2 [g_06e2, medium]: title
                                           sequence request: 1 credits, 2
                                           power-ups, 3/4 demo */
extern byte isQuitRequested;            /* ds:00FC [g_00fc, high]: quit the
                                           program */
extern byte isMissionSelectCancelled;   /* ds:1DAE [g_1dae, high]: mission
                                           select cancelled */
extern byte presetMission;              /* ds:1E71 [g_1e71, medium]: mission
                                           preset by the level-warp cheat
                                           (levelNum + 1) */
#ifdef PLATFORM_DOS
extern byte  SoundBlasterPresent; /* ds:72C5  int in digisnd.c */
#else
extern int16 SoundBlasterPresent;
#endif
void InitializeSystem(void);
void LoadConfigurationData(void);
void SaveConfigurationData(void);
void LoadHighScores(void);
void SaveHighScores(void);
void ShowCredits(void);
void ShowPowerupInfo(void);
void PromptQuitConfirm(void);
void PromptMissionSelect(void);
void SB_Shutdown(void);
void TitleLoop(void);
void ReadSaveSlotNames(void);
void CheckCheatCodes(void);

/* module 1D47, unit2.c */
void PromptRestartLevel(void);
extern byte songCount;                  /* ds:1DAF [g_1daf, high]: number of
                                           songs */
extern char *songFileNames[];           /* ds:1DB0 [g_1db0, high]: song file
                                           names */
extern char *songTitles[];              /* ds:1E10 [g_1e10, high]: song
                                           titles */
extern byte optionsMenuRow;             /* ds:1E75 [g_1e75, high]: game
                                           options selection (12..18) */
void pascal ShowKeyboardConfiguration(int16 unused);
void ShowSoundSelect(void);
void ShowSoundTest(void);
void ToggleMusic(void);
void ShowMusicJukebox(void);
void pascal RevealFullscreenImage(int16 step);
extern byte powerupAnimFrame1;          /* ds:1E77 [g_1e77, medium]:
                                           power-up info screen animation
                                           frame */
extern byte powerupAnimFrame2;          /* ds:1E78 [g_1e78, medium]:
                                           power-up info screen animation
                                           frame */
extern char *optionsMenuLines[];        /* ds:1ED3 [g_1ed3, high]: game
                                           options menu line texts */
void DrawDemoBanner(void);
void DrawRedefineMenuLine(byte row, byte color);
void pascal DrawLargeBackedTextCentered(byte *text, int16 x, int16 y, int16 color, int16 row, int16 col);
void CheckHighScoreAndShowEpisode(dword *scores, char **names, int16 ep);
extern byte mainMenuRow;                /* ds:1E73 [g_1e73, high]: main menu
                                           selection (6..21) */
void ShowStory(void);
void ShowHighScoreTable(void);
void ShowOrderingInformation(void);
void ShowForeignOrders(void);
void ShowPublisherBBS(void);
void DrawStatusLine(byte *text, int16 color);
void ClearStatusLine(void);
void FillPlayfieldWithTiles(void);
void DrawGameScreen(void);
void DrawMessagePortrait(void);
void ShowLevelStartMessage(void);
void ShowInstructions(void);
void ShowGameRedefineMenu(void);
void PromptRestoreGame(void);
void PromptQuitGame(void);
void DrawMainMenuLine(byte row, byte color);
extern byte helpMenuRow;                /* ds:1E74 [g_1e74, high]: help menu
                                           selection (6..11) */
extern char *mainMenuLines[];           /* ds:1E93 [g_1e93, high]: main menu
                                           line texts */
extern char *helpMenuLines[];           /* ds:1E7B [g_1e7b, high]: help menu
                                           line texts */
void DrawInGameMenuLine(byte row, byte color);
void FillGlyphBox(int16 x, int16 y, int16 w, int16 h, int16 color);
void AwardGroupBonus(int16 i);
#if !defined(UNIT3) || !defined(LOOSE_PROTOTYPES)   /* 2D41 calls it undeclared */
void DrawTextFileSection(char *name, byte section);
#endif
void pascal DrawTextLineCentered(byte *text, int16 x, int16 y, int16 color, int16 mode);
extern byte enemyPaths[][40];           /* ds:01B4 [g_01b4, high]: enemy
                                           paths: direction 1..16 per step;
                                           0 = end, 20 = restart, 30 = jump
                                           back, 40 = skip */
void pascal DrawTextLine(byte *text, int16 x, int16 y, int16 color, int16 mode);
void pascal DrawLargeBackedTextLine(byte *text, int16 x, int16 y, int16 color, int16 row, int16 col);
void pascal DrawBackedTextLine(byte *text, int16 x, int16 y, int16 color, int16 row, int16 col);
void pascal DrawBackedNumberFlushRight(dword value, int16 x, int16 y, int16 color, int16 row, int16 col);
void pascal DrawLargeBackedNumberFlushRight(dword value, int16 x, int16 y, int16 color, int16 row, int16 col);
void pascal DrawLargeTextLine(byte *text, int16 x, int16 y, int16 color, int16 mode);
void pascal RevealFullscreenImageStretched(int16 step);
void pascal CopyPage(int16 page, int16 delay);
void FadeInCustom(void);
extern byte isMissionSelectShown;       /* ds:1E70 [g_1e70, medium]: mission
                                           select already drawn (no fade-in
                                           in PromptSkillLevel) */
extern byte selectedEpisode;            /* ds:00C3 [g_00c3, medium]: episode
                                           chosen in the mission select menu
                                           (1..3) */
extern byte endTextSection;             /* ds:00BC [g_00bc, medium]: episode
                                           end/briefing text section 0..3,
                                           20 = none */
extern byte isPageSkip;                 /* ds:1E72 [g_1e72, medium]: bomb
                                           pressed: skip the remaining pages */
extern byte speakerTalkCount;           /* ds:1E79 [g_1e79, low]: frames
                                           until the speaker portrait
                                           changes */
extern byte speakerMouthOpen;           /* ds:1E7A [g_1e7a, low]: speaker
                                           portrait frame toggle */
void AnimateSpeaker(byte n);
int16 IsJoystickActive(void);
int16 IsFrontTrackTile(int16 x, int16 y);
int16 IsBackTrackTile(int16 x, int16 y);
int16 IsMapBlockingShot(int16 x, int16 y);
int16 IsHitByPlayerShot(int16 x, int16 y, int16 w, int16 h);
int16 DirectionToPlayer16(int16 x, int16 y);
int16 DirectionToPlayer(int16 x, int16 y);
void NewSceneryObject(int16 a, int16 b, int16 c, int16 d, int16 e, int16 f);
void SetDifficultyValues(void);
#ifdef PLATFORM_DOS
void AnimateBriefingPilot();
#endif
void pascal FillDrawPage(int16 color, int16 delay);
void pascal DrawNumberFlushRight(dword value, int16 x, int16 y, int16 color, int16 mode);
extern int16 soundDevice;                 /* ds:01AC [g_01ac, medium]: sound
                                           device: 1 = Sound Blaster, 3 = PC
                                           speaker */
#ifdef PLATFORM_DOS
extern word joystickBandRight1;         /* ds:4C6A [g_4c6a, high]: =
                                           joystickBandRight[1], saved in
                                           the configuration */
#else
#define joystickBandRight1 (joystickBandRight[1])
#endif
#ifdef PLATFORM_DOS
extern word joystickBandBottom1;        /* ds:4C70 [g_4c70, high]: =
                                           joystickBandBottom[1], saved in
                                           the configuration */
#else
#define joystickBandBottom1 (joystickBandBottom[1])
#endif
#ifdef PLATFORM_DOS
extern word joystickBandLeft1;          /* ds:4EEC [g_4eec, high]: =
                                           joystickBandLeft[1], saved in the
                                           configuration */
#else
#define joystickBandLeft1 (joystickBandLeft[1])
#endif
#ifdef PLATFORM_DOS
extern word joystickBandTop1;           /* ds:4EF2 [g_4ef2, high]: =
                                           joystickBandTop[1], saved in the
                                           configuration */
#else
#define joystickBandTop1 (joystickBandTop[1])
#endif
extern char *hsNames1[12];              /* ds:1C5E */
extern dword hsScores1[12];             /* ds:1C8E */
extern char *hsNames2[12];              /* ds:1CBE */
extern dword hsScores2[12];             /* ds:1CEE */
extern char *hsNames3[12];              /* ds:1D1E */
extern dword hsScores3[12];             /* ds:1D4E */
extern char *saveSlotNames[11]; /* ds:1D7E */
byte ComputeFileChecksum(char *filename);   /* 1E019 */
#if !defined(UNIT3) || !defined(LOOSE_PROTOTYPES)
#ifdef PLATFORM_DOS
int16 VerifyFileChecksum(char *filename);     /* 1E0D0, defined returning byte */
#endif
#endif
int16 ReadTextInput(char *text, int16 x, int16 y, int16 maxlen);
void WriteSaveSlotNames(void);

/* module 2D41, unit3.c */
extern byte memBlockCount;              /* ds:39FA [g_39fa, high]: count of
                                           /M memory blocks */
extern char far *memBlocks[];           /* ds:71A9 [g_71a9, high]: /M memory
                                           blocks */
extern byte digiSoundNumbers[];         /* ds:3A98 [g_3a98, high]: digitized
                                           sound numbers */
extern char *digiSoundFileNames[];      /* ds:39FC [g_39fc, high]: digitized
                                           sound file names */
extern byte far *digiSounds[];          /* ds:70DC [g_70dc, high]: loaded
                                           digitized sounds */
extern byte playingSoundPriority;       /* ds:3A78 [g_3a78, high]: priority
                                           of the playing digitized sound */
void pascal StartPCSpeakerSound(word sound_num);  /* 1135 */
extern byte soundMenuRow;               /* ds:1E76 [g_1e76, high]: sound
                                           select cursor row */
extern char *soundMenuLines[];          /* ds:3AB7 [g_3ab7, high]: sound
                                           select menu lines */
extern byte isIntroSkipped;             /* ds:39F6 [g_39f6, high]: a key (or
                                           demo interrupt) skipped the
                                           intro/ending animation */

extern byte starX[];                    /* ds:715E [g_715e, high]: 25 stars:
                                           x */
extern byte starY[];                    /* ds:7177 [g_7177, high]: stars: y */
extern byte starKind[];                 /* ds:7190 [g_7190, high]: stars:
                                           kind */
extern byte isEndingIntro;              /* ds:39F7 [g_39f7, medium]: the
                                           intro animation runs as part of
                                           the episode ending
                                           (FinishEpisode) */
extern byte finishedEpisode;            /* ds:39F8 [g_39f8, medium]: episode
                                           just finished (FinishEpisode), 0
                                           = none */
extern byte isBriefingPilotExtra;       /* ds:39F9 [g_39f9, low]: the last
                                           text section is flagged:
                                           AnimateBriefingPilot draws an
                                           extra tile block */
extern byte briefingAnimFrame;          /* ds:3ADF [g_3adf, high]: briefing
                                           animation frame */
extern char *levelStartMessages[];      /* ds:3066 [g_3066, high]: level
                                           start messages [3][4] */
extern byte endBossBodyFrame;           /* ds:3096 [g_3096, medium]: end
                                           boss: body animation tile offset
                                           (0, 4, 8, 12) */
extern byte endBossCoreFrame;           /* ds:3097 [g_3097, medium]: end
                                           boss: core animation frame 0..3 */
extern byte endBossIsOpen;              /* ds:3098 [g_3098, medium]: end
                                           boss: the two halves are spread
                                           apart and the core is exposed
                                           (script 11/12) */
extern byte endBossGunTile1;            /* ds:3099 [g_3099, medium]: end
                                           boss: gun 1 tile offset, from
                                           endBossGunDir1 */
extern byte endBossGunTile2;            /* ds:309A [g_309a, medium]: end
                                           boss: gun 2 tile offset */
extern byte endBossGunTile3;            /* ds:309B [g_309b, medium]: end
                                           boss: gun 3 tile offset */
extern byte endBossGunTile4;            /* ds:309C [g_309c, medium]: end
                                           boss: gun 4 tile offset */
extern byte endBossBaseTile;            /* ds:30A1 [g_30a1, low]: end boss:
                                           outer bottom tiles offset (script
                                           5/6) */
extern byte endBossUnusedFlag;          /* ds:30A2 [g_30a2, medium]: end
                                           boss: set by script 7/8, never
                                           read */
extern byte endBossCoreLift;            /* ds:30A3 [g_30a3, medium]: end
                                           boss: core raised after a launch
                                           (script 13), counts down from 9 */
extern byte endBossCoreTileOffset;      /* ds:30A4 [g_30a4, medium]: end
                                           boss: core tile offset (4 while
                                           endBossCoreLift < 5) */
extern byte endBossIsMoving;            /* ds:30A5 [g_30a5, medium]: end
                                           boss: follows endBossPaths
                                           (script 9/10) */
extern byte endBossThrustersOn;         /* ds:30A6 [g_30a6, low]: end boss:
                                           draws the tiles above it, with
                                           sound 0x18 (script 14/15) */
extern byte endBossStunTimer;           /* ds:30A7 [g_30a7, medium]: end
                                           boss: frames of the hit sequence
                                           after the first damage stage */
extern byte epBossThrustersOn;          /* ds:3281 [g_3281, low]: episode
                                           boss: draws the tiles above it,
                                           with sound 0x18 (script 7/8) */
extern byte endBossGunDir1;             /* ds:309D [g_309d, high]: end boss:
                                           gun 1 direction to the player
                                           (8..14) */
extern byte endBossGunDir2;             /* ds:309E [g_309e, high]: end boss:
                                           gun 2 direction (6..12) */
extern byte endBossGunDir3;             /* ds:309F [g_309f, high]: end boss:
                                           gun 3 direction (4..10) */
extern byte endBossGunDir4;             /* ds:30A0 [g_30a0, high]: end boss:
                                           gun 4 direction (2..8) */
extern byte endBossScripts[][70];       /* ds:30A8 [g_30a8, high]: end boss
                                           scripts, per episode */
extern byte endBossPaths[][87];         /* ds:317A [g_317a, high]: end boss
                                           movement paths, per episode */
extern byte epBossBodyFrame;            /* ds:327F [g_327f, medium]: episode
                                           boss: body animation tile offset
                                           (0, 5, 10, 15) */
extern byte epBossIsMoving;             /* ds:3280 [g_3280, medium]: episode
                                           boss: follows its path (script
                                           5/6) */
extern byte epBossMouthTile;            /* ds:3282 [g_3282, medium]: episode
                                           boss: mouth tile from
                                           epBossMouthAnim; 15 = open
                                           (vulnerable) */
extern byte epBossMouthStep;            /* ds:3283 [g_3283, medium]: episode
                                           boss: position in
                                           epBossMouthAnim, 0 = idle (script
                                           13 starts it) */
extern byte epBossHatchState;           /* ds:3298 [g_3298, low]: episode
                                           boss: 0 = hatch closed, 1 =
                                           animated, 2 = still (script
                                           9..11) */
extern byte epBossGunTile1;             /* ds:3299 [g_3299, medium]: episode
                                           boss: gun 1 tile offset, from
                                           epBossGunDir1 */
extern byte epBossGunTile2;             /* ds:329A [g_329a, medium]: episode
                                           boss: gun 2 tile offset */
extern byte epBossGunTile3;             /* ds:329B [g_329b, medium]: episode
                                           boss: gun 3 tile offset */
extern byte epBossGunTile4;             /* ds:329C [g_329c, medium]: episode
                                           boss: gun 4 tile offset */
extern byte epBossGunDir1;              /* ds:329D [g_329d, high]: episode
                                           boss: gun 1 direction to the
                                           player (8..14) */
extern byte epBossGunDir2;              /* ds:329E [g_329e, high]: episode
                                           boss: gun 2 direction (2..8) */
extern byte epBossGunDir3;              /* ds:329F [g_329f, high]: episode
                                           boss: gun 3 direction (6..12) */
extern byte epBossGunDir4;              /* ds:32A0 [g_32a0, high]: episode
                                           boss: gun 4 direction (4..10) */
extern byte epBossHatchFrame;           /* ds:32A1 [g_32a1, medium]: episode
                                           boss: hatch animation tile offset
                                           (0, 5, 10, 15) */
extern byte epBossHatchTile;            /* ds:32A2 [g_32a2, medium]: episode
                                           boss: drawn hatch tile offset */
extern byte epBossPhase;                /* ds:32A3 [g_32a3, medium]: episode
                                           boss: script phase 0/1 (index
                                           into epBossScripts) */
extern byte epBossPathPhase;            /* ds:32A4 [g_32a4, medium]: episode
                                           boss: 0 = epBossPaths0, 1 =
                                           epBossPaths1 */
extern byte epBossMouthAnim[];          /* ds:3284 [g_3284, medium]: episode
                                           boss mouth animation (20 =
                                           launch, 25 = end) */
extern byte epBossScripts[][2][47];     /* ds:32A5 [g_32a5, high]: episode
                                           boss scripts, per episode and
                                           phase */
extern byte epBossPaths0[][89];         /* ds:33BF [g_33bf, high]: episode
                                           boss paths, phase 0 */
extern byte epBossPaths1[][84];         /* ds:34CA [g_34ca, high]: episode
                                           boss paths, phase 1 */
extern byte midBossBodyFrame;           /* ds:35C7 [g_35c7, medium]:
                                           mid/twin boss: body animation
                                           tile offset */
extern byte midBossTopFrame;            /* ds:35C8 [g_35c8, medium]: mid
                                           boss: top animation frame 0..3 */
extern byte midBossIsMoving;            /* ds:35C9 [g_35c9, medium]: mid
                                           boss: follows midBossPaths
                                           (script 4/5) */
extern byte midBossGunTile1;            /* ds:35CA [g_35ca, medium]:
                                           mid/twin boss: gun 1 tile offset */
extern byte midBossGunTile2;            /* ds:35CB [g_35cb, medium]:
                                           mid/twin boss: gun 2 tile offset */
extern byte midBossGunTile3;            /* ds:35CC [g_35cc, medium]: mid
                                           boss: gun 3 tile offset */
extern byte midBossGunDir1;             /* ds:35CD [g_35cd, high]: mid/twin
                                           boss: gun 1 direction to the
                                           player */
extern byte midBossGunDir2;             /* ds:35CE [g_35ce, high]: mid/twin
                                           boss: gun 2 direction */
extern byte midBossGunDir3;             /* ds:35CF [g_35cf, high]: mid boss:
                                           gun 3 direction */
extern byte midBossLauncher1;           /* ds:35D0 [g_35d0, medium]:
                                           mid/twin boss: launcher 1 reload
                                           timer (40 frames after a launch) */
extern byte midBossLauncher2;           /* ds:35D1 [g_35d1, medium]:
                                           mid/twin boss: launcher 2 reload
                                           timer */
extern byte midBossLauncher3;           /* ds:35D2 [g_35d2, medium]:
                                           mid/twin boss: launcher 3 reload
                                           timer */
extern byte midBossLauncher4;           /* ds:35D3 [g_35d3, medium]:
                                           mid/twin boss: launcher 4 reload
                                           timer */
extern byte midBossScripts[][22];       /* ds:35D4 [g_35d4, high]: mid boss
                                           scripts, per episode */
extern byte midBossPaths[][95];         /* ds:3616 [g_3616, high]: mid boss
                                           paths, per episode */
extern byte twinBossesDown;             /* ds:35C6 [g_35c6, medium]: twin
                                           bosses destroyed (2 = both: level
                                           done) */
extern byte twinBossScripts[][20];      /* ds:3733 [g_3733, high]: twin boss
                                           scripts, per episode */
extern byte twinBossPaths[][80];        /* ds:376F [g_376f, high]: twin boss
                                           paths, per episode */
extern byte laserDronesLeft;            /* ds:3860 [g_3860, high]: laser
                                           drones / generators still to
                                           destroy (SetLaserDroneCount sets
                                           8) */
extern byte bossSideGunsOn;             /* ds:3861 [g_3861, low]: boss:
                                           after a stage (or a laser gate)
                                           the two guns at the bottom are
                                           drawn and can be hit */
extern byte sweepLaserY;                /* ds:3862 [g_3862, medium]:
                                           boss sweeping laser: y
                                           (0x60..0x90) */
extern byte sweepLaserIsMoving;         /* ds:3863 [g_3863, medium]:
                                           sweeping laser moves (script 1/2) */
extern byte sweepLaserStep;             /* ds:3864 [g_3864, medium]:
                                           sweeping laser y step (1 or 0xff) */
extern byte sweepLaserEmittersOn;       /* ds:3865 [g_3865, low]: sweeping
                                           laser emitters lit (script 3/4) */
extern byte sweepLaserBeamOn;           /* ds:3866 [g_3866, medium]:
                                           sweeping laser beam on (script
                                           5/6) */
extern byte sweepLaserScriptPos;        /* ds:3867 [g_3867, medium]:
                                           position in sweepLaserScript */
extern byte gunPodLeftX;                /* ds:3868 [g_3868, medium]:
                                           boss gun pods / cannons:
                                           left x */
extern byte gunPodRightX;               /* ds:3869 [g_3869, medium]:
                                           boss gun pods / cannons:
                                           right x */
extern byte gunPodY;                    /* ds:386A [g_386a, medium]:
                                           boss gun pods / cannons:
                                           y */
extern byte gunPodsMoving;              /* ds:386B [g_386b, medium]: gun
                                           pods move sideways (script 1/2) */
extern byte gunPodFrame;                /* ds:386C [g_386c, medium]: gun pod
                                           / boss cannon animation frame */
extern byte gunPodLeftStep;             /* ds:386E [g_386e, medium]: left
                                           gun pod x step (1 or 0xff) */
extern byte gunPodRightStep;            /* ds:386F [g_386f, medium]: right
                                           gun pod x step (1 or 0xff) */
extern byte gunPodScriptPos;            /* ds:3870 [g_3870, medium]:
                                           position in gunPodScript */
extern byte sweepLaserScript[];         /* ds:3882 [g_3882, high]: boss
                                           sweeping laser script */
extern byte gunPodScript[];             /* ds:3899 [g_3899, high]: boss
                                           gun pod / cannon script */
extern byte generatorOn1;               /* ds:3871 [g_3871, medium]:
                                           boss laser generator 1 (x 8)
                                           shown */
extern byte generatorOn2;               /* ds:3872 [g_3872, medium]:
                                           boss laser generator 2 (x
                                           0x16) shown */
extern byte generatorOn3;               /* ds:3873 [g_3873, medium]:
                                           boss laser generator 3 (x
                                           0x0f) shown; boss 2 gate
                                           laser */
extern byte generatorGlow1;             /* ds:3874 [g_3874, low]: glow tile
                                           at generator 1 */
extern byte generatorGlow2;             /* ds:3875 [g_3875, low]: glow tile
                                           at generator 2 */
extern byte generatorGlow3;             /* ds:3876 [g_3876, low]: glow tile
                                           at generator 3; boss 2 gate
                                           glow */
extern byte generatorScriptPos;         /* ds:3877 [g_3877, medium]:
                                           position in generatorScript /
                                           boss2GateScript */
extern byte generatorScript[];          /* ds:38B2 [g_38b2, high]: boss
                                           laser generator script */
#ifdef PLATFORM_SDL
#define generatorScriptArg (generatorScript + 1)
#else
extern byte generatorScriptArg[];       /* ds:38B3 [g_38b3, medium]:
                                           generatorScript + 1: jump target
                                           after command 20 */
#endif
extern byte turretOn1;                  /* ds:3878 [g_3878, low]: boss
                                           turret 1 (x 0x0a) active */
extern byte turretOn2;                  /* ds:3879 [g_3879, low]: boss
                                           turret 2 (x 0x18) active */
extern byte turretOn3;                  /* ds:387A [g_387a, low]: boss
                                           turret 3 (x 0x11) active */
extern byte turretScriptPos;            /* ds:387B [g_387b, medium]:
                                           position in turretScript */
extern byte turretScript[];             /* ds:38E4 [g_38e4, high]: boss
                                           turret script */
extern byte fighterWaveTimer;           /* ds:387C [g_387c, medium]: frames
                                           since the last fighter wave step
                                           (one step every 21 frames) */
extern byte fighterWaveScriptPos;       /* ds:387D [g_387d, medium]:
                                           position in the fighter wave
                                           script */
extern byte droneSpawnTimer;            /* ds:387E [g_387e, medium]: frames
                                           since the last drone/missile step
                                           (one step every 3 frames) */
extern byte droneScriptPos;             /* ds:387F [g_387f, medium]:
                                           position in the drone/missile
                                           script */
extern byte fighterWaveScript[];        /* ds:390A [g_390a, high]: boss
                                           fighter wave script */
extern byte droneScript[];              /* ds:391E [g_391e, high]: boss
                                           drone spawner script */
extern byte bossAnimFrame;              /* ds:385F [g_385f, medium]:
                                           boss: side tile animation
                                           frame 0..3 (also written into the
                                           map) */
extern byte bossGunTimer;               /* ds:3880 [g_3880, medium]: frames
                                           since the last gun step (one step
                                           every 5 frames) */
extern byte bossGunScriptPos;           /* ds:3881 [g_3881, medium]:
                                           position in the boss gun
                                           script */
extern byte bossGunScript[];            /* ds:3932 [g_3932, high]: boss
                                           gun script */

extern byte gunPodsAnimating;           /* ds:386D [g_386d, medium]:
                                           boss levels 2 and 3: boss cannons
                                           animate (script 3/4) */
extern byte bossFrame;                  /* ds:3946 [g_3946, medium]:
                                           boss levels 2 and 3: boss
                                           animation frame 0..3 */
extern byte isBossGateDown;             /* ds:3947 [g_3947, low]: bosses
                                           2 and 3: gate destroyed or a
                                           stage done, never read */
extern byte boss2GateScript[];          /* ds:3948 [g_3948, high]: second
                                           boss gate script */
extern byte boss2MissileScript[];       /* ds:397A [g_397a, high]: second
                                           boss missile script */
extern byte boss2GunScript[];           /* ds:3995 [g_3995, high]: second
                                           boss gun script */

extern byte boss3AimedFireOn;           /* ds:39AC [g_39ac, medium]: third
                                           boss: fire aimed shots from
                                           the centre (script commands) */
extern byte boss3FighterScript[];       /* ds:39AD [g_39ad, high]: third
                                           boss fighter wave script */
extern byte boss3MineScript[];          /* ds:39C1 [g_39c1, high]: third
                                           boss mine script */
extern byte boss3GunScript[];           /* ds:39DC [g_39dc, high]: third
                                           boss gun script */

/* end module 2D41, unit3.c */

#ifdef PLATFORM_SDL
#include "sdl/prototypes.h"

int   SB_IsVocPlaying(void);            /* digisnd.c */
void  SB_Shutdown(void);
int   GetVideoMode(void);                /* ega.c */
extern byte isGameReady;                /* main.c */
#endif

#endif
