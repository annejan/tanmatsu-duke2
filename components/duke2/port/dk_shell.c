// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Time, keys and the picture, in the place of the interrupts of a PC.
//
// The game's menus wait in loops that look at the last scancode or at a
// counter. Each look comes to dk_poll(). The keys go through a queue: a loop
// that looks only every 50 ms must not miss a short press, and a step of the
// game must see it too.

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dk_audio.h"
#include "dk_ega.h"
#include "dk_pad.h"
#include "dk_platform.h"
#include "dk_settings.h"
#include "dk_shell_api.h"
#include "dk_stats.h"

// Of the game (dk_vars.c).
extern bool    kbKeyState[128];
extern uint8_t kbBindingUp, kbBindingDown, kbBindingLeft, kbBindingRight, kbBindingJump, kbBindingFire;
extern bool    sndMusicEnabled;

enum {
    KEY_ESC   = 0x01,
    KEY_BKSP  = 0x0E,
    KEY_P     = 0x19,
    KEY_ENTER = 0x1C,
    KEY_SPACE = 0x39,
    KEY_F1    = 0x3B,
    KEY_F2    = 0x3C,
    KEY_F3    = 0x3D,
    KEY_F5    = 0x3F,
    KEY_UP    = 0x48,
    KEY_LEFT  = 0x4B,
    KEY_RIGHT = 0x4D,
    KEY_DOWN  = 0x50,
};

// How long a press lasts at least, and the time between two presses: a menu that
// does not see the release takes two taps for one. The menus look every 7 ticks
// (50 ms).
#define PRESS_MENU_MS 80
#define PRESS_TEXT_MS 30
// The panel shows 60 pictures a second.
#define PICTURE_MS 13

static uint16_t     ticks;
static uint32_t     fast_ticks;
static uint32_t     last_tick;
static uint8_t      last_scancode = 0x80;
static uint32_t     change_ms, picture_ms;
static dk_context_t context;

// Keys

typedef struct {
    uint8_t code;
    bool    down;
} key_event_t;
#define KEYS 64
static key_event_t keys[KEYS];
static int         keys_head, keys_count;

static void push_key(uint8_t code, bool down) {
    if (keys_count < KEYS && code != 0) {
        keys[(keys_head + keys_count++) % KEYS] = (key_event_t){code, down};
    }
}

static void apply_key(key_event_t k, uint32_t now) {
    if (kbKeyState[k.code] == k.down) {
        return;  // a key that repeats itself, or one of two that are the same
    }
    kbKeyState[k.code] = k.down;
    last_scancode      = k.code | (k.down ? 0 : 0x80);
    change_ms          = now;
}

// The gamepad

#define BUTTONS 14
static uint32_t pad_down;           // what is down
static uint32_t pad_from_game;      // and was a key of the game when the game was left
static uint8_t  pad_key[BUTTONS];   // the key that a button holds down

static uint8_t key_in_menu(uint32_t button) {
    switch (button) {
        case DKP_PAD_A:
        case DKP_PAD_START:
            return KEY_ENTER;
        case DKP_PAD_B:
        case DKP_PAD_BACK:
            return KEY_ESC;
        case DKP_PAD_X:
        case DKP_PAD_Y:
            return KEY_SPACE;
        case DKP_PAD_UP:
            return KEY_UP;
        case DKP_PAD_DOWN:
            return KEY_DOWN;
        case DKP_PAD_LEFT:
            return KEY_LEFT;
        case DKP_PAD_RIGHT:
            return KEY_RIGHT;
        default:
            return 0;
    }
}

static uint8_t key_in_game(uint32_t button) {
    switch (button) {
        case DKP_PAD_A:
            return kbBindingJump;
        case DKP_PAD_B:
        case DKP_PAD_X:
            return kbBindingFire;
        case DKP_PAD_Y:
            return KEY_F1;
        case DKP_PAD_START:
            return KEY_P;
        case DKP_PAD_BACK:
            return KEY_ESC;
        case DKP_PAD_LB:
            return KEY_F3;
        case DKP_PAD_RB:
            return KEY_F2;
        case DKP_PAD_UP:
            return kbBindingUp;
        case DKP_PAD_DOWN:
            return kbBindingDown;
        case DKP_PAD_LEFT:
            return kbBindingLeft;
        case DKP_PAD_RIGHT:
            return kbBindingRight;
        default:
            return 0;
    }
}

static void press(uint8_t code) {
    push_key(code, true);
    push_key(code, false);
}

