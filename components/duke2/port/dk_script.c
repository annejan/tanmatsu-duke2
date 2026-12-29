// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "dk_script.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


typedef struct {
    uint32_t ms;
    uint32_t a;
    char     what[8];
} line_t;

static line_t*  lines;
static size_t   count, next;
static bool     shot, ended;
static uint32_t release_key, release_at;

bool dk_script_load(const char* path) {
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    char   text[160];
    size_t room = 0;
    while (fgets(text, sizeof(text), f) != NULL) {
        line_t   l  = {0};
        unsigned ms = 0, a = 0;
        if (text[0] == '#' || sscanf(text, "%u %7s %u", &ms, l.what, &a) < 2) {
            continue;
        }
        l.ms = ms;
        l.a  = a;
        if (count == room) {
            room         = room ? room * 2 : 64;
            line_t* more = realloc(lines, room * sizeof(*lines));
            if (more == NULL) {
                break;
            }
            lines = more;
        }
        lines[count++] = l;
    }
    fclose(f);
    return count > 0;
}

bool dk_script_poll(uint32_t now_ms, dkp_event_t* ev) {
    if (release_key != 0 && (int32_t)(now_ms - release_at) >= 0) {
        *ev         = (dkp_event_t){DKP_KEY_UP, release_key};
        release_key = 0;
        return true;
    }
    for (;;) {
        if (release_key != 0 || next >= count || lines[next].ms > now_ms) {
            return false;
        }
        const line_t* l = &lines[next++];
        if (strcmp(l->what, "key") == 0) {
            *ev         = (dkp_event_t){DKP_KEY_DOWN, l->a};
            release_key = l->a;
            release_at  = now_ms + 60;
            return true;
        } else if (strcmp(l->what, "down") == 0) {
            *ev = (dkp_event_t){DKP_KEY_DOWN, l->a};
            return true;
        } else if (strcmp(l->what, "up") == 0) {
            *ev = (dkp_event_t){DKP_KEY_UP, l->a};
            return true;
        } else if (strcmp(l->what, "quit") == 0) {
            *ev = (dkp_event_t){DKP_QUIT, 0};
            return true;
        } else if (strcmp(l->what, "pad") == 0) {
            *ev = (dkp_event_t){DKP_PAD, l->a};
            return true;
        } else if (strcmp(l->what, "test") == 0) {
            *ev = (dkp_event_t){DKP_TEST, l->a};
            return true;
        } else if (strcmp(l->what, "shot") == 0) {
            shot = true;
        } else if (strcmp(l->what, "end") == 0) {
            ended = true;
        }
    }
}

bool dk_script_take_shot(void) {
    const bool s = shot;
    shot         = false;
    return s;
}

bool dk_script_ended(void) {
    return ended;
}
