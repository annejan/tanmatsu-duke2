// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#define DK_SD_MOUNT "/sd"
#define DK_FOLDER   "/duke2"  // as the player sees it on the card
#define DK_GAME_DIR DK_SD_MOUNT DK_FOLDER  // the game, what it saves, the log
#define DK_DOS_DIR  DK_SD_MOUNT "/dosbox/duke2"  // the game for DOSBox: only read
#define DK_RECORD   DK_GAME_DIR "/test-record.txt"

// Shows a text until a key goes down, then starts the launcher.
typedef void (*dk_fatal_fn)(const char* text);

// The folder of the game's files. The text must stay.
void dk_tanmatsu_set_folder(const char* data);
// Starts the game on a task of its own and returns.
void dk_tanmatsu_start(dk_fatal_fn fatal);
