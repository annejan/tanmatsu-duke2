// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// A gamepad's buttons, by their place on an Xbox pad. The stick counts as the
// D-pad. What they do: dk_shell.c.

#pragma once

enum {
    DKP_PAD_A     = 1 << 0,
    DKP_PAD_B     = 1 << 1,
    DKP_PAD_X     = 1 << 2,
    DKP_PAD_Y     = 1 << 3,
    DKP_PAD_START = 1 << 4,
    DKP_PAD_BACK  = 1 << 5,
    DKP_PAD_LB    = 1 << 6,
    DKP_PAD_RB    = 1 << 7,
    DKP_PAD_UP    = 1 << 10,
    DKP_PAD_DOWN  = 1 << 11,
    DKP_PAD_LEFT  = 1 << 12,
    DKP_PAD_RIGHT = 1 << 13,
};
