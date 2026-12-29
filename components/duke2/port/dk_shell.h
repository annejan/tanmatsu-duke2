// SPDX-FileCopyrightText: 2016-2022 Nikolai Wuttke
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// In front of the files from Duke2Reconstructed (-include): what makes code
// for Turbo C 2, DOS and an EGA card compile here. Declarations and macros
// come from its headers COMMON.H, GAMEDEFS.H, DEFS.H, GFX.H and VARS.H.
//
// The state of the world is rigel's Context (dk_logic): the names of
// Duke2Reconstructed's variables stand for its members.

#pragma once

// The system's headers first: int is a macro from here on.
#include <ctype.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "rg_names.h"
#include "rigel/src/game_logic_classic/game.h"
#include "rg_unnames.h"

#include "dk_audio.h"
#include "dk_files.h"
#include "dk_platform.h"
#include "dk_shell_api.h"

extern Context dk_logic;

// Turbo C 2: an int has 16 bits.
#define int       short
#define far
#define huge
#define pascal
#define interrupt
#define register

typedef void (*InterruptHandler)(void);

#define REGISTERED_VERSION

// GAMEDEFS.H
#define RADAR_POS_X 288
#define RADAR_POS_Y 136
#undef HAS_TILE_ATTRIBUTE
#define HAS_TILE_ATTRIBUTE(tileIndex, attribute) \
    (int)(((tileIndex) & 0x8000) ? 0 : (gfxTilesetAttributes[(tileIndex) >> 3] & (attribute)))
#undef SHAKE_SCREEN
#define SHAKE_SCREEN(amount) SetScreenShift(amount)

// LVLHEAD.H has its own.
#undef READ_LVL_HEADER_WORD
#undef READ_LVL_ACTOR_DESC_ID
#undef READ_LVL_ACTOR_DESC_X
#undef READ_LVL_ACTOR_DESC_Y

// DOS

#ifndef O_BINARY
#define O_BINARY 0
#endif
#ifndef S_IWRITE
#define S_IWRITE 0200
#endif
#define open(name, ...) dk_open(name, __VA_ARGS__)
#define close(fd)       dk_close(fd)
#define filelength(fd)  dk_length(fd)
#define lseek(fd, offset, whence) dk_seek(fd, offset, whence)
#define _read(fd, buffer, size)   dk_read(fd, buffer, size)
#define _write(fd, buffer, size)  dk_write(fd, buffer, size)
#define _dos_read(fd, buffer, size, got) (*(got) = dk_read(fd, buffer, size), 0)
#define ultoa(value, text, base)  dk_ultoa(value, text)

// The timer's interrupt counted these, and the keyboard's set the last one.
// Loops that look at them do the work of the machine here: dk_poll().
#define sysTicksElapsed     (*dk_ticks())
#define sysFastTicksElapsed (*dk_fast_ticks())
#define kbLastScancode      (*dk_last_scancode())

// GFX.ASM: dk_ega.c
#include "dk_ega.h"

// Rigel's Context

