// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Tyrian 2000 (OpenTyrian2000) for the Tanmatsu: brings up the badge, reports a
// crash of the previous run, finds the game data on the SD card and hands
// over to the game (components/tyrian). From tanmatsu-fodder's main.c.
//
// The order is the port kit's (examples/minimal/main/main.c): the crash
// record first, then the SD log, the build stamp and the report. A run after
// a crash only reports it and goes back to the launcher. A message closes on
// a key press only.

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bsp/device.h"
#include "bsp/display.h"
#include "bsp/input.h"
#include "bsp/rtc.h"
#include "bsp/storage.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ty_tanmatsu.h"
#include "nvs_flash.h"
#include "pax_fonts.h"
#include "pax_gfx.h"
#include "pax_text.h"
#include "tpk_audio.h"
#include "tpk_crashlog.h"
#include "tpk_heartbeat.h"
#include "tpk_sdlog.h"

static const char TAG[] = "main";

// A picture as large as the panel, turned the way the panel is, with the
// title on it. Only before the game owns the display.
static bool screen_begin(pax_buf_t* fb, size_t* h_res, size_t* v_res) {
    bsp_display_color_format_t format = 0;
    bsp_display_endianness_t   endian = 0;
    if (bsp_display_get_parameters(h_res, v_res, &format, &endian) != ESP_OK) {
        return false;
    }
    pax_buf_init(fb, NULL, *h_res, *v_res, PAX_BUF_16_565RGB);
    pax_buf_reversed(fb, endian == BSP_DISPLAY_ENDIAN_BIG);
    switch (bsp_display_get_default_rotation()) {
        case BSP_DISPLAY_ROTATION_90:
            pax_buf_set_orientation(fb, PAX_O_ROT_CCW);
            break;
        case BSP_DISPLAY_ROTATION_180:
            pax_buf_set_orientation(fb, PAX_O_ROT_HALF);
            break;
        case BSP_DISPLAY_ROTATION_270:
            pax_buf_set_orientation(fb, PAX_O_ROT_CW);
            break;
        default:
            break;
    }
    pax_background(fb, 0xFF000000);
    pax_draw_text(fb, 0xFFD0A040, pax_font_sky_mono, 24, 48, 40, "Tyrian 2000");
    return true;
}

static void screen_end(pax_buf_t* fb, size_t h_res, size_t v_res, const char* footer) {
    pax_draw_text(fb, 0xFFA0A0A0, pax_font_sky_mono, 16, 48, pax_buf_get_height(fb) - 56, footer);
    bsp_display_blit(0, 0, h_res, v_res, pax_buf_get_pixels(fb));
    bsp_display_wait(UINT32_MAX);
    pax_buf_destroy(fb);
}

static void show_screen(const char* message, const char* footer) {
    pax_buf_t fb    = {0};
    size_t    h_res = 0, v_res = 0;
    if (screen_begin(&fb, &h_res, &v_res)) {
        pax_draw_text(&fb, 0xFFFFFFFF, pax_font_sky_mono, 16, 48, 80, message);
        screen_end(&fb, h_res, v_res, footer);
    }
}

// Shows a message until a key goes down, then returns to the launcher.
static void fatal_message(const char* message) {
    ESP_LOGE(TAG, "%s", message);
    tpk_sdlog_flush();
    show_screen(message, "Press any key to return to the launcher");
    QueueHandle_t queue = NULL;
    if (bsp_input_get_queue(&queue) == ESP_OK) {
        // A key that was down when the game stopped is released about now:
        // that is not an answer. A mouse sends no scancodes.
        vTaskDelay(pdMS_TO_TICKS(500));
        xQueueReset(queue);
        bsp_input_event_t event;
        while (xQueueReceive(queue, &event, portMAX_DELAY) == pdTRUE) {
            if (event.type == INPUT_EVENT_TYPE_SCANCODE &&
                (event.args_scancode.scancode & BSP_INPUT_SCANCODE_RELEASE_MODIFIER) == 0) {
                break;
            }
        }
    }
    tpk_sdlog_stop();
    bsp_device_restart_to_launcher();
}

// The BSP owns the SD card. A card that was busy in the launcher a moment ago
// can need a second try.
static esp_err_t mount_sd_card(void) {
    esp_err_t err = ESP_FAIL;
    for (int attempt = 0; attempt < 3; attempt++) {
        err = bsp_storage_mount(BSP_STORAGE_TYPE_SDCARD, TY_SD_MOUNT);
        if (err == ESP_OK) {
            return ESP_OK;
        }
        ESP_LOGW(TAG, "SD mount attempt %d failed: %s", attempt + 1, esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(300));
    }
    return err;
}

