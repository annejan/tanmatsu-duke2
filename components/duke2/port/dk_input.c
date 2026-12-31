// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Input on the badge: its keyboard, and a USB keyboard and gamepad. From
// tanmatsu-tyrian's input file.
//
// The volume keys change the speaker's volume; the power button leaves.

#include "dk_input.h"

#include <string.h>

#include "badge_hid_host.h"
#include "bsp/input.h"
#include "bsp/power.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "tpk_audio.h"
#include "tpk_crashlog.h"
#include "dk_pad.h"
#include "dk_settings.h"

// The game's event queue

#define QUEUE_SIZE 128
static dkp_event_t queue[QUEUE_SIZE];
static int         queue_head, queue_count;

static void push(dkp_event_type_t type, uint32_t code) {
    if (queue_count < QUEUE_SIZE) {
        queue[(queue_head + queue_count) % QUEUE_SIZE] = (dkp_event_t){type, code};
        queue_count++;
    }
}

// The BSP's numbers are those of a PC's keyboard, and the game wants them: a
// key that a PC sends with E0 in front (the grey arrows, the right Ctrl, the
// Enter of the number pad) has the number of its twin. Not every such key: the
// badge's volume keys would be the letters B and C.
static bool has_twin(uint32_t code) {
    switch (code) {
        case 0x1C:  // Enter
        case 0x1D:  // Ctrl
        case 0x35:  // /
        case 0x38:  // Alt
        case 0x47:  // Home
        case 0x48:  // up
        case 0x49:  // Page Up
        case 0x4B:  // left
        case 0x4D:  // right
        case 0x4F:  // End
        case 0x50:  // down
        case 0x51:  // Page Down
        case 0x52:  // Insert
        case 0x53:  // Delete
            return true;
        default:
            return false;
    }
}

static void handle_scancode(uint32_t code) {
    const bool pressed = (code & BSP_INPUT_SCANCODE_RELEASE_MODIFIER) == 0;
    const bool escaped = (code & 0xFF00) != 0;
    code &= 0x7F;
    if (code != 0 && (!escaped || has_twin(code))) {
        push(pressed ? DKP_KEY_DOWN : DKP_KEY_UP, code);
    }
}

// The gamepad. A task samples it every 10 ms: the game looks once in a step
// (67 ms), and in a menu not while it draws a page. No tap may be lost.

// How far the stick must go to count as the D-pad, of 128.
#define STICK 56

// What was down at each change, in order: the game may draw a page meanwhile.
static QueueHandle_t pad_queue;

static void sample_pad(void) {
    static uint32_t   sent;
    badge_hid_state_t st;
    // The next change that was not seen yet, so a tap between two samples counts.
    badge_hid_look(&st);
    // Not device_connected: the kit clears it when any device leaves, and a
    // gamepad would be dead after a mouse is unplugged. gamepad_seen goes
    // false when the gamepad itself leaves.
    const gamepad_report_t* g = &st.gamepad;
    if (st.gamepad_seen && !g->valid) {
        return;
    }
    uint32_t b = 0;
    if (st.gamepad_seen) {
        b |= g->buttons.a ? DKP_PAD_A : 0;
        b |= g->buttons.b ? DKP_PAD_B : 0;
        b |= g->buttons.x ? DKP_PAD_X : 0;
        b |= g->buttons.y ? DKP_PAD_Y : 0;
        b |= g->buttons.start ? DKP_PAD_START : 0;
        b |= g->buttons.select ? DKP_PAD_BACK : 0;
        b |= g->buttons.l1 ? DKP_PAD_LB : 0;
        b |= g->buttons.r1 ? DKP_PAD_RB : 0;
        b |= g->dpad_up || g->ly < 128 - STICK ? DKP_PAD_UP : 0;
        b |= g->dpad_down || g->ly > 128 + STICK ? DKP_PAD_DOWN : 0;
        b |= g->dpad_left || g->lx < 128 - STICK ? DKP_PAD_LEFT : 0;
        b |= g->dpad_right || g->lx > 128 + STICK ? DKP_PAD_RIGHT : 0;
    }
    // With a full queue the next sample tries again: a button never stays down.
    if (b != sent && xQueueSend(pad_queue, &b, 0) == pdTRUE) {
        sent = b;
    }
}

static void poll_pad(void) {
    uint32_t b;
    while (pad_queue != NULL && queue_count < QUEUE_SIZE && xQueueReceive(pad_queue, &b, 0) == pdTRUE) {
        push(DKP_PAD, b);
    }
}

// The BSP's input queue has 32 places, and what does not fit is lost. A
// task takes the events from it at once into a queue with more room.
static QueueHandle_t bsp_queue, game_queue;
static TaskHandle_t  drain_handle;