#define sysTecMode                    dk_logic.sysTecMode
#define mapViewportHeight             dk_logic.mapViewportHeight
#define gfxFlashScreen                dk_logic.gfxFlashScreen
#define gfxScreenFlashColor           dk_logic.gfxScreenFlashColor
#define gmIsTeleporting               dk_logic.gmIsTeleporting
#define plCollectedLetters            dk_logic.plCollectedLetters
#define gmTeleportTargetPosX          dk_logic.gmTeleportTargetPosX
#define gmTeleportTargetPosY          dk_logic.gmTeleportTargetPosY
#define gmPlayerTookDamage            dk_logic.gmPlayerTookDamage
#define gfxTilesetAttributes          dk_logic.gfxTilesetAttributes
#define mapBottom                     dk_logic.mapBottom
#define mapWidthShift                 dk_logic.mapWidthShift
#define mapWidth                      dk_logic.mapWidth
#define gmCameraPosX                  dk_logic.gmCameraPosX
#define gmCameraPosY                  dk_logic.gmCameraPosY
#define mapData                       dk_logic.mapData
#define gfxActorInfoData              dk_logic.gfxActorInfoData
#define gmNumActors                   dk_logic.gmNumActors
#define gmBossActivated               dk_logic.gmBossActivated
#define gmRequestUnlockNextDoor       dk_logic.gmRequestUnlockNextDoor
#define gmCurrentEpisode              dk_logic.gmCurrentEpisode
#define gmCurrentLevel                dk_logic.gmCurrentLevel
#define gmActorStates                 dk_logic.gmActorStates
#define levelActorListSize            dk_logic.levelActorListSize
#define gfxCurrentDisplayPage         dk_logic.gfxCurrentDisplayPage
#define gmGameState                   dk_logic.gmGameState
#define inputMoveUp                   dk_logic.inputMoveUp
#define inputMoveDown                 dk_logic.inputMoveDown
#define inputMoveLeft                 dk_logic.inputMoveLeft
#define inputMoveRight                dk_logic.inputMoveRight
#define inputJump                     dk_logic.inputJump
#define inputFire                     dk_logic.inputFire
#define plRapidFireTimeLeft           dk_logic.plRapidFireTimeLeft
#define plScore                       dk_logic.plScore
#define mapParallaxHorizontal         dk_logic.mapParallaxHorizontal
#define mapHasReactorDestructionEvent dk_logic.mapHasReactorDestructionEvent
#define mapSwitchBackdropOnTeleport   dk_logic.mapSwitchBackdropOnTeleport
#define gmRngIndex                    dk_logic.gmRngIndex
#define plOnElevator                  dk_logic.plOnElevator
#define plAirlockDeathStep            dk_logic.plAirlockDeathStep
#define plBodyExplosionStep           dk_logic.plBodyExplosionStep
#define plDeathAnimationStep          dk_logic.plDeathAnimationStep
#define plState                       dk_logic.plState
#define plMercyFramesLeft             dk_logic.plMercyFramesLeft
#define plPosX                        dk_logic.plPosX
#define plPosY                        dk_logic.plPosY
#define gmBeaconPosX                  dk_logic.gmBeaconPosX
#define gmBeaconPosY                  dk_logic.gmBeaconPosY
#define plActorId                     dk_logic.plActorId
#define plAnimationFrame              dk_logic.plAnimationFrame
#define plKilledInShip                dk_logic.plKilledInShip
#define gmRequestUnlockNextForceField dk_logic.gmRequestUnlockNextForceField
#define plInteractAnimTicks           dk_logic.plInteractAnimTicks
#define plBlockLookingUp              dk_logic.plBlockLookingUp
#define mapHasEarthquake              dk_logic.mapHasEarthquake
#define gmEarthquakeCountdown         dk_logic.gmEarthquakeCountdown
#define gmEarthquakeThreshold         dk_logic.gmEarthquakeThreshold
#define gmReactorDestructionStep      dk_logic.gmReactorDestructionStep
#define gmNumMovingMapParts           dk_logic.gmNumMovingMapParts
#define plCloakTimeLeft               dk_logic.plCloakTimeLeft
#define gmMovingMapParts              dk_logic.gmMovingMapParts
#define gmCamerasDestroyed            dk_logic.gmCamerasDestroyed
#define gmCamerasInLevel              dk_logic.gmCamerasInLevel
#define gmWeaponsCollected            dk_logic.gmWeaponsCollected
#define gmWeaponsInLevel              dk_logic.gmWeaponsInLevel
#define gmMerchCollected              dk_logic.gmMerchCollected
#define gmMerchInLevel                dk_logic.gmMerchInLevel
#define gmTurretsDestroyed            dk_logic.gmTurretsDestroyed
#define gmTurretsInLevel              dk_logic.gmTurretsInLevel
#define gmOrbsLeft                    dk_logic.gmOrbsLeft
#define gmBombBoxesLeft               dk_logic.gmBombBoxesLeft
#define plAttachedSpider1             dk_logic.plAttachedSpider1
#define plAttachedSpider2             dk_logic.plAttachedSpider2
#define plAttachedSpider3             dk_logic.plAttachedSpider3
#define gmBossHealth                  dk_logic.gmBossHealth
#define gmRadarDishesLeft             dk_logic.gmRadarDishesLeft
#define gmExplodingSectionTicksElapsed dk_logic.gmExplodingSectionTicksElapsed
#define levelHeaderData               dk_logic.levelHeaderData
#define mmChunkSizes                  dk_logic.mmChunkSizes
#define mmChunkTypes                  dk_logic.mmChunkTypes
#define mmRawMem                      dk_logic.mmRawMem
#define mmMemTotal                    dk_logic.mmMemTotal
#define mmMemUsed                     dk_logic.mmMemUsed
#define mmChunksUsed                  dk_logic.mmChunksUsed
#define gmDifficulty                  dk_logic.gmDifficulty
#define plWeapon                      dk_logic.plWeapon
#define plAmmo                        dk_logic.plAmmo
#define plHealth                      dk_logic.plHealth
#define gmBeaconActivated             dk_logic.gmBeaconActivated

// VARS.H: what is left. dk_vars.c has them.

