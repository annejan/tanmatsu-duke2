// SPDX-FileCopyrightText: 2016-2022 Nikolai Wuttke
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later

#include "dk_audio.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "adlibemu.h"
#include "dk_platform.h"
#include "dk_stats.h"

#define TIMER_HZ 280
#define PIT_HZ   1193182

// The levels of the three in the mix. By ear on a PC's recording this is
// close to a Sound Blaster Pro; the badge's speaker has the last word.
#define OPL_GAIN      2
#define VOC_GAIN      80
#define SPEAKER_LEVEL 5000

static bool started;

// Music

static uint8_t* music;
static uint32_t music_size, music_room, music_at;
static uint32_t music_ticks, music_next;
static bool     music_playing, music_enabled;
static uint32_t music_length;   // in ticks, for a player who has it off
static uint32_t unheard_since;  // in milliseconds

static uint16_t word16(const uint8_t* p) {
    return (uint16_t)(p[0] | p[1] << 8);
}

static void reset_channels(void) {
    adlib_write(0xBD, 0);
    // Not channel 0: it plays the effects.
    for (int i = 0; i < 8; i++) {
        adlib_write((Bitu)(0xB1 + i), 0);
    }
}

static void music_tick(void) {
    if (!music_playing || !music_enabled) {
        return;
    }
    while (music_at + 4 <= music_size && music_next <= music_ticks) {
        adlib_write(music[music_at], music[music_at + 1]);
        music_next = music_ticks + word16(music + music_at + 2);
        music_at += 4;
    }
    music_ticks++;
    if (music_at + 4 > music_size) {
        music_at    = 0;
        music_ticks = 0;
        music_next  = 0;
    }
}

void dk_audio_music(const void* data, uint32_t size) {
    size &= ~3u;
    if (!started || size == 0) {
        return;
    }
    dkp_audio_lock();
    reset_channels();
    music_playing = false;
    if (size > music_room) {
        free(music);
        music      = dkp_alloc(size);
        music_room = music != NULL ? size : 0;
    }
    if (music != NULL) {
        memcpy(music, data, size);
        music_size   = size;
        music_at     = 0;
        music_ticks  = 0;
        music_next   = 0;
        music_length = 0;
        for (uint32_t i = 0; i < size; i += 4) {
            music_length += word16(music + i + 2);
        }
        unheard_since = dkp_ticks_ms();
        music_playing = true;
    }
    dkp_audio_unlock();
}

void dk_audio_music_stop(void) {
    if (started) {
        dkp_audio_lock();
        reset_channels();
        music_playing = false;
        dkp_audio_unlock();
    }
}

void dk_audio_music_reset(void) {
    if (started) {
        dkp_audio_lock();
        reset_channels();
        dkp_audio_unlock();
    }
}

void dk_audio_music_enabled(bool enabled) {
    music_enabled = enabled;
}

bool dk_audio_music_at_end(bool also_off) {
    if (!started || !music_enabled || !music_playing) {
        return also_off && dkp_ticks_ms() - unheard_since > (started ? music_length * 1000 / TIMER_HZ : 8000);
    }
    return music_size - music_at <= 40;
}

// The simple effects

static const uint8_t *adlib_data, *speaker_data;
static uint32_t       adlib_left, speaker_left;
static uint8_t        adlib_block;
static uint32_t       speaker_period;  // half a wave, in 1/65536 samples; 0: silent
static uint32_t       speaker_phase;
static bool           speaker_high;

static void adlib_stop(void) {
    adlib_write(0xB0, 0);
    adlib_data = NULL;
    adlib_left = 0;
}

static void effects_tick(void) {
    if (adlib_data != NULL) {
        const uint8_t sample = *adlib_data++;
        if (sample != 0) {
            adlib_write(0xA0, sample);
            adlib_write(0xB0, adlib_block);
        } else {
            adlib_write(0xB0, 0);
        }
        if (--adlib_left == 0) {
            adlib_stop();
        }
    }
    if (speaker_data != NULL) {
        const uint32_t divisor = *speaker_data++ * 60u;
        // A half wave is divisor/2 of the timer's clock.
        speaker_period = (uint32_t)((uint64_t)divisor * DKP_AUDIO_RATE * 32768 / PIT_HZ);
        if (--speaker_left == 0) {
            speaker_data   = NULL;
            speaker_period = 0;
        }
    }
}

