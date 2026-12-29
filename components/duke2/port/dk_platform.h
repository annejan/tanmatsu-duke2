// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// What the port's engine side needs from the machine below it. The badge has
// it in dk_tanmatsu.c, a PC in host/host_platform.c.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The largest picture.
#define DKP_MAX_W 320
#define DKP_MAX_H 200

#define DKP_AUDIO_RATE 44100

typedef enum {
    DKP_NONE = 0,
    DKP_KEY_DOWN,  // code: a PC keyboard's number for the key (set 1, 1 to 127)
    DKP_KEY_UP,
    DKP_PAD,  // code: all buttons of the gamepad that are down now (dk_pad.h)
    DKP_QUIT,
    DKP_TEST,  // from a script: dk_test()
} dkp_event_type_t;

typedef struct {
    dkp_event_type_t type;
    uint32_t         code;
} dkp_event_t;

// A picture of DKP_MAX_W x DKP_MAX_H RGB565 pixels that nothing reads now.
// Between two pictures its number stays the same buffer (0 to 2).
uint16_t* dkp_picture(int* number);
// Shows the left w pixels and top h lines of it, lines w pixels apart, as
// large as fits. A pixel is `aspect` times as tall as it is wide.
void dkp_present(const uint16_t* picture, int w, int h, float aspect);

// Memory for free(), in PSRAM.
void* dkp_alloc(size_t bytes);

uint32_t dkp_ticks_ms(void);
uint32_t dkp_micros(void);
void     dkp_delay_ms(uint32_t ms);

bool dkp_poll(dkp_event_t* ev);

// Fills `frames` stereo frames of signed 16 bit at DKP_AUDIO_RATE.
typedef void (*dkp_audio_fill_t)(int16_t* samples, int frames);
bool dkp_audio_start(dkp_audio_fill_t fill);
void dkp_audio_stop(void);
void dkp_audio_lock(void);  // the same task may take it more than once
void dkp_audio_unlock(void);

// A line of the engine's, for the log. `error`: it went to stderr.
void dkp_log(bool error, const char* line);

// The game's files, and the port's own.
const char* dkp_data_dir(void);
const char* dkp_save_dir(void);

// The end of the program. status 0 is a normal end. `why` goes on the screen
// when it is not.
void dkp_exit(int status, const char* why) __attribute__((noreturn));

// Counted on the engine's side, for the heartbeat line. A call takes the
// numbers and sets them to zero.
typedef struct {
    uint32_t frames;      // pictures presented
    uint32_t convert_us;  // making the picture for the panel
    uint32_t present_us;  // in dkp_picture() and dkp_present()
    uint32_t mix_us;      // in the sound callback
    uint32_t mix_worst;   // the longest one
    uint32_t mix_frames;  // stereo frames made
    uint32_t mix_peak;    // the loudest sample, to 32768
    uint32_t delay_us;    // waiting: the time the game had to spare
} dkp_stats_t;
void dkp_take_stats(dkp_stats_t* out);
