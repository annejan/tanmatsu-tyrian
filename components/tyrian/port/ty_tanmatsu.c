// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The badge below ty_platform.h, and OpenTyrian2000's start and end. After
// tanmatsu-fodder's of_tanmatsu.cpp.

#include "ty_tanmatsu.h"

#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "badge_hid_host.h"
#include "bsp/device.h"
#include "bsp/power.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/idf_additions.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#include "tpk_audio.h"
#include "tpk_crashlog.h"
#include "tpk_display.h"
#include "tpk_heartbeat.h"
#include "tpk_profiler.h"
#include "tpk_sdlog.h"
#include "ty_engine.h"
#include "ty_input.h"
#include "ty_platform.h"
#include "ty_script.h"
#include "usb_mouse.h"

_Static_assert(TPK_AUDIO_SAMPLE_RATE == TYP_AUDIO_RATE, "set CONFIG_TPK_AUDIO_SAMPLE_RATE");

static const char TAG[] = "tyrian";

#define GAME_STACK       (192 * 1024)  // JE_loadMap() alone has 76 KB of local arrays
#define START_VOLUME     100   // the scale is in decibels: 60 is hardly heard
#define LEAVE_TIMEOUT_MS 3000  // how long the game gets to stop after the power button

static ty_fatal_fn  show_error;
static TaskHandle_t game_handle, leave_handle;
static atomic_bool  quit_asked;
static bool         display_ready, scripted;
static uint16_t*    pictures[3];  // one on its way to the panel, one waiting, one to draw into
static int          picture_number, shots;

static void __attribute__((noreturn)) quit_to_launcher(void) {
    // The game that ends and the power button can both get here.
    static atomic_flag quitting = ATOMIC_FLAG_INIT;
    if (atomic_flag_test_and_set(&quitting)) {
        for (;;) {
            vTaskDelay(portMAX_DELAY);
        }
    }
    tpk_crashlog_pause(true);
    ESP_LOGI(TAG, "Quitting to the launcher");
    tpk_heartbeat_quit();
#ifndef TY_RELEASE
    tpk_profiler_stop(TY_GAME_DIR "/profile.bin");
#endif
    // Nothing may keep running that could hold the badge on a blank screen:
    // the sound, the last picture, USB.
    tpk_audio_stop();
    if (display_ready) {
        tpk_display_present_wait_ms(500);
    }
    ty_input_stop();
    usb_mouse_stop_report();
    if (badge_hid_deinit() == ESP_OK) {
        bsp_power_set_usb_host_boost_enabled(false);
    }
    tpk_sdlog_flush();
    tpk_sdlog_stop();
    bsp_device_restart_to_launcher();
    for (;;) {
        vTaskDelay(portMAX_DELAY);
    }
}

// The engine's exit(). An error goes on the screen.
void typ_exit(int status, const char* why) {
    ESP_LOGI(TAG, "The engine ended (%d) %s", status, why);
    if (status != 0) {
        static char text[400];
        snprintf(text, sizeof(text),
                 "The game stopped:\n%.200s\n\nAre all files of Tyrian 2000 in " TY_FOLDER "\non the SD card, and whole?",
                 why[0] != '\0' ? why : "an error without a text");
        tpk_heartbeat_note("%s", text);
        tpk_crashlog_pause(true);
        tpk_audio_stop();
        if (display_ready) {
            tpk_display_present_wait_ms(500);
        }
        ty_input_stop();
        if (!scripted && show_error != NULL) {
            show_error(text);  // waits for a key and starts the launcher
        }
    }
    quit_to_launcher();
}

