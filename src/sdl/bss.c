/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * The game's uninitialized variables, in their order in the original's data
 * segment. On DOS, Strykore's bss.asm places them at their original addresses.
 */
#include "../stryker.h"

byte actorDir[40];                  /* ds:46D4 */
byte actorRate[86];                 /* ds:46FC */
byte soundFilePriority[142];        /* ds:4752 */
int16 actorHP[44];                  /* ds:47E0 */
byte isNewSound;                    /* ds:4838 */
byte activeSoundIndex;              /* ds:4840 */
word levelFlags;                    /* ds:4848 */
word levelHeaderByte2;              /* ds:484A */
byte *actors2Tiles;                 /* ds:484C */
byte *actors3Tiles;                 /* ds:4850 */
byte *fontTiles;                    /* ds:4858 */
byte *introTiles;                   /* ds:486A */
int16 sceneryTile1[20];             /* ds:486E */
int16 sceneryTile2[21];             /* ds:4896 */
Thing4A5A explosions[50];           /* ds:48C0 */
word *soundData2;                   /* ds:4A54 */
word isLevelEnding;                 /* ds:4A58 */
Thing4A5A turrets[10];              /* ds:4A5A */
byte *statusFontTiles;              /* ds:4AAE */
byte cmdNorth;                      /* ds:4AB2 */
PlayerShot playerShots[35];         /* ds:4AB4 */
byte isKeyD;                        /* ds:4C62 */
byte *musicBuffer;                  /* ds:4C64 */
int16 joystickBandRight[3];         /* ds:4C68 */
int16 joystickBandBottom[3];        /* ds:4C6E */
byte isKeyG;                        /* ds:4C74 */
byte cmdSouth;                      /* ds:4C75 */
byte cmdFire;                       /* ds:4C76 */
int16 specialWeaponX[2];            /* ds:4C78 */
byte *mapData;                      /* ds:4C7C */
byte cmdBomb;                       /* ds:4C80 */
int16 specialWeaponY[2];            /* ds:4C82 */
byte isKeyO;                        /* ds:4C86 */
byte cmdWest;                       /* ds:4C87 */
byte tileAttributes[512];           /* ds:4C88; 500 in the original, but the boss levels
                                       look up tiles 510 and 511, and find zeros */
EGA_PTR egaMemory;                  /* ds:4E7C */
int16 specialWeaponState[2];        /* ds:4EBE */
int16 sceneryX[20];                 /* ds:4EC2 */
int16 joystickBandLeft[3];          /* ds:4EEA */
int16 joystickBandTop[3];           /* ds:4EF0 */
int16 sceneryY[23];                 /* ds:4EF6 */
int16 slowFrameCount;               /* ds:4F24 */
Thing4A5A enemyBullets[20];         /* ds:4F26 */
int16 sceneryKind[22];              /* ds:4FCE */
byte cmdEast;                       /* ds:4FFB */
byte lastScancode;                  /* ds:4FFC */
int16 specialWeaponSubStep[2];      /* ds:5006 */
word actorTile[40];                 /* ds:5010 */
byte enableSpeaker;                 /* ds:5061 */
word actorTile2[40];                /* ds:5062 */
int16 miniBossX;                    /* ds:50B2 */
int16 specialWeaponKind[2];         /* ds:50B4 */
int16 miniBossY;                    /* ds:50B8 */
int16 scenerySpeed[20];             /* ds:50BA */
int16 sceneryUnused[22];            /* ds:50E2 */
word *soundData1;                   /* ds:510E */
int16 optionX[2];                   /* ds:519E */
int16 demoInput[1002];              /* ds:51AA */
int16 optionY[2];                   /* ds:597E */
byte *maskedTiles;                  /* ds:598A */
byte miniBossPathPos;               /* ds:598E */
byte miniBossHP;                    /* ds:598F */
int16 specialWeaponPathPos[2];      /* ds:5990 */
word joystickBtn1Bombs;             /* ds:5994 */
int16 frameMod13;                   /* ds:5996 */
int16 actorX[46];                   /* ds:5998 */
int16 actorY[40];                   /* ds:59F4 */
byte isNorthKeyDown;                /* ds:5A44 */
byte actorDeathState[40];           /* ds:5A4A */
byte actorVariant[42];              /* ds:5A72 */
byte optionHP[2];                   /* ds:5A9C */
byte *fullscreenImage;              /* ds:5A9E */
int16 demoHoldCount;                /* ds:5AA2 */
int16 isFlipAfterWait;              /* ds:5AA4 */
QueuedActor queuedA[450];           /* ds:5AA6 */
word *soundDataPtr[50];             /* ds:6532 */
word demoInputBits;                 /* ds:65FA */
word actorTile3[40];                /* ds:65FC */
byte actorExplosion[40];            /* ds:664C */
EGA_PTR egaTileMem;                 /* ds:6674 */
word actorScore[40];                /* ds:6678 */
byte actorAnimFrame[40];            /* ds:66C8 */
byte isJoystickReady;               /* ds:66F0 */
byte isSouthKeyDown;                /* ds:66F1 */
byte demoStartLevel;                /* ds:66F2 */
byte isFireKeyDown;                 /* ds:66F3 */
byte *fontBackground;               /* ds:670A */
byte isBombKeyDown;                 /* ds:670E */
byte miniBossPickupKind;            /* ds:670F */
byte isWestKeyDown;                 /* ds:6716 */
int16 lastActor;                    /* ds:6724 */
byte actorClass[40];                /* ds:6728 */
int16 demoInputPos;                 /* ds:6750 */
byte optionPathPos[2];              /* ds:6754 */
byte isEastKeyDown;                 /* ds:676F */
byte actorType[40];                 /* ds:6770 */
byte actorStep[40];                 /* ds:6844 */
QueuedActor queuedB[101];           /* ds:686C */
byte actorWidth[43];                /* ds:6ACA */
byte actorTimer[40];                /* ds:6AF5 */
byte actorHeight[43];               /* ds:6B1D */
byte activeSoundPriority;           /* ds:6B48 */
char groupEntryName[20];            /* ds:6B4C */
char groupHeader[1420];             /* ds:6B60 */
dword groupEntryLength;             /* ds:70D8 */
byte *digiSounds[32];               /* ds:70DC */
byte starX[25];                     /* ds:715E */
byte starY[25];                     /* ds:7177 */
byte starKind[25];                  /* ds:7190 */
char *memBlocks[10];                /* ds:71A9 */
byte timerCountAdLib;               /* ds:71D2 */
byte timerCountChain;               /* ds:71D4 */
int16 *musicDataHead;               /* ds:71D5 */
byte enableAdLib;                   /* ds:71D9 */
int32 musicNextDue;                 /* ds:71DA */
word musicDataLeft;                 /* ds:71DE */
dword soundSampleLength[31];        /* ds:71E0 */
int16 *musicDataPtr;                /* ds:725C */
int32 musicTickCount;               /* ds:7264 */
word musicDataLength;               /* ds:7268 */
word musicLength;                   /* ds:726A */