static void drain_task(void* arg) {
    (void)arg;
    bsp_input_event_t event;
    for (;;) {
        if (xQueueReceive(bsp_queue, &event, pdMS_TO_TICKS(10)) == pdTRUE) {
            // The power button here and not in dk_input_poll(): a game that
            // loads or hangs does not get there.
            if (event.type == INPUT_EVENT_TYPE_ACTION) {
                if (event.args_action.type == BSP_INPUT_ACTION_TYPE_POWER_BUTTON && event.args_action.state) {
                    dk_tanmatsu_leave();
                } else if (event.args_action.type == BSP_INPUT_ACTION_TYPE_AUDIO_JACK && dk_settings.volume < 0) {
                    // The launcher has a volume for headphones and one for the speaker.
                    tpk_audio_set_volume(tpk_audio_launcher_volume());
                }
            } else if (event.type == INPUT_EVENT_TYPE_SCANCODE) {
                xQueueSend(game_queue, &event, 0);
            } else if (event.type == INPUT_EVENT_TYPE_NAVIGATION && event.args_navigation.state) {
                const int step = event.args_navigation.key == BSP_INPUT_NAVIGATION_KEY_VOLUME_UP     ? 5
                                 : event.args_navigation.key == BSP_INPUT_NAVIGATION_KEY_VOLUME_DOWN ? -5
                                                                                                     : 0;
                if (step != 0) {
                    int volume = tpk_audio_get_volume() + step;
                    volume     = volume < 0 ? 0 : (volume > 100 ? 100 : volume);
                    dk_settings.volume = volume;
                    tpk_audio_set_volume(volume);
                }
            }
        }
        sample_pad();
    }
}

// USB keyboards go straight into the BSP's input queue, like the built-in
// one; the gamepad is asked for its state in sample_pad().
static void usb_task(void* arg) {
    (void)arg;
    // Let the game get through its start before the USB host claims its share.
    vTaskDelay(pdMS_TO_TICKS(3000));
    esp_err_t err = bsp_power_set_usb_host_boost_enabled(true);
    if (err == ESP_OK) {
        err = badge_hid_init(bsp_queue);
        if (err != ESP_OK) {
            bsp_power_set_usb_host_boost_enabled(false);
        }
    }
    ESP_LOGI("dk-input", "USB keyboard and gamepad: %s", esp_err_to_name(err));
    vTaskDelete(NULL);
}

void dk_input_start(void) {
    if (bsp_input_get_queue(&bsp_queue) != ESP_OK || bsp_queue == NULL) {
        return;
    }
    // The BSP's task that reads the keys has priority 0: a game that fills a
    // core would get no key and no power button. Volume down comes by way of
    // the timer task.
    char name[configMAX_TASK_NAME_LEN];
    strlcpy(name, "Tanmatsu coprocessor interrupt task", sizeof(name));
    const TaskHandle_t reader = xTaskGetHandle(name);
    if (reader != NULL) {
        vTaskPrioritySet(reader, 7);
    }
    vTaskPrioritySet(xTimerGetTimerDaemonTaskHandle(), 7);
    ESP_LOGI("dk-input", "Keyboard task: %s", reader != NULL ? "raised" : "NOT FOUND");

    game_queue = xQueueCreate(128, sizeof(bsp_input_event_t));
    pad_queue  = xQueueCreate(64, sizeof(uint32_t));
    if (game_queue == NULL || pad_queue == NULL ||
        xTaskCreatePinnedToCore(drain_task, "dk-input", 4096, NULL, 6, &drain_handle, 1) != pdPASS) {
        ESP_LOGE("dk-input", "Could not start the input task");
    }
    // The HID host logs every report.
    esp_log_level_set("BADGE_HID_HOST", ESP_LOG_WARN);
    xTaskCreatePinnedToCore(usb_task, "dk-usb", 4096, NULL, 4, NULL, 1);
}

void dk_input_stop(void) {
    if (drain_handle != NULL && drain_handle != xTaskGetCurrentTaskHandle()) {
        vTaskDelete(drain_handle);
        drain_handle = NULL;
    }
}

bool dk_input_poll(dkp_event_t* ev) {
    if (queue_count == 0) {
        bsp_input_event_t event;
        while (game_queue != NULL && queue_count < QUEUE_SIZE - 16 && xQueueReceive(game_queue, &event, 0) == pdTRUE) {
            handle_scancode(event.args_scancode.scancode);
        }
        poll_pad();
    }
    if (queue_count == 0) {
        return false;
    }
    *ev        = queue[queue_head];
    queue_head = (queue_head + 1) % QUEUE_SIZE;
    queue_count--;
    return true;
}