void dk_audio_basic(const uint8_t* sound, bool adlib) {
    if (!started) {
        return;
    }
    const uint32_t size = word16(sound) | (uint32_t)word16(sound + 2) << 16;
    const uint8_t* data = sound + 4;
    dkp_audio_lock();
    adlib_stop();
    if (adlib && size > 0) {
        // After the priority the instrument, modulator and carrier in turns:
        // characteristic, scale, attack, sustain, waveform. Six more bytes
        // are for the composer's tool. Then the octave and the notes.
        static const uint8_t REGISTERS[5] = {0x20, 0x40, 0x60, 0x80, 0xE0};
        const uint8_t*       instrument   = data + 2;
        adlib_block                       = (uint8_t)((data[18] & 7) << 2 | 0x20);
        for (int i = 0; i < 5; i++) {
            adlib_write(REGISTERS[i], instrument[2 * i]);
            adlib_write((Bitu)(REGISTERS[i] + 3), instrument[2 * i + 1]);
        }
        adlib_write(0xC0, 0);
        adlib_data = data + 19;
        adlib_left = size;
    } else if (size > 0) {
        speaker_data = data + 2;
        speaker_left = size;
    }
    dkp_audio_unlock();
}

bool dk_audio_basic_playing(bool adlib) {
    return adlib ? adlib_left != 0 : speaker_left != 0;
}

void dk_audio_basic_stop(bool adlib) {
    if (started) {
        dkp_audio_lock();
        if (adlib) {
            adlib_stop();
        } else {
            speaker_data   = NULL;
            speaker_left   = 0;
            speaker_period = 0;
        }
        dkp_audio_unlock();
    }
}

// The recorded ones. All are decoded when they start, into the one of two
// buffers that is not playing.

#define VOC_SAMPLES (48 * 1024)
static uint8_t           voc_buffer[2][VOC_SAMPLES];
static const uint8_t*    voc;
static volatile uint32_t voc_count;  // 0: nothing plays
static uint32_t          voc_at, voc_step;
static int               voc_next;

// Creative's ADPCM: a nibble has a sign and a size, and the step follows the
// size.
typedef struct {
    int value, step;
} adpcm_t;

static uint8_t adpcm(adpcm_t* a, int bits, int code) {
    const int sign = code >> (bits - 1);
    const int size = code & ((1 << (bits - 1)) - 1);
    int       delta, up, last;
    if (bits == 4) {
        delta = a->step == 0 ? size : (2 * size + 1) << (a->step - 1);
        up    = 5;
        last  = 3;
    } else if (bits == 3) {
        delta = a->step == 0 ? size : a->step == 4 ? (2 * size + 1) * 5 : (2 * size + 1) << (a->step - 1);
        up    = 3;
        last  = 4;
    } else {
        delta = a->step == 0 ? size : (2 * size + 1) << (a->step - 1);
        up    = 1;
        last  = 4;
    }
    a->value += sign ? -delta : delta;
    a->value = a->value < 0 ? 0 : (a->value > 255 ? 255 : a->value);
    if (size >= up && a->step < last) {
        a->step++;
    } else if (size == 0 && a->step > 0) {
        a->step--;
    }
    return (uint8_t)a->value;
}

static uint32_t decode_voc(const uint8_t* data, uint32_t size, uint8_t* out, uint32_t* rate) {
    uint32_t n = 0;
#define PUT(sample)            \
    do {                       \
        const uint8_t s = (sample); \
        if (n < VOC_SAMPLES) { \
            out[n++] = s;      \
        }                      \
    } while (0)
    *rate = 0;
    if (size < 26 || memcmp(data, "Creative Voice File", 19) != 0) {
        return 0;
    }
    uint32_t at = word16(data + 20);
    while (at + 4 <= size && data[at] != 0) {
        const uint32_t length = data[at + 1] | (uint32_t)data[at + 2] << 8 | (uint32_t)data[at + 3] << 16;
        const uint8_t* block  = data + at + 4;
        if (length > size - at - 4) {
            break;
        }
        if (data[at] == 1 && length > 3) {
            const uint32_t block_rate = 1000000u / (256u - block[0]);
            *rate                     = *rate == 0 ? block_rate : *rate;
            const uint8_t* end        = block + length;
            const int      packing    = block[1];
            const uint8_t* p          = block + 2;
            adpcm_t        a          = {.value = *p};
            if (packing != 0) {
                PUT(*p++);
            }
            for (; p < end; p++) {
                switch (packing) {
                    case 0:
                        PUT(*p);
                        break;
                    case 1:
                        PUT(adpcm(&a, 4, *p >> 4));
                        PUT(adpcm(&a, 4, *p & 15));
                        break;
                    case 2:
                        PUT(adpcm(&a, 3, *p >> 5));
                        PUT(adpcm(&a, 3, *p >> 2 & 7));
                        PUT(adpcm(&a, 3, (*p & 3) << 1));
                        break;
                    case 3:
                        PUT(adpcm(&a, 2, *p >> 6));
                        PUT(adpcm(&a, 2, *p >> 4 & 3));
                        PUT(adpcm(&a, 2, *p >> 2 & 3));
                        PUT(adpcm(&a, 2, *p & 3));
                        break;
                    default:
                        break;
                }
            }
        } else if (data[at] == 3 && length >= 3 && *rate != 0) {
            const uint32_t quiet_rate = 1000000u / (256u - block[2]);
            for (uint32_t left = (uint32_t)((uint64_t)(word16(block) + 1u) * *rate / quiet_rate); left > 0; left--) {
                PUT(128);
            }
        }
        at += 4 + length;
    }
#undef PUT
    return n;
}

