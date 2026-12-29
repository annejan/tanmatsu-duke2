// SPDX-FileCopyrightText: 2016-2022 Nikolai Wuttke
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later

#include "dk_ega.h"
#include <string.h>

#define STRIDE    40  // bytes of one plane in a line; a byte has 8 pixels
#define WIDTH     320
#define HEIGHT    200
#define PAGE_SIZE 0x2000
#define ROWS      25

bool dk_ega_dirty;

// A pixel for each bit of a plane. A tile is 8 aligned bytes.
static uint8_t  vram[0x10000 * 8] __attribute__((aligned(64)));
static uint16_t draw_base;
static uint16_t display_base;
static uint16_t video_mode = DK_VIDEO_EGA;
static uint8_t  write_mode;
static uint8_t  map_mask = 15;
static uint8_t  shift;
static uint8_t  palette[256][3];
static uint16_t palette565[256];

// The four pixels of a nibble, one byte each, the first pixel lowest.
static const uint32_t SPREAD[16] = {
    0x00000000, 0x01000000, 0x00010000, 0x01010000, 0x00000100, 0x01000100, 0x00010100, 0x01010100,
    0x00000001, 0x01000001, 0x00010001, 0x01010001, 0x00000101, 0x01000101, 0x00010101, 0x01010101,
};

void dk_ega_mode(uint8_t mode) {
    write_mode = mode;
}

void dk_ega_map_mask(uint8_t mask) {
    map_mask = mask;
}

static void drawn(void) {
    if (draw_base == display_base) {
        dk_ega_dirty = true;
    }
}

static uint32_t* at(uint16_t offset) {
    return (uint32_t*)(vram + (uint32_t)offset * 8);
}

void SetVideoMode(uint16_t mode) {
    memset(vram, 0, sizeof(vram));
    video_mode   = mode;
    draw_base    = 0;
    display_base = 0;
    write_mode   = 0;
    map_mask     = 15;
    dk_ega_dirty = true;
}

void SetDrawPage(uint16_t page) {
    draw_base = page * PAGE_SIZE;
}

void SetDisplayPage(uint16_t page) {
    display_base = page * PAGE_SIZE;
    dk_ega_dirty = true;
}

void SetScreenShift(uint8_t pixels) {
    if (shift != (pixels & 7)) {
        shift        = pixels & 7;
        dk_ega_dirty = true;
    }
}

void BlitSolidTile(uint16_t src, uint16_t dst) {
    uint16_t from = 0x4000 + src;
    uint16_t to   = draw_base + dst;
    for (int row = 0; row < 8; row++) {
        const uint32_t* s = at(from);
        uint32_t*       d = at(to);
        d[0]              = s[0];
        d[1]              = s[1];
        from++;
        to += STRIDE;
    }
    drawn();
}

// A tile of 8 rows: the pixels to keep, then the four planes to add.
static void masked(const uint8_t* data, uint16_t to) {
    for (int row = 0; row < 8; row++, data += 5, to += STRIDE) {
        uint32_t* d = at(to);
        for (int half = 0; half < 2; half++) {
            int      down  = half ? 0 : 4;
            uint32_t color = SPREAD[data[1] >> down & 15] | SPREAD[data[2] >> down & 15] << 1 |
                             SPREAD[data[3] >> down & 15] << 2 | SPREAD[data[4] >> down & 15] << 3;
            d[half]        = (d[half] & (SPREAD[data[0] >> down & 15] * 15)) | color;
        }
    }
    drawn();
}

void BlitMaskedTile(uint8_t* data, uint16_t x, uint16_t y) {
    if (y < ROWS) {
        masked(data, draw_base + y * (8 * STRIDE) + x);
    }
    map_mask = 8;
}

void BlitMaskedTile_FlexibleY(uint8_t* data, uint16_t x, uint16_t y_pixels) {
    if (y_pixels < HEIGHT) {
        masked(data, draw_base + y_pixels * STRIDE + x);
    }
    map_mask = 8;
}

void BlitMaskedMapTile(uint8_t* data, uint16_t dst) {
    masked(data - 8000, draw_base + dst);
    map_mask   = 15;
    write_mode = 1;
}

// One plane of the tile: a byte with the pixels to keep, one with the ones to
// add.
static void one_plane(const uint8_t* data, int step, uint16_t x, uint16_t y, int plane) {
    map_mask = 1 << plane;
    if (y >= ROWS) {
        return;
    }
    uint16_t to = draw_base + y * (8 * STRIDE) + x;
    for (int row = 0; row < 8; row++, data += step, to += STRIDE) {
        uint32_t* d = at(to);
        for (int half = 0; half < 2; half++) {
            int down = half ? 0 : 4;
            d[half] &= ~(SPREAD[~data[0] >> down & 15] << plane);
            d[half] |= SPREAD[data[1] >> down & 15] << plane;
        }
    }
    drawn();
}

void BlitFontTile(uint8_t* data, uint16_t x, uint16_t y, uint16_t plane) {
    one_plane(data, 2, x, y, plane & 3);
}

void BlitMaskedTileTranslucent(uint8_t* data, uint16_t x, uint16_t y) {
    one_plane(data, 5, x, y, 1);
}

