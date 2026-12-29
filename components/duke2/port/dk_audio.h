// SPDX-FileCopyrightText: 2016-2022 Nikolai Wuttke
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The sound cards. The AdLib plays the music and the simple effects, the
// Sound Blaster the recorded ones, and there is a PC's speaker. After
// MUSIC.C and BASICSND.C of Duke2Reconstructed.

#pragma once

#include <stdbool.h>
#include <stdint.h>

bool dk_audio_start(void);

// Music: IMF, words of (register, value) and of the 280ths of a second until
// the next one. It is copied, and starts again at its end.
void dk_audio_music(const void* data, uint32_t size);
void dk_audio_music_stop(void);
void dk_audio_music_reset(void);  // silences its notes
void dk_audio_music_enabled(bool enabled);
// Whether what plays is at its last notes: the logo ends with them.
// `also_off`: by the clock when the player has the music off.
bool dk_audio_music_at_end(bool also_off);

// The effects of AUDIOT.MNI: for the AdLib, or for the PC's speaker.
void dk_audio_basic(const uint8_t* sound, bool adlib);
bool dk_audio_basic_playing(bool adlib);
void dk_audio_basic_stop(bool adlib);

// The recorded ones, a VOC file.
void dk_audio_voc(const uint8_t* data, uint32_t size);
bool dk_audio_voc_playing(void);
void dk_audio_voc_stop(void);
