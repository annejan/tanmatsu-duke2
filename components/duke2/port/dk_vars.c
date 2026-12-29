// SPDX-FileCopyrightText: 2016-2022 Nikolai Wuttke
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// VARS.C of Duke2Reconstructed, without what is in rigel's Context.
// Compiled with dk_shell.h in front.

Context dk_logic;

bool mapParallaxBoth, mapBackdropAutoScrollX, mapBackdropAutoScrollY;
byte mapSecondaryBackdrop;
byte kbBindingUp, kbBindingDown, kbBindingLeft, kbBindingRight, kbBindingJump, kbBindingFire;
bool kbKeyState[128];
bool jsCalibrated, jsButton3, jsButton4;
int  jsThresholdRight, jsThresholdLeft, jsThresholdDown, jsThresholdUp;

word  sndCurrentMusicFileSize, sndOriginalMusicSize;
bool  sndMusicEnabled, sndSoundEnabled, sndUseSbSounds, sndUseAdLibSounds, sndUsePcSpeakerSounds;
dword sndPackageHeader[412];
byte  sndAudioData[6072];
byte* sndDigitizedSounds[50];
byte  sndCurrentPriority, sndCurrentPriorityFallback;
void *sndInGameMusicBuffer, *sndMenuMusicBuffer;
int*  sndPreBossMusicData;

byte plWeapon_hud, scriptPageIndex, uiReporterTalkAnimTicksLeft;
word uiDemoTimeoutTime, uiMenuCursorPos, uiMessageBoxShift;
byte uiMenuState, uiCurrentMenuId;
bool uiDisplayPageChanged;
int  uiProgressBarState;
word uiProgressBarTicksElapsed, uiProgressBarStepDelay;
char uiHintMessageBuffer[128];

word  hudMessageCharsPrinted, hudMessageDelay;
bool  hudShowingHintMachineMsg;
char* hudCurrentMessage;
byte  hudInventoryBlinkTimeLeft[NUM_INVENTORY_SLOTS + 1];
word  plInventory[NUM_INVENTORY_SLOTS + 1];

bool  gmTutorialsShown[NUM_TUTORIAL_IDS];
byte  gmSpeedIndex;
char  gmHighScoreNames[NUM_HIGH_SCORE_ENTRIES][HIGH_SCORE_NAME_MAX_LEN + 1];
dword gmHighScoreList[NUM_HIGH_SCORE_ENTRIES];

byte* gfxLoadedSprites[MM_MAX_NUM_CHUNKS];
byte* gfxMaskedTileData;
word  gfxPaletteForFade[16 * 3];
word *bdOffsetTable, *bdOffsetTablePtr;
word  bdAutoScrollStep, bdAddress, destOffset, srcOffsetEnd;
word* pCurrentTile;
word  tempTileBuffer[3000];

byte  fsGroupFileDict[4000];
char* fsNameForErrorReport;
char  saveSlotNames[NUM_SAVE_SLOTS][SAVE_SLOT_NAME_MAX_LEN + 1];
char  tempFilename[20];

int  flicFrameDelay, flicNextDelay;
byte demoData[134];
int  demoFileFd;
word demoFramesProcessed;
bool demoIsPlaying, demoIsRecording, demoPlaybackAborted;
byte debugSelectedFunction, debugLevelToWarpTo;
