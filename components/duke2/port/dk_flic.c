// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Autodesk FLI films, the three kinds of chunk that the game's five have. The
// whole film is in memory. A chunk that leaves the picture or the file ends
// the film.

#include <stdlib.h>
#include "dk_audio.h"
#include "dk_ega.h"
#include "dk_files.h"
#include "dk_platform.h"
#include "dk_shell_api.h"

#define WIDTH        320
#define HEIGHT       200
#define FILE_HEAD    128
#define FILE_TYPE    0xAF11
#define FRAME_HEAD   16
#define FRAME_TYPE   0xF1FA
#define CHUNK_HEAD   6
#define CHUNK_COLORS 11
#define CHUNK_DELTA  12
#define CHUNK_RUNS   15
#define LOGO         8  // VT_APOGEE_LOGO of common.h

// video1.c: sets the time of the frame, and starts its sound.
void             OnNewVideoFrame(uint16_t type, int16_t frame);
extern int16_t   flicFrameDelay;

typedef struct {
    const uint8_t *at, *end;
} bytes_t;

static bool has(const bytes_t* b, uint32_t n) {
    return (uint32_t)(b->end - b->at) >= n;
}

static uint32_t get(bytes_t* b, int n) {
    uint32_t v = 0;
    if (!has(b, (uint32_t)n)) {
        b->at = b->end;
        return 0;
    }
    for (int i = 0; i < n; i++) {
        v |= (uint32_t)*b->at++ << (8 * i);
    }
    return v;
}

static void colors(bytes_t b) {
    int start = 0;
    for (uint32_t packets = get(&b, 2); packets > 0; packets--) {
        start += (int)get(&b, 1);
        int count = (int)get(&b, 1);
        count     = count == 0 ? 256 : count;
        for (; count > 0 && has(&b, 3); count--, start++, b.at += 3) {
            if (start < 256) {
                dk_vga_color(start, b.at[0], b.at[1], b.at[2]);
            }
        }
    }
}

// `count` pixels of one line, copied or all of one colour. Returns where the
// line goes on, or -1.
static int put(bytes_t* b, uint8_t* line, int x, int count, bool repeat) {
    if (x + count > WIDTH || !has(b, repeat ? 1 : (uint32_t)count)) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        line[x + i] = repeat ? *b->at : b->at[i];
    }
    b->at += repeat ? 1 : count;
    return x + count;
}

static bool runs(bytes_t b, uint8_t* picture) {
    for (int y = 0; y < HEIGHT; y++) {
        get(&b, 1);  // how many packets: not true for wide films
        for (int x = 0; x < WIDTH;) {
            const int8_t size = (int8_t)get(&b, 1);
            x = size == 0 ? -1 : put(&b, picture + y * WIDTH, x, abs(size), size > 0);
            if (x < 0) {
                return false;
            }
        }
    }
    return true;
}

static bool delta(bytes_t b, uint8_t* picture) {
    uint32_t y     = get(&b, 2);
    uint32_t lines = get(&b, 2);
    for (; lines > 0; lines--, y++) {
        if (y >= HEIGHT) {
            return false;
        }
        int x = 0;
        for (uint32_t packets = get(&b, 1); packets > 0; packets--) {
            x += (int)get(&b, 1);
            const int8_t size = (int8_t)get(&b, 1);
            x                 = put(&b, picture + y * WIDTH, x, abs(size), size < 0);
            if (x < 0) {
                return false;
            }
        }
    }
    return true;
}

// Draws the frame at `b` and moves `b` to the next one.
static bool frame(bytes_t* b) {
    if (!has(b, FRAME_HEAD)) {
        return false;
    }
    const uint8_t* start = b->at;
    const uint32_t size  = get(b, 4);
    if (get(b, 2) != FRAME_TYPE || size < FRAME_HEAD || size > (uint32_t)(b->end - start)) {
        return false;
    }
    uint32_t chunks = get(b, 2);
    bytes_t  rest   = {start + FRAME_HEAD, start + size};
    b->at           = start + size;
    for (; chunks > 0; chunks--) {
        const uint8_t* chunk  = rest.at;
        const uint32_t length = get(&rest, 4);
        const uint32_t type   = get(&rest, 2);
        if (length < CHUNK_HEAD || length > (uint32_t)(rest.end - chunk)) {
            return false;
        }
        const bytes_t data = {chunk + CHUNK_HEAD, chunk + length};
        rest.at            = chunk + length;
        if (type == CHUNK_COLORS) {
            colors(data);
        } else if ((type == CHUNK_RUNS && !runs(data, dk_vga_pixels())) ||
                   (type == CHUNK_DELTA && !delta(data, dk_vga_pixels()))) {
            return false;
        }
    }
    dk_ega_dirty = true;
    return true;
}

// False when a key was pressed, or the logo's music is over.
static bool wait(bool logo) {
    const uint32_t from = *dk_fast_ticks();
    do {
        if ((*dk_last_scancode() & 0x80) == 0 || dk_audio_music_at_end(logo)) {
            return false;
        }
    } while (*dk_fast_ticks() - from < (uint32_t)flicFrameDelay);
    return true;
}

bool dk_flic_play(const char* name, uint16_t type, int repetitions) {
    uint32_t       size;
    uint8_t* const film = dk_whole_file(name, &size);
    if (film == NULL) {
        dk_note("Without the film %s", name);
        return false;
    }
    dk_note("Film %s: %u bytes", name, (unsigned)size);
    bool     stopped = false, whole = false;
    bytes_t  b = {film, film + size};
    uint32_t frames;
    if (size > FILE_HEAD && (get(&b, 4), get(&b, 2)) == FILE_TYPE && (frames = get(&b, 2)) > 0 &&
        get(&b, 2) == WIDTH && get(&b, 2) == HEIGHT) {
        b.at  = film + FILE_HEAD;
        whole = frame(&b);
        if (whole) {
            OnNewVideoFrame(type, 0);
            stopped = !wait(type == LOGO);
        }
        // The last frame of the file leads back to the first one. The last
        // time it stays out.
        const uint8_t* second = b.at;
        for (int r = 0; r < repetitions && whole && !stopped; r++) {
            b.at = second;
            for (uint32_t i = 0; i < frames - (r + 1 == repetitions ? 1 : 0) && !stopped; i++) {
                whole = frame(&b);
                if (!whole) {
                    break;
                }
                OnNewVideoFrame(type, (int16_t)(i + 1 == frames ? 0 : i + 1));
                stopped = !wait(type == LOGO);
            }
        }
    }
    if (!whole) {
        dkp_log(true, "The film is not whole");
    }
    free(film);
    return stopped;
}