void dk_audio_voc(const uint8_t* data, uint32_t size) {
    if (!started || data == NULL) {
        return;
    }
    uint8_t* const out = voc_buffer[voc_next];
    uint32_t       rate;
    const uint32_t count = decode_voc(data, size, out, &rate);
    dkp_audio_lock();
    voc_next  = !voc_next;
    voc       = out;
    voc_at    = 0;
    voc_step  = (uint32_t)(((uint64_t)rate << 14) / DKP_AUDIO_RATE);
    voc_count = count;
    dkp_audio_unlock();
}

bool dk_audio_voc_playing(void) {
    return voc_count != 0;
}

void dk_audio_voc_stop(void) {
    if (started) {
        dkp_audio_lock();
        voc_count = 0;
        dkp_audio_unlock();
    }
}

// The mix

#define TICK_SAMPLES ((uint32_t)(((uint64_t)DKP_AUDIO_RATE << 16) / TIMER_HZ))
#define CHUNK        160

static int32_t extra_sample(void) {
    int32_t v = 0;
    if (voc_count != 0) {
        const uint32_t i = voc_at >> 14;
        const int32_t  a = voc[i] - 128;
        const int32_t  b = i + 1 < voc_count ? voc[i + 1] - 128 : 0;
        v += (a * 16384 + (b - a) * (int32_t)(voc_at & 16383)) / 16384 * VOC_GAIN;
        voc_at += voc_step;
        if (voc_at >> 14 >= voc_count) {
            voc_count = 0;
        }
    }
    if (speaker_period != 0) {
        v += speaker_high ? SPEAKER_LEVEL : -SPEAKER_LEVEL;
        speaker_phase += 65536;
        if (speaker_phase >= speaker_period) {
            speaker_phase = speaker_period > 65536 ? speaker_phase - speaker_period : 0;
            speaker_high  = !speaker_high;
        }
    }
    return v;
}

static void fill(int16_t* samples, int frames) {
    static uint32_t to_tick;  // samples until the next tick, 16.16
    static bool     second;
    const uint32_t  start = dkp_micros();
    for (int done = 0; done < frames;) {
        int16_t mono[CHUNK];
        // The lock only for a chunk: the game waits for it with every effect.
        dkp_audio_lock();
        while (to_tick < 65536) {
            to_tick += TICK_SAMPLES;
            music_tick();
            second = !second;
            if (second) {
                effects_tick();
            }
        }
        int n = frames - done;
        n     = n < CHUNK ? n : CHUNK;
        n     = (uint32_t)n < to_tick >> 16 ? n : (int)(to_tick >> 16);
        adlib_getsample(mono, n);
        for (int i = 0; i < n; i++) {
            int32_t v = mono[i] * OPL_GAIN + extra_sample();
            v         = v < -32768 ? -32768 : (v > 32767 ? 32767 : v);
            samples[2 * (done + i)]     = (int16_t)v;
            samples[2 * (done + i) + 1] = (int16_t)v;
        }
        dkp_audio_unlock();
        to_tick -= (uint32_t)n << 16;
        done += n;
    }
    dk_count_mix(dkp_micros() - start, samples, frames);
}

bool dk_audio_start(void) {
    adlib_init(DKP_AUDIO_RATE);
    adlib_write(0x01, 0x20);  // the waveforms can be chosen
    started = dkp_audio_start(fill);
    return started;
}