extern bool     mapParallaxBoth, mapBackdropAutoScrollX, mapBackdropAutoScrollY;
extern byte     mapSecondaryBackdrop;
extern byte     kbBindingUp, kbBindingDown, kbBindingLeft, kbBindingRight, kbBindingJump, kbBindingFire;
extern bool     kbKeyState[128];
extern bool     jsCalibrated, jsButton3, jsButton4;
extern int      jsThresholdRight, jsThresholdLeft, jsThresholdDown, jsThresholdUp;
extern word     sndCurrentMusicFileSize, sndOriginalMusicSize;
extern bool     sndMusicEnabled, sndSoundEnabled, sndUseSbSounds, sndUseAdLibSounds, sndUsePcSpeakerSounds;
extern dword    sndPackageHeader[412];
extern byte     sndAudioData[6072];
extern byte*    sndDigitizedSounds[50];
extern byte     sndCurrentPriority, sndCurrentPriorityFallback;
extern void *   sndInGameMusicBuffer, *sndMenuMusicBuffer;
extern int*     sndPreBossMusicData;
extern byte     plWeapon_hud, scriptPageIndex, uiReporterTalkAnimTicksLeft;
extern word     uiDemoTimeoutTime, uiMenuCursorPos, uiMessageBoxShift;
extern byte     uiMenuState, uiCurrentMenuId;
extern bool     uiDisplayPageChanged;
extern int      uiProgressBarState;
extern word     uiProgressBarTicksElapsed, uiProgressBarStepDelay;
extern char     uiHintMessageBuffer[128];
extern word     hudMessageCharsPrinted, hudMessageDelay;
extern bool     hudShowingHintMachineMsg;
extern char*    hudCurrentMessage;
extern byte     hudInventoryBlinkTimeLeft[NUM_INVENTORY_SLOTS + 1];
extern word     plInventory[NUM_INVENTORY_SLOTS + 1];
extern bool     gmTutorialsShown[NUM_TUTORIAL_IDS];
extern byte     gmSpeedIndex;
extern byte*    gfxLoadedSprites[MM_MAX_NUM_CHUNKS];
extern byte*    gfxMaskedTileData;
extern word     gfxPaletteForFade[16 * 3];
extern word *   bdOffsetTable, *bdOffsetTablePtr;
extern word     bdAutoScrollStep, bdAddress, destOffset, srcOffsetEnd;
extern word*    pCurrentTile;
extern word     tempTileBuffer[3000];
extern byte     fsGroupFileDict[4000];
extern char*    fsNameForErrorReport;
extern char     saveSlotNames[NUM_SAVE_SLOTS][SAVE_SLOT_NAME_MAX_LEN + 1];
extern char     gmHighScoreNames[NUM_HIGH_SCORE_ENTRIES][HIGH_SCORE_NAME_MAX_LEN + 1];
extern dword    gmHighScoreList[NUM_HIGH_SCORE_ENTRIES];
extern char     tempFilename[20];
extern int      flicFrameDelay, flicNextDelay;
extern byte     demoData[134];
extern int      demoFileFd;
extern word     demoFramesProcessed;
extern bool     demoIsPlaying, demoIsRecording, demoPlaybackAborted;
extern byte     debugSelectedFunction, debugLevelToWarpTo;

// The rest of the functions: COMMON.H and what it leaves out.
#include "common.h"

void WaitTicks(word ticks);
void AwaitVblank(void);
void SetPaletteEntry_16(word index, byte r, byte g, byte b);
void SetPaletteEntry_256(word index, word r, word g, word b);
void Quit(const char* quitMessage) __attribute__((noreturn));

// Sound cards: dk_audio.c. The port has all three.
#define AdLibPresent        true
#define SoundBlasterPresent true
#define InitPcSpeaker(useLookupTable, factor)
#define IsAdLibPlaying()       dk_audio_basic_playing(true)
#define IsPcSpeakerPlaying()   dk_audio_basic_playing(false)
#define StopAdLibSound()       dk_audio_basic_stop(true)
#define StopPcSpeakerSound()   dk_audio_basic_stop(false)
#define SB_IsSamplePlaying()   dk_audio_voc_playing()
#define SB_StopSound()         dk_audio_voc_stop()
#define SB_PlayVoc(data, head) dk_play_voc(data)

// dk_logic.c
extern Context dk_logic;
bool SpawnActorInSlot(word slot, word id, word x, word y);
void ClearParticles(void);
void ShowInGameMessage(char* message);
void DrawTileDebris(word tileValue, word x, word y);
void DrawActor(word id, word frame, word x, word y, word drawStyle);
void DrawWaterArea(word left, word top, word animStep);
void HUD_ShowOnRadar(word x, word y);
void HUD_DrawLetterIndicator(word id);
void HUD_DrawBossHealthBar(word health);
void HUD_RedrawAll(void);
void StopPreBossMusic(void);
void WriteSavedGame(char idChar);
byte ShowScriptedUI(char* scriptName, char* filename);
void dk_logic_actors(void);
void dk_logic_reset(void);
void dk_hud_forget(void);
word dk_boss_health(void);
void dk_enter_at_teleporter(void);
void dk_note_level(void);
void dk_play_voc(const byte* data);
void dk_check_options(void);
void dk_check_saved_game(void);
void dk_default_name(char* name);
bool dk_enter_save_name(word x, word y, char* name, word max);
void dk_saved(word slot);
