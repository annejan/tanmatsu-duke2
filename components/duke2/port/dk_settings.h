// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// What the port keeps on the card, in settings.txt in the save folder: a
// name and a number on each line.

#pragma once

#include <stdbool.h>

typedef struct {
    int volume;   // 0 to 100, or -1: the player set none in the game, and the launcher's counts
    int picture;  // 0: fills the panel, 1: the shape of a 4:3 monitor
} dk_settings_t;

extern dk_settings_t dk_settings;

void dk_settings_load(void);
// Writes them when one has changed since the last time. A badge that loses
// its power in the middle keeps the old file.
bool dk_settings_save(void);