// A name with the gamepad: up and down change the last letter, right goes on
// to the next one, left takes it away.
static const uint8_t LETTERS[] = {
    0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32, 0x31, 0x18, 0x19, 0x10, 0x13, 0x1F,
    0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C, 0x0B, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A,
};
static int  letter;
static bool letter_open;

static void pad_text(uint32_t button) {
    const int count = (int)sizeof(LETTERS);
    switch (button) {
        case DKP_PAD_UP:
        case DKP_PAD_DOWN:
            if (letter_open) {
                press(KEY_BKSP);
                letter = (letter + (button == DKP_PAD_UP ? 1 : count - 1)) % count;
            }
            press(LETTERS[letter]);
            letter_open = true;
            break;
        case DKP_PAD_RIGHT:
            if (!letter_open) {
                press(KEY_SPACE);
            }
            letter_open = false;
            break;
        case DKP_PAD_LEFT:
        case DKP_PAD_X:
            press(KEY_BKSP);
            letter_open = false;
            break;
        case DKP_PAD_A:
        case DKP_PAD_START:
            press(KEY_ENTER);
            break;
        case DKP_PAD_B:
        case DKP_PAD_BACK:
            press(KEY_ESC);
            break;
        default:
            break;
    }
}

#ifndef DK_RELEASE
static uint32_t test_wanted;  // waits for the next step of a level
#endif

static void release_button(int i) {
    const uint8_t code = pad_key[i];
    pad_key[i]         = 0;
    if (code == 0) {
        return;
    }
    for (int k = 0; k < BUTTONS; k++) {
        if (pad_key[k] == code) {
            return;  // another button still holds it
        }
    }
    push_key(code, false);
}

static void press_button(int i) {
    const uint32_t button = 1u << i;
    if (context == DK_CTX_TEXT) {
        pad_text(button);
        return;
    }
    if (context == DK_CTX_BIND) {
        // A button cannot be a key of the game: only a way out.
        if (button == DKP_PAD_B || button == DKP_PAD_BACK) {
            press(KEY_ESC);
        }
        return;
    }
    const uint8_t code = context == DK_CTX_GAME ? key_in_game(button) : key_in_menu(button);
    if (code != 0) {
        push_key(code, true);
        pad_key[i] = code;
    }
}

static void set_pad(uint32_t now) {
    const uint32_t changed = now ^ pad_down;
    pad_down               = now;
    pad_from_game &= now;
    for (int i = 0; i < BUTTONS; i++) {
        if (changed & ~now & (1u << i)) {
            release_button(i);
        }
    }
    for (int i = 0; i < BUTTONS; i++) {
        if (changed & now & (1u << i)) {
            press_button(i);
        }
    }
}

#define DIRECTIONS (DKP_PAD_UP | DKP_PAD_DOWN | DKP_PAD_LEFT | DKP_PAD_RIGHT)

void dk_context(dk_context_t next) {
    if (next == context) {
        return;
    }
    if (context == DK_CTX_GAME) {
        pad_from_game = pad_down;
        // A PC's keyboard would repeat the key that opened a dialog, and a
        // slow finger would close it again.
        last_scancode |= 0x80;
    }
    for (int i = 0; i < BUTTONS; i++) {
        release_button(i);
    }
    context     = next;
    letter      = 0;
    letter_open = false;
    if (next == DK_CTX_GAME) {
        // A button that stayed down goes on: not the one that ended a dialog.
        for (int i = 0; i < BUTTONS; i++) {
            if (pad_down & (pad_from_game | DIRECTIONS) & (1u << i)) {
                press_button(i);
            }
        }
    }
}

// The next key, without taking it. Events of the machine come in here.
static bool next_key(key_event_t* k) {
    dkp_event_t ev;
    while (keys_count < KEYS / 2 && dkp_poll(&ev)) {
        switch (ev.type) {
            case DKP_KEY_DOWN:
            case DKP_KEY_UP:
                if ((ev.code & 0x7F) == KEY_F5) {
                    if (ev.type == DKP_KEY_DOWN) {
                        dk_settings.picture = !dk_settings.picture;
                        dk_ega_dirty        = true;
                    }
                } else {
                    push_key(ev.code & 0x7F, ev.type == DKP_KEY_DOWN);
                }
                break;
            case DKP_PAD:
                set_pad(ev.code);
                break;
            case DKP_QUIT:
                dk_leave();
#ifndef DK_RELEASE
            case DKP_TEST:
                test_wanted = ev.code;
                break;
#endif
            default:
                break;
        }
    }
    if (keys_count == 0) {
        return false;
    }
    *k = keys[keys_head];
    return true;
}

