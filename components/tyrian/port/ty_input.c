// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Input on the badge: its keyboard, and a USB keyboard, mouse and gamepad.
// From tanmatsu-fodder's of_input.c.
//
// The game has its own menu for the keys, so each key keeps its own name
// here. Its defaults are the arrows, Space (fire), Enter (mode of the rear
// weapon), left Ctrl and left Alt (sidekicks). The badge has those keys; its
// right Alt is given to the game as the left one, because it is next to the
// arrows and to the space bar. The volume keys change the speaker's volume;
// the power button leaves.

#include "ty_input.h"

#include <stdatomic.h>
#include <string.h>

#include "badge_hid_host.h"
#include "bsp/input.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "tpk_audio.h"
#include "tpk_crashlog.h"
#include "usb_mouse.h"

typedef struct {
    uint16_t pc;
    uint8_t  key;
} key_map_t;

// PC set 1 (BSP) to SDL scancode.
static const key_map_t key_map[] = {
    {BSP_INPUT_SCANCODE_ESC, 41},
    {BSP_INPUT_SCANCODE_ENTER, 40},
    {BSP_INPUT_SCANCODE_ESCAPED_KPENTER, 88},
    {BSP_INPUT_SCANCODE_BACKSPACE, 42},
    {BSP_INPUT_SCANCODE_TAB, 43},
    {BSP_INPUT_SCANCODE_SPACE, 44},
    {BSP_INPUT_SCANCODE_1, 30},
    {BSP_INPUT_SCANCODE_2, 31},
    {BSP_INPUT_SCANCODE_3, 32},
    {BSP_INPUT_SCANCODE_4, 33},
    {BSP_INPUT_SCANCODE_5, 34},
    {BSP_INPUT_SCANCODE_6, 35},
    {BSP_INPUT_SCANCODE_7, 36},
    {BSP_INPUT_SCANCODE_8, 37},
    {BSP_INPUT_SCANCODE_9, 38},
    {BSP_INPUT_SCANCODE_0, 39},
    {BSP_INPUT_SCANCODE_A, 4},
    {BSP_INPUT_SCANCODE_B, 5},
    {BSP_INPUT_SCANCODE_C, 6},
    {BSP_INPUT_SCANCODE_D, 7},
    {BSP_INPUT_SCANCODE_E, 8},
    {BSP_INPUT_SCANCODE_F, 9},
    {BSP_INPUT_SCANCODE_G, 10},
    {BSP_INPUT_SCANCODE_H, 11},
    {BSP_INPUT_SCANCODE_I, 12},
    {BSP_INPUT_SCANCODE_J, 13},
    {BSP_INPUT_SCANCODE_K, 14},
    {BSP_INPUT_SCANCODE_L, 15},
    {BSP_INPUT_SCANCODE_M, 16},
    {BSP_INPUT_SCANCODE_N, 17},
    {BSP_INPUT_SCANCODE_O, 18},
    {BSP_INPUT_SCANCODE_P, 19},
    {BSP_INPUT_SCANCODE_Q, 20},
    {BSP_INPUT_SCANCODE_R, 21},
    {BSP_INPUT_SCANCODE_S, 22},
    {BSP_INPUT_SCANCODE_T, 23},
    {BSP_INPUT_SCANCODE_U, 24},
    {BSP_INPUT_SCANCODE_V, 25},
    {BSP_INPUT_SCANCODE_W, 26},
    {BSP_INPUT_SCANCODE_X, 27},
    {BSP_INPUT_SCANCODE_Y, 28},
    {BSP_INPUT_SCANCODE_Z, 29},
    {BSP_INPUT_SCANCODE_MINUS, 45},
    {BSP_INPUT_SCANCODE_EQUAL, 46},
    {BSP_INPUT_SCANCODE_LEFTBRACE, 47},
    {BSP_INPUT_SCANCODE_RIGHTBRACE, 48},
    {BSP_INPUT_SCANCODE_BACKSLASH, 49},
    {BSP_INPUT_SCANCODE_SEMICOLON, 51},
    {BSP_INPUT_SCANCODE_APOSTROPHE, 52},
    {BSP_INPUT_SCANCODE_GRAVE, 53},
    {BSP_INPUT_SCANCODE_COMMA, 54},
    {BSP_INPUT_SCANCODE_DOT, 55},
    {BSP_INPUT_SCANCODE_SLASH, 56},
    {BSP_INPUT_SCANCODE_CAPSLOCK, 57},
    {BSP_INPUT_SCANCODE_F1, 58},
    {BSP_INPUT_SCANCODE_F2, 59},
    {BSP_INPUT_SCANCODE_F3, 60},
    {BSP_INPUT_SCANCODE_F4, 61},
    {BSP_INPUT_SCANCODE_F5, 62},
    {BSP_INPUT_SCANCODE_F6, 63},
    {BSP_INPUT_SCANCODE_F7, 64},
    {BSP_INPUT_SCANCODE_F8, 65},
    {BSP_INPUT_SCANCODE_F9, 66},
    {BSP_INPUT_SCANCODE_F10, 67},
    {BSP_INPUT_SCANCODE_F11, 68},
    {BSP_INPUT_SCANCODE_F12, 69},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_INSERT, 73},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_HOME, 74},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_PGUP, 75},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_DEL, 76},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_END, 77},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_PGDN, 78},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_RIGHT, 79},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_LEFT, 80},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_DOWN, 81},
    {BSP_INPUT_SCANCODE_ESCAPED_GREY_UP, 82},
    {BSP_INPUT_SCANCODE_LEFTCTRL, 224},
    {BSP_INPUT_SCANCODE_LEFTSHIFT, 225},
    {BSP_INPUT_SCANCODE_LEFTALT, 226},
    {BSP_INPUT_SCANCODE_ESCAPED_RCTRL, 228},
    {BSP_INPUT_SCANCODE_RIGHTSHIFT, 229},
    {BSP_INPUT_SCANCODE_ESCAPED_RALT, 226},
};

