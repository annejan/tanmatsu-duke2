// SPDX-FileCopyrightText: 2016-2022 Nikolai Wuttke
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The EGA card, as far as the game uses it: GFX.ASM of Duke2Reconstructed in
// C. Its four planes of 64 KB are one array here, with a byte for each pixel.

#pragma once

#include <stdbool.h>
#include <stdint.h>

#define DK_VIDEO_EGA 0x0D  // 320x200, 16 colours, pages
#define DK_VIDEO_VGA 0x13  // 320x200, 256 colours

// The registers. SetPixel's result depends on them.
void dk_ega_mode(uint8_t write_mode);
void dk_ega_map_mask(uint8_t mask);
#define EGA_SET_DEFAULT_BITMASK() ((void)0)
#define EGA_SET_DEFAULT_MODE()    dk_ega_mode(0)
#define EGA_SETUP_LATCH_COPY()    (dk_ega_map_mask(15), dk_ega_mode(1))

void SetVideoMode(uint16_t mode);
void SetDrawPage(uint16_t page);
void SetDisplayPage(uint16_t page);
#define SetBorderColor(color) ((void)0)

void BlitSolidTile(uint16_t src, uint16_t dst);
void BlitMaskedTile(uint8_t* data, uint16_t x, uint16_t y);
void BlitMaskedTile_FlexibleY(uint8_t* data, uint16_t x, uint16_t y_pixels);
void BlitFontTile(uint8_t* data, uint16_t x, uint16_t y, uint16_t plane);
void BlitMaskedTileTranslucent(uint8_t* data, uint16_t x, uint16_t y);
void BlitMaskedMapTile(uint8_t* data, uint16_t dst);
void BlitMaskedTileWhiteFlash(uint8_t* data, uint16_t x, uint16_t y);
void ApplyWaterEffect(uint16_t x, uint16_t y);
void ApplyWaterEffectWave0(uint16_t x, uint16_t y);
void ApplyWaterEffectWave1(uint16_t x, uint16_t y);
void ApplyWaterEffectWave2(uint16_t x, uint16_t y);
void SetPixel(uint16_t x, uint16_t y, uint16_t color);
void SetScreenShift(uint8_t pixels);

void UploadTileset(uint8_t* data, uint16_t size, uint16_t offset);

// The side of the port.

// A picture in the size of the screen: four planes of 8000 bytes.
void dk_ega_planes(const uint8_t* data);

// The picture of 320x200 of the 256 colours, for a film.
uint8_t* dk_vga_pixels(void);
// A colour, each part 0 to 63.
void     dk_vga_color(int index, uint8_t r, uint8_t g, uint8_t b);
// Something that is on the screen changed since the last dk_ega_picture().
extern bool dk_ega_dirty;
// Turns what the monitor would show into RGB565.
void dk_ega_picture(uint16_t* out);
// A sum of the picture's pixels and colours, for tests.
uint32_t dk_ega_sum(void);