// A failed allocation is logged at once, at most 5 lines a second.
static void alloc_failed(size_t size, uint32_t caps, const char* function) {
    static int64_t window_us;
    static int     lines;
    const int64_t  now = esp_timer_get_time();
    if (now - window_us > 1000000) {
        window_us = now;
        lines     = 0;
    }
    if (++lines <= 5) {
        ESP_LOGW(TAG, "Allocation of %u bytes (caps 0x%x) failed in %s; internal %u free, PSRAM %u free", (unsigned)size,
                 (unsigned)caps, function ? function : "?", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    }
}

// args.txt: one option of OpenTyrian2000 on each line, for tests.
static void game_task(void* arg) {
    (void)arg;
    static char  data[]   = "--data=" TY_GAME_DIR;
    static char* argv[12] = {"opentyrian2000", data};
    int          argc     = 2;

    for (int i = 0; i < 3; i++) {
        pictures[i] = tpk_display_alloc_buffer(TYP_MAX_W, TYP_MAX_H);
    }
    if (pictures[0] == NULL || pictures[1] == NULL || pictures[2] == NULL ||
        tpk_display_init(TYP_MAX_W, TYP_MAX_H) != ESP_OK) {
        typ_exit(1, "error: could not start the display");
    }
    display_ready = true;

    FILE* f = fopen(TY_GAME_DIR "/args.txt", "r");
    if (f != NULL) {
        char line[80];
        while (argc < 11 && fgets(line, sizeof(line), f) != NULL) {
            line[strcspn(line, "\r\n")] = '\0';
            if (line[0] == '-') {
                argv[argc++] = strdup(line);
                ESP_LOGI(TAG, "argument: %s", line);
            }
        }
        fclose(f);
    }
    // Without them the engine keeps its saves in ".", which ty_files.c turns
    // into typ_save_dir().
    unsetenv("HOME");
    unsetenv("XDG_CONFIG_HOME");
    opentyrian_main(argc, argv);
    typ_exit(0, "");
}

// The port's part of the heartbeat line: where the time goes.
static void extra(char* text, size_t size) {
    static int64_t  last_us;
    static uint32_t last_idle[2], last_total;
    typ_stats_t     s;
    typ_take_stats(&s);
    const int64_t  now    = esp_timer_get_time();
    const uint32_t ms     = (uint32_t)((now - last_us) / 1000);
    const uint32_t frames = s.frames > 0 ? s.frames : 1;
    last_us               = now;
    int idle[2]           = {-1, -1};
#if CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
    const uint32_t total = (uint32_t)portGET_RUN_TIME_COUNTER_VALUE();
    for (int c = 0; c < 2; c++) {
        const uint32_t v = (uint32_t)ulTaskGetIdleRunTimeCounterForCore(c);
        if (total != last_total) {
            idle[c] = (int)(100ull * (v - last_idle[c]) / (total - last_total));
        }
        last_idle[c] = v;
    }
    last_total = total;
#endif
    tpk_display_stats_t d;
    tpk_display_get_stats(&d);
    snprintf(text, size,
             "a frame: convert %u us, present %u us; spare %u ms/s; sound %u ms/s, worst block %u us; "
             "idle %d%% %d%%; shown %u, replaced %u",
             (unsigned)(s.convert_us / frames), (unsigned)(s.present_us / frames),
             (unsigned)(ms ? s.delay_us / ms : 0), (unsigned)(ms ? s.mix_us / ms : 0), (unsigned)s.mix_worst, idle[0],
             idle[1], (unsigned)d.presented, (unsigned)d.replaced);
}

// The power button. The game gets a quit request and ends. A game that loads
// or hangs does not: a second press, or some seconds, and this task ends it.
static void leave_task(void* arg) {
    (void)arg;
    ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(LEAVE_TIMEOUT_MS));
    ESP_LOGW(TAG, "The game did not stop by itself");
    quit_to_launcher();
}

void ty_tanmatsu_leave(void) {
    if (leave_handle != NULL) {
        xTaskNotifyGive(leave_handle);
        return;
    }
    ESP_LOGI(TAG, "Power button: leaving");
    atomic_store(&quit_asked, true);
    // 8 KB: the quit flushes files and stops USB on this stack.
    if (xTaskCreatePinnedToCore(leave_task, "ty-leave", 8192, NULL, 7, &leave_handle, 1) != pdPASS) {
        leave_handle = NULL;
    }
}

static SemaphoreHandle_t audio_mutex;