void BlitMaskedTileWhiteFlash(uint8_t* data, uint16_t x, uint16_t y) {
    if (y < ROWS) {
        uint16_t to = draw_base + y * (8 * STRIDE) + x;
        for (int row = 0; row < 8; row++, data += 5, to += STRIDE) {
            uint32_t* d = at(to);
            d[0] |= SPREAD[~data[0] >> 4 & 15] * 15;
            d[1] |= SPREAD[~data[0] & 15] * 15;
        }
        drawn();
    }
    map_mask   = 15;
    write_mode = 0;
}

// Water keeps the two low planes of what is under it. `top` has the pixels of
// the first two rows that are in the water.
static void water(uint16_t x, uint16_t y, uint8_t top0, uint8_t top1) {
    map_mask = 8;
    if (y >= ROWS) {
        return;
    }
    uint16_t to = draw_base + y * (8 * STRIDE) + x;
    for (int row = 0; row < 8; row++, to += STRIDE) {
        uint8_t   wet = row == 0 ? top0 : row == 1 ? top1 : 0xff;
        uint32_t* d   = at(to);
        for (int half = 0; half < 2; half++) {
            uint32_t bits = SPREAD[wet >> (half ? 0 : 4) & 15];
            d[half]       = (d[half] & ~(bits * 4)) | bits * 8;
        }
    }
    drawn();
}

void ApplyWaterEffect(uint16_t x, uint16_t y) {
    water(x, y, 0xff, 0xff);
}

void ApplyWaterEffectWave0(uint16_t x, uint16_t y) {
    water(x, y, 0x60, 0xf9);
}

void ApplyWaterEffectWave1(uint16_t x, uint16_t y) {
    water(x, y, 0x00, 0xff);
}

void ApplyWaterEffectWave2(uint16_t x, uint16_t y) {
    water(x, y, 0x06, 0x9f);
}

void SetPixel(uint16_t x, uint16_t y, uint16_t color) {
    // In a write of latches the pixel stays as it is.
    if (write_mode == 0 && x < WIDTH && y < HEIGHT) {
        uint8_t* p = vram + (uint32_t)draw_base * 8 + y * WIDTH + x;
        *p         = (*p & ~map_mask) | (color & 15);
        drawn();
    }
    map_mask = 15;
}

void UploadTileset(uint8_t* data, uint16_t size, uint16_t offset) {
    uint16_t to = offset;
    for (int i = 0; i < size; i++, data += 4, to++) {
        uint32_t* d = at(to);
        for (int half = 0; half < 2; half++) {
            int down = half ? 0 : 4;
            d[half]  = SPREAD[data[0] >> down & 15] | SPREAD[data[1] >> down & 15] << 1 |
                      SPREAD[data[2] >> down & 15] << 2 | SPREAD[data[3] >> down & 15] << 3;
        }
    }
    write_mode = 0;
    map_mask   = 8;
}

// A picture in the size of the screen: four planes of 8000 bytes, one after
// the other.
void dk_ega_planes(const uint8_t* data) {
    for (int i = 0; i < 8000; i++) {
        uint32_t* d = at(i);
        for (int half = 0; half < 2; half++) {
            int down = half ? 0 : 4;
            d[half]  = SPREAD[data[i] >> down & 15] | SPREAD[data[i + 8000] >> down & 15] << 1 |
                      SPREAD[data[i + 16000] >> down & 15] << 2 | SPREAD[data[i + 24000] >> down & 15] << 3;
        }
    }
    write_mode   = 0;
    map_mask     = 8;
    dk_ega_dirty = true;
}

uint8_t* dk_vga_pixels(void) {
    return vram;
}

void dk_vga_color(int index, uint8_t r, uint8_t g, uint8_t b) {
    r &= 63;
    g &= 63;
    b &= 63;
    palette[index][0] = r;
    palette[index][1] = g;
    palette[index][2] = b;
    palette565[index] = (r >> 1) << 11 | g << 5 | b >> 1;
    dk_ega_dirty      = true;
}

void dk_ega_picture(uint16_t* out) {
    dk_ega_dirty = false;
    if (video_mode == DK_VIDEO_VGA) {
        for (int i = 0; i < WIDTH * HEIGHT; i++) {
            out[i] = palette565[vram[i]];
        }
        return;
    }
    const uint8_t* line = vram + (uint32_t)display_base * 8;
    for (int y = 0; y < HEIGHT; y++, line += WIDTH) {
        // The card starts `shift` pixels later and goes on into the next line.
        for (int x = 0; x < WIDTH; x++) {
            *out++ = palette565[line[x + shift] & 15];
        }
    }
}

uint32_t dk_ega_sum(void) {
    const uint8_t* p   = video_mode == DK_VIDEO_VGA ? vram : vram + (uint32_t)display_base * 8;
    uint32_t       sum = 2166136261u;
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        sum = (sum ^ p[i]) * 16777619u;
    }
    for (int i = 0; i < (video_mode == DK_VIDEO_VGA ? 256 : 16); i++) {
        sum = (sum ^ palette565[i]) * 16777619u;
    }
    return sum;
}
