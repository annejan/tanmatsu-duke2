// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The game's files, behind the calls of DOS. NUKEM2.CMP is read once and
// stays in memory. What the game writes (NUKEM2.-*) goes to the card in a
// way that a power cut or a full card leaves the old file or the new one.

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Reads NUKEM2.CMP, and finishes a file that lost its power in the middle.
// NULL, or a text for the player about what is wrong.
const char* dk_files_init(void);

// A name of the archive's directory or a file that the game writes: a number
// from 0, or -1.
int      dk_open(const char* name, int flags, ...);
void     dk_close(int fd);
uint32_t dk_length(int fd);
int32_t  dk_seek(int fd, int32_t offset, int whence);
// What is past the end reads as zeros. Returns what was there.
uint16_t dk_read(int fd, void* buffer, uint16_t size);
void     dk_write(int fd, const void* data, uint16_t size);

// True once, after a file could not be written.
bool dk_write_failed(void);

// A whole file of the game's folder, for free(). NULL when it is not there.
uint8_t* dk_whole_file(const char* name, uint32_t* size);
