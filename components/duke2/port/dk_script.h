// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Input from a file, for a run with nobody at the keys: on a PC (host/) and
// on the badge (script.txt in the game's folder, in every build).
//
// A line is "<milliseconds since the start> <what>":
//   key <number>    down, and up 60 ms later: the number of a PC's keyboard in
//                   decimal (1 Esc, 28 Enter, 57 space, 72 up, 75 left,
//                   77 right, 80 down, 29 Ctrl, 56 Alt, 59 to 63 F1 to F5)
//   down <number>   a key goes down and stays down
//   up <number>
//   pad <buttons>   the gamepad's buttons (DKP_PAD_*), until the next line
//   test <number>   not in a release: 1 finishes the level (the last one: the
//                   episode), 2 kills Duke, 3 gives him 100000 points,
//                   11 to 14 end the level and go to the first one of an episode
//   shot            keep the picture that is on the screen
//   quit            as the power button
//   end             stop the program
// Lines that start with # are comments. The times must not go back.

#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dk_platform.h"

// False when there is no such file or it has no lines.
bool dk_script_load(const char* path);
// The next event that is due. "shot" and "end" are kept for the calls below.
bool dk_script_poll(uint32_t now_ms, dkp_event_t* ev);
bool dk_script_take_shot(void);
bool dk_script_ended(void);
