// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The machine under the game's code: time, keys, the picture, the end.

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Takes the input that came in, moves the timers, and shows the picture when
// it changed. Sleeps when no tick went by since the last call.
void dk_poll(void);

uint16_t* dk_ticks(void);       // 140 a second
uint32_t* dk_fast_ticks(void);  // 280 a second
uint8_t*  dk_last_scancode(void);

// Waits until the next step of the game: ticks/120 of a second after the
// last one. (The original waits `ticks` of its 140 a second and then draws;
// RigelEngine's author measured 15 steps a second in all at the normal 8.)
void dk_frame_wait(uint16_t ticks);

// What the gamepad's buttons are now. The game itself sets GAME in
// dk_frame_wait(), and any other wait sets MENU.
typedef enum {
    DK_CTX_MENU,
    DK_CTX_GAME,
    DK_CTX_TEXT,  // a name is typed
    DK_CTX_BIND,  // the game asks for a key to use
} dk_context_t;
void dk_context(dk_context_t context);

// The timer moves the bar of the loading screen. dk_logic.c.
void dk_progress_bar(void);

char* dk_ultoa(uint32_t value, char* text);

// What a script asks for, to see the rest of the game: see dk_script.h.
void dk_test(uint32_t number);

// A line for the log.
void dk_note(const char* format, ...) __attribute__((format(printf, 1, 2)));

// A film of 320x200 in 256 colours. False when it is not there. True when a
// key ended it.
bool dk_flic_play(const char* name, uint16_t type, int repetitions);

// The game. Does not return.
void dk_run(void);
void DK_Main(void);
// Its options to the card, and back to the launcher.
void dk_leave(void) __attribute__((noreturn));
void WriteOptionsFile(void);