// The game's event queue

#define QUEUE_SIZE 128
static typ_event_t queue[QUEUE_SIZE];
static int         queue_head, queue_count;

static void push(typ_event_type_t type, uint32_t code, int dx, int dy) {
    if (queue_count < QUEUE_SIZE) {
        queue[(queue_head + queue_count) % QUEUE_SIZE] = (typ_event_t){type, code, dx, dy};
        queue_count++;
    }
}

static void poll_mouse(void) {
    static const uint8_t number[3] = {1, 3, 2};  // left, right, middle
    static uint8_t       was;
    int                  dx, dy, wheel;
    uint8_t              now, changed;
    if (!usb_mouse_poll(&dx, &dy, &wheel, &now, &changed)) {
        return;
    }
    if (dx != 0 || dy != 0) {
        push(TYP_MOVE, 0, dx, dy);
    }
    for (int b = 0; b < 3; b++) {
        const bool before = (was >> b) & 1, is = (now >> b) & 1;
        if (before != is) {
            push(is ? TYP_BUTTON_DOWN : TYP_BUTTON_UP, number[b], 0, 0);
        } else if ((changed >> b) & 1) {
            // Down and up again (or up and down) since the last report.
            push(is ? TYP_BUTTON_UP : TYP_BUTTON_DOWN, number[b], 0, 0);
            push(is ? TYP_BUTTON_DOWN : TYP_BUTTON_UP, number[b], 0, 0);
        }
    }
    was = now & 7;
}

static void handle_scancode(uint32_t code) {
    const bool pressed = (code & BSP_INPUT_SCANCODE_RELEASE_MODIFIER) == 0;
    code &= ~(uint32_t)BSP_INPUT_SCANCODE_RELEASE_MODIFIER;
    for (size_t i = 0; i < sizeof(key_map) / sizeof(key_map[0]); i++) {
        if (key_map[i].pc == code) {
            push(pressed ? TYP_KEY_DOWN : TYP_KEY_UP, key_map[i].key, 0, 0);
            return;
        }
    }
}

// The gamepad. A task samples it every 10 ms: the game looks once in a frame
// (28 ms), and a quick tap must not be lost.

// A trigger counts as pulled past 100 of 255.
#define TRIGGER 100

static atomic_uint pad_now;   // the buttons down at the last sample
static atomic_uint pad_seen;  // and every button down since the game looked
static atomic_int  pad_x, pad_y;