static bool exists(const char* path) {
    struct stat st;
    return stat(path, &st) == 0;
}

#define DATA_HELP                                                  \
    "Copy the files of Tyrian 2000 (tyrian1.lvl, tyrian.shp,\n"     \
    "music.mus and the others) to the folder " TY_FOLDER " on the\n" \
    "SD card. The GOG release works: see the README."

// What is missing, or NULL. FAT does not tell upper case from lower case.
// The engine needs all of these before its first menu, and ends without a
// picture when one is not there.
static const char* missing_file(void) {
    static const char* const names[] = {
        "tyrian1.lvl", "tyrian.hdt", "tyrian.shp", "palette.dat", "tyrian.pic",
        "tyrian.snd",  "voices.snd", "music.mus",  "tyrian.cdt",
    };
    static char path[64];
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        snprintf(path, sizeof(path), TY_GAME_DIR "/%s", names[i]);
        if (!exists(path)) {
            return names[i];
        }
    }
    return NULL;
}

// Tyrian 2.1, the older freeware release, has the same file names. Its
// sound file has 29 effects, that of Tyrian 2000 has 31.
static bool __attribute__((unused)) is_old_tyrian(void) {
    uint8_t count[2] = {0, 0};
    FILE*   f        = fopen(TY_GAME_DIR "/tyrian.snd", "rb");
    if (f != NULL) {
        if (fread(count, 1, 2, f) != 2) {
            count[0] = 0;
        }
        fclose(f);
    }
    return count[0] == 29 && count[1] == 0;
}

void app_main(void) {
    const bool crashed = tpk_crashlog_pending();

    // Never erase NVS here: the launcher's settings (WiFi) live in it.
    nvs_flash_init();

    const bsp_configuration_t bsp_configuration = {
        .display =
            {
                .requested_color_format = BSP_DISPLAY_COLOR_FORMAT_16_565RGB,
                .num_fbs                = 2,  // the PPA draws into one while the other is on screen
            },
    };
    esp_err_t res = bsp_device_initialize(&bsp_configuration);
    if (res != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize the BSP: %s", esp_err_to_name(res));
        bsp_device_restart_to_launcher();
        return;
    }

    if (mount_sd_card() != ESP_OK) {
        if (crashed) {
            bsp_device_restart_to_launcher();
        }
        fatal_message("No SD card found.\n\n" DATA_HELP);
        return;
    }

    mkdir(TY_GAME_DIR, 0777);
    mkdir(TY_SAVE_DIR, 0777);
#ifndef TY_RELEASE
    // No serial console on the Tanmatsu: the log goes to the card.
    tpk_sdlog_start(TY_GAME_DIR "/log.txt", TY_GAME_DIR "/log.old.txt");
#endif
    esp_log_level_set("BADGE_HID_HOST", ESP_LOG_WARN);

    // The build stamp changes at every link: it names the build of this log.
    const esp_app_desc_t* app = esp_app_get_description();
    char                  elf[17];
    esp_app_get_elf_sha256(elf, sizeof(elf));
    ESP_LOGI(TAG, "OpenTyrian2000 for Tanmatsu %s, ELF %s", app->version, elf);

    // A crash early in start-up must not take its own report with it.
    tpk_crashlog_report();
    tpk_crashlog_report_stall();
    tpk_sdlog_flush();
    if (crashed) {
        // For a test with nobody there: does nothing without a record.
        tpk_heartbeat_note_crash(TY_RECORD);
        // This run only reports the crash of the previous one.
        tpk_sdlog_stop();
        bsp_device_restart_to_launcher();
        return;
    }

    const char* missing = missing_file();
    if (missing != NULL) {
        char text[400];
        snprintf(text, sizeof(text), "Game data not found: %s\n\n%s", missing, DATA_HELP);
        fatal_message(text);
        return;
    }

#ifndef TY_TEST_ENGINE
    if (is_old_tyrian()) {
        fatal_message("These are the files of Tyrian 2.1.\n\nThis game needs the files of Tyrian 2000.\n\n" DATA_HELP);
        return;
    }
#endif

    // For the engine's Christmas mode, which it offers in December.
    bsp_rtc_update_time();

    show_screen("Loading...", "Power button: leave the game");
    tpk_sdlog_flush();
    // The volume that the player set in the launcher: the game saves none of
    // its own. Here and not in the game's task, because it reads the flash
    // chip, which a task with its stack in PSRAM must not do.
    tpk_audio_set_volume(tpk_audio_launcher_volume());
    ty_tanmatsu_start(fatal_message);
}