static void take_key(void) {
    keys_head = (keys_head + 1) % KEYS;
    keys_count--;
}

// The picture

static void show(void) {
    static const float ASPECT[2] = {0.95f, 1.2f};  // fills the panel; the shape of a monitor of 4:3
    const uint32_t     start     = dkp_micros();
    int                number;
    uint16_t* const    picture = dkp_picture(&number);
    const uint32_t     got     = dkp_micros();
    dk_ega_picture(picture);
    const uint32_t made = dkp_micros();
    dkp_present(picture, DKP_MAX_W, DKP_MAX_H, ASPECT[dk_settings.picture ? 1 : 0]);
    picture_ms = dkp_ticks_ms();
    dk_count_frame(made - got, (got - start) + (dkp_micros() - made));
}

static void show_when_due(void) {
    if (dk_ega_dirty && dkp_ticks_ms() - picture_ms >= PICTURE_MS) {
        show();
    }
}

// Time

static uint32_t tick_now(void) {
    return (uint32_t)((uint64_t)dkp_ticks_ms() * 7 / 25);
}

static void move_timers(void) {
    const uint32_t now = tick_now();
    while (last_tick != now) {
        last_tick++;
        fast_ticks++;
        if ((last_tick & 1) == 0) {
            ticks++;
            dk_progress_bar();
        }
    }
}

static void wait_ms(uint32_t ms) {
    dkp_delay_ms(ms);
    dk_count_delay(ms * 1000);
}

void dk_poll(void) {
    if (context == DK_CTX_GAME) {
        dk_context(DK_CTX_MENU);
    }
    dk_audio_music_enabled(sndMusicEnabled);
    if (tick_now() == last_tick) {
        show_when_due();
        if (tick_now() == last_tick) {
            wait_ms(1);
        }
    }
    move_timers();

    // One key at a time, and a press and a release stay long enough to be seen.
    key_event_t    k;
    const uint32_t now = dkp_ticks_ms();
    if (next_key(&k) && now - change_ms >= (context == DK_CTX_MENU ? PRESS_MENU_MS : PRESS_TEXT_MS)) {
        take_key();
        apply_key(k, now);
    }
    show_when_due();
}

uint16_t* dk_ticks(void) {
    dk_poll();
    return &ticks;
}

uint32_t* dk_fast_ticks(void) {
    dk_poll();
    return &fast_ticks;
}

uint8_t* dk_last_scancode(void) {
    dk_poll();
    return &last_scancode;
}

void WaitTicks(uint16_t count) {
    ticks = 0;
    do {
        dk_poll();
    } while (ticks < count);
}

void AwaitVblank(void) {
    // 70 a second, half as many as the ticks.
    const uint32_t from = last_tick / 4;
    do {
        dk_poll();
    } while (last_tick / 4 == from);
}

void dk_frame_wait(uint16_t count) {
    static uint32_t last_step;
    const uint32_t  period = (uint32_t)count * 1000 / 120;

    dk_context(DK_CTX_GAME);
    dk_audio_music_enabled(sndMusicEnabled);
    if (dk_ega_dirty) {
        show();
    }
    // A key changes at most once in a step: the game must see a short press,
    // and the gap between two.
    bool changed[128] = {false};
    do {
        wait_ms(1);
        move_timers();
        key_event_t    k;
        const uint32_t now = dkp_ticks_ms();
        while (next_key(&k) && !(changed[k.code] && kbKeyState[k.code] != k.down)) {
            changed[k.code] = changed[k.code] || kbKeyState[k.code] != k.down;
            take_key();
            apply_key(k, now);
        }
    } while (dkp_ticks_ms() - last_step < period);
    const uint32_t now = dkp_ticks_ms();
    // The next step is one period after this one should have been.
    last_step = now - last_step < 2 * period ? last_step + period : now;
#ifndef DK_RELEASE
    if (test_wanted != 0) {
        dk_test(test_wanted);
        test_wanted = 0;
    }
#endif
}

// The rest

char* dk_ultoa(uint32_t value, char* text) {
    sprintf(text, "%lu", (unsigned long)value);
    return text;
}

void dk_note(const char* format, ...) {
    char    line[160];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    dkp_log(false, line);
}

void dk_leave(void) {
    WriteOptionsFile();
    dk_settings_save();
    dkp_exit(0, "");
}

void dk_run(void) {
    dk_settings_load();
    if (!dk_audio_start()) {
        dkp_log(true, "No sound");
    }
    last_tick = tick_now();
    DK_Main();
    dk_leave();
}
