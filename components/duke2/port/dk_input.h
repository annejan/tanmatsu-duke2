// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include "dk_platform.h"

void dk_input_start(void);
void dk_input_stop(void);
bool dk_input_poll(dkp_event_t* ev);

// The power button (dk_tanmatsu.c).
void dk_tanmatsu_leave(void);