void ty_tanmatsu_start(ty_fatal_fn fatal) {
    show_error = fatal;
#if CONFIG_PM_ENABLE
    // The sdkconfig turns on frequency scaling. The game wants full speed.
    static esp_pm_lock_handle_t pm_lock;
    if (esp_pm_lock_create(ESP_PM_CPU_FREQ_MAX, 0, "tyrian", &pm_lock) == ESP_OK) {
        esp_pm_lock_acquire(pm_lock);
    }
#endif
    heap_caps_register_failed_alloc_callback(alloc_failed);
    audio_mutex = xSemaphoreCreateRecursiveMutex();

    // script.txt is input for a run with nobody there. In every build, so
    // that the release build can be tested as it is. Such a run keeps a
    // record on the card: the release build has no log.
    scripted = ty_script_load(TY_GAME_DIR "/script.txt");
    tpk_heartbeat_set_extra(extra);
    if (scripted) {
        ESP_LOGW(TAG, "Input from " TY_GAME_DIR "/script.txt");
        tpk_heartbeat_record(TY_RECORD);
    }
    usb_mouse_start();
    ty_input_start();

    if (xTaskCreatePinnedToCoreWithCaps(game_task, "ty-game", GAME_STACK, NULL, 5, &game_handle, 0,
                                        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) != pdPASS) {
        typ_exit(1, "error: not enough memory to start the game");
    }
    tpk_heartbeat_watch_stack(game_handle);
#ifndef TY_RELEASE
    tpk_heartbeat_start(5);
    // The last minute before the quit, for port-kit/tools/profile_report.py.
    tpk_profiler_start(game_handle, 0);
#endif
    tpk_crashlog_watch();
}

// ty_platform.h

uint16_t* typ_picture(int* number) {
    // Of three pictures one is always free: a picture that still waits for
    // the panel is replaced by a newer one.
    for (;;) {
        for (int i = 1; i <= 3; i++) {
            const int next = (picture_number + i) % 3;
            if (!tpk_display_picture_busy(pictures[next])) {
                picture_number = next;
                *number        = next;
                return pictures[next];
            }
        }
        vTaskDelay(1);
    }
}

void typ_present(const uint16_t* picture, int w, int h, float aspect) {
    tpk_display_set_pixel_aspect(aspect);
    tpk_display_present_async_sized(picture, (size_t)w, (size_t)h, (size_t)w);
    tpk_heartbeat_frame();
    tpk_crashlog_progress();
    if (scripted && ty_script_take_shot()) {
        char name[80];
        snprintf(name, sizeof(name), TY_GAME_DIR "/shot%03d.raw", shots++);
        // Not inside the log call: a release build compiles that out.
        const esp_err_t err = tpk_display_dump_picture(name, picture, (size_t)w, (size_t)h, (size_t)w, false);
        ESP_LOGI(TAG, "script: %s %s", name, esp_err_to_name(err));
        tpk_heartbeat_note("%s %s", name, err == ESP_OK ? "written" : "NOT written");
    }
}

void* typ_alloc_screen(size_t bytes) {
    return heap_caps_malloc_prefer(bytes, 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
}

uint32_t typ_ticks_ms(void) {
    return (uint32_t)(esp_timer_get_time() / 1000);
}

uint32_t typ_micros(void) {
    return (uint32_t)esp_timer_get_time();
}

void typ_delay_ms(uint32_t ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

bool typ_poll(typ_event_t* ev) {
    tpk_crashlog_progress();
    if (atomic_exchange(&quit_asked, false)) {
        *ev = (typ_event_t){TYP_QUIT, 0, 0, 0};
        return true;
    }
    if (scripted) {
        if (ty_script_poll(typ_ticks_ms(), ev)) {
            return true;
        }
        if (ty_script_ended()) {
            tpk_heartbeat_note("the script's end");
            quit_to_launcher();
        }
    }
    return ty_input_poll(ev);
}

void typ_pad(typ_pad_t* out) {
    ty_input_pad(out);
    if (scripted) {
        out->buttons |= ty_script_pad();
    }
}

bool typ_audio_start(typ_audio_fill_t fill) {
    tpk_audio_set_volume(START_VOLUME);
    return tpk_audio_start(fill) == ESP_OK;
}

void typ_audio_stop(void) {
    tpk_audio_stop();
}

void typ_audio_lock(void) {
    xSemaphoreTakeRecursive(audio_mutex, portMAX_DELAY);
}

void typ_audio_unlock(void) {
    xSemaphoreGiveRecursive(audio_mutex);
}

void typ_log(bool error, const char* line) {
    if (error) {
        ESP_LOGW("engine", "%s", line);
        tpk_heartbeat_note("%s", line);
    } else {
        ESP_LOGI("engine", "%s", line);
    }
}

const char* typ_save_dir(void) {
    return TY_SAVE_DIR;
}
