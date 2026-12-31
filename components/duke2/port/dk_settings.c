// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "dk_settings.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "dk_platform.h"

// The first line of the file. Version 0.1.0 of the game wrote no such line, and
// its fixed volume without being asked: there that volume means "none".
#define VERSION_LINE "version"
#define VERSION      2
#define OLD_VOLUME   100

dk_settings_t        dk_settings = {.volume = -1, .picture = 0};
static dk_settings_t saved;
static bool          on_card;  // `saved` is what the file on the card says

static const struct {
    const char* name;
    int*        value;
    int         max;
} items[] = {
    {"volume", &dk_settings.volume, 100},
    {"picture", &dk_settings.picture, 1},
};
#define ITEMS (sizeof(items) / sizeof(items[0]))

static void path_of(char* path, size_t size, const char* name) {
    snprintf(path, size, "%s/%s", dkp_save_dir(), name);
}

void dk_settings_load(void) {
    char path[200], line[80], name[32];
    int  value, version = 1;
    path_of(path, sizeof(path), "settings.txt");
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        // The power went between the two steps of dk_settings_save().
        path_of(path, sizeof(path), "settings.new");
        f = fopen(path, "r");
    }
    if (f == NULL) {
        return;
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        if (sscanf(line, "%31s %d", name, &value) != 2) {
            continue;
        }
        if (strcmp(name, VERSION_LINE) == 0) {
            version = value;
        }
        for (size_t i = 0; i < ITEMS; i++) {
            if (strcmp(name, items[i].name) == 0 && value >= 0 && value <= items[i].max) {
                *items[i].value = value;
            }
        }
    }
    fclose(f);
    if (version < VERSION && dk_settings.volume == OLD_VOLUME) {
        dk_settings.volume = -1;
    }
    saved   = dk_settings;
    on_card = version >= VERSION;  // else the next save writes it anew: this happens once
}

bool dk_settings_save(void) {
    if (on_card && memcmp(&saved, &dk_settings, sizeof(saved)) == 0) {
        return true;
    }
    char path[200], temp[200];
    path_of(path, sizeof(path), "settings.txt");
    path_of(temp, sizeof(temp), "settings.new");
    FILE* f = fopen(temp, "w");
    if (f == NULL) {
        dkp_log(true, "The settings could not be saved");
        return false;
    }
    const dk_settings_t now = dk_settings;
    fprintf(f, VERSION_LINE " %d\n", VERSION);
    for (size_t i = 0; i < ITEMS; i++) {
        if (*items[i].value >= 0) {  // no line for a volume that the player did not set
            fprintf(f, "%s %d\n", items[i].name, *items[i].value);
        }
    }
    bool ok = fflush(f) == 0 && ferror(f) == 0;
    fsync(fileno(f));
    ok = fclose(f) == 0 && ok;
    if (ok) {
        // FAT does not rename over a file that is there.
        unlink(path);
        ok = rename(temp, path) == 0;
    } else {
        unlink(temp);
    }
    if (ok) {
        saved   = now;
        on_card = true;
    } else {
        dkp_log(true, "The settings could not be saved: is the card full?");
    }
    return ok;
}