static void sample_pad(void) {
    badge_hid_state_t st;
    badge_hid_get_state(&st);
    // Not st.device_connected: that goes when any USB device goes, also the
    // mouse next to a pad that stays. gamepad_seen is the pad's own.
    if (!st.gamepad_seen) {
        atomic_store(&pad_now, 0);
        atomic_store(&pad_x, 0);
        atomic_store(&pad_y, 0);
        return;
    }
    const gamepad_report_t* g = &st.gamepad;
    if (!g->valid) {
        return;
    }
    uint32_t b = 0;
    b |= g->buttons.a ? TYP_PAD_A : 0;
    b |= g->buttons.b ? TYP_PAD_B : 0;
    b |= g->buttons.x ? TYP_PAD_X : 0;
    b |= g->buttons.y ? TYP_PAD_Y : 0;
    b |= g->buttons.start ? TYP_PAD_START : 0;
    b |= g->buttons.select ? TYP_PAD_BACK : 0;
    b |= g->buttons.l1 ? TYP_PAD_LB : 0;
    b |= g->buttons.r1 ? TYP_PAD_RB : 0;
    b |= (g->buttons.l2 || g->lt > TRIGGER) ? TYP_PAD_LT : 0;
    b |= (g->buttons.r2 || g->rt > TRIGGER) ? TYP_PAD_RT : 0;
    b |= g->dpad_up ? TYP_PAD_UP : 0;
    b |= g->dpad_down ? TYP_PAD_DOWN : 0;
    b |= g->dpad_left ? TYP_PAD_LEFT : 0;
    b |= g->dpad_right ? TYP_PAD_RIGHT : 0;
    atomic_store(&pad_now, b);
    atomic_fetch_or(&pad_seen, b);
    const int x = (g->lx - 128) * 258, y = (g->ly - 128) * 258;
    atomic_store(&pad_x, x < -32767 ? -32767 : x);
    atomic_store(&pad_y, y < -32767 ? -32767 : y);
}

void ty_input_pad(typ_pad_t* out) {
    out->buttons = atomic_exchange(&pad_seen, 0) | atomic_load(&pad_now);
    out->lx      = (int16_t)atomic_load(&pad_x);
    out->ly      = (int16_t)atomic_load(&pad_y);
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
            // The power button here and not in ty_input_poll(): a game that
            // loads or hangs does not get there.
            if (event.type == INPUT_EVENT_TYPE_ACTION) {
                if (event.args_action.type == BSP_INPUT_ACTION_TYPE_POWER_BUTTON && event.args_action.state) {
                    ty_tanmatsu_leave();
                }
            } else if (event.type == INPUT_EVENT_TYPE_SCANCODE) {
                xQueueSend(game_queue, &event, 0);
            } else if (event.type == INPUT_EVENT_TYPE_NAVIGATION && event.args_navigation.state) {
                const int step = event.args_navigation.key == BSP_INPUT_NAVIGATION_KEY_VOLUME_UP     ? 5
                                 : event.args_navigation.key == BSP_INPUT_NAVIGATION_KEY_VOLUME_DOWN ? -5
                                                                                                     : 0;
                if (step != 0) {
                    tpk_audio_set_volume(tpk_audio_get_volume() + step);
                }
            }
        }
        sample_pad();
    }
}

void ty_input_start(void) {
    if (bsp_input_get_queue(&bsp_queue) != ESP_OK || bsp_queue == NULL) {
        return;
    }
    game_queue = xQueueCreate(128, sizeof(bsp_input_event_t));
    if (game_queue == NULL ||
        xTaskCreatePinnedToCore(drain_task, "ty-input", 4096, NULL, 6, &drain_handle, 1) != pdPASS) {
        ESP_LOGE("ty-input", "Could not start the input task");
    }
}

void ty_input_stop(void) {
    if (drain_handle != NULL && drain_handle != xTaskGetCurrentTaskHandle()) {
        vTaskDelete(drain_handle);
        drain_handle = NULL;
    }
}

bool ty_input_poll(typ_event_t* ev) {
    if (queue_count == 0) {
        bsp_input_event_t event;
        while (game_queue != NULL && queue_count < QUEUE_SIZE - 16 && xQueueReceive(game_queue, &event, 0) == pdTRUE) {
            handle_scancode(event.args_scancode.scancode);
        }
        poll_mouse();
    }
    if (queue_count == 0) {
        return false;
    }
    *ev        = queue[queue_head];
    queue_head = (queue_head + 1) % QUEUE_SIZE;
    queue_count--;
    return true;
}
