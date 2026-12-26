// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// ty_platform.h on a PC, without a window. The input comes from a script, a
// "shot" of it writes a PPM file, the sound goes to a raw file, and the end
// prints how long a frame took.
//
//   tyhost <data folder> <output folder> <seconds> [script] -- [the engine's options]
//
// The saves go to the output folder. The script: port/ty_script.h.
// TYHOST_FAST=1: the clock is not the PC's but jumps over every wait, so a
// long run takes seconds. The sound is then made on the game's thread.
//
// tyhost_usb is the same with the badge's own USB input code (usb_sim.c). It
// needs the PC's clock.

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "ty_engine.h"
#include "ty_platform.h"
#include "ty_script.h"
#ifdef TYHOST_USB
#include "ty_input.h"
#include "usb_sim.h"
#endif

static const char*      out_dir;
static uint32_t         run_ms = 10000;
static bool             fast;
static uint64_t         fast_us;
static uint16_t         buffer[TYP_MAX_W * TYP_MAX_H];
static int              shots, frames;
static uint64_t         mixed;
static typ_audio_fill_t fill_fn;
static FILE*            sound;
static volatile bool    sound_on;
static pthread_t        sound_thread;
static pthread_mutex_t  lock = PTHREAD_MUTEX_INITIALIZER;

static uint64_t real_us(void) {
    static uint64_t first;
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    const uint64_t now = (uint64_t)t.tv_sec * 1000000 + (uint64_t)t.tv_nsec / 1000;
    if (first == 0) {
        first = now;
    }
    return now - first;
}

static uint64_t now_us(void) {
    return fast ? fast_us : real_us();
}

static void make_sound(void) {
    int16_t block[512 * 2];
    while (sound_on && mixed < now_us() * TYP_AUDIO_RATE / 1000000) {
        fill_fn(block, 512);
        if (sound != NULL) {
            fwrite(block, 4, 512, sound);
        }
        mixed += 512;
    }
}

static void* sound_main(void* arg) {
    (void)arg;
    while (sound_on) {
        make_sound();
        usleep(2000);
    }
    return NULL;
}

static void finish(void) {
    typ_stats_t s;
    typ_take_stats(&s);
    printf("host: %d pictures in %u ms; mixer %.2f ms a second of sound; real time %.1f s\n", frames, typ_ticks_ms(),
           mixed ? s.mix_us / 1000.0 / ((double)mixed / TYP_AUDIO_RATE) : 0.0, (double)real_us() / 1e6);
    fflush(NULL);
    _exit(0);
}

uint16_t* typ_picture(int* number) {
    *number = 0;
    return buffer;
}

void typ_present(const uint16_t* p, int w, int h, float aspect) {
    (void)aspect;
    frames++;
    if (ty_script_take_shot()) {
        char name[512];
        snprintf(name, sizeof(name), "%s/shot%03d.ppm", out_dir, shots++);
        FILE* f = fopen(name, "wb");
        if (f != NULL) {
            fprintf(f, "P6\n%d %d\n255\n", w, h);
            for (int i = 0; i < w * h; i++) {
                const uint8_t rgb[3] = {(uint8_t)((p[i] >> 11) << 3), (uint8_t)(((p[i] >> 5) & 63) << 2),
                                        (uint8_t)((p[i] & 31) << 3)};
                fwrite(rgb, 1, 3, f);
            }
            fclose(f);
        }
        printf("host: %u ms: %s\n", typ_ticks_ms(), name);
    }
}

void* typ_alloc_screen(size_t bytes) {
    return malloc(bytes);
}

uint32_t typ_ticks_ms(void) {
    return (uint32_t)(now_us() / 1000);
}

uint32_t typ_micros(void) {
    return (uint32_t)real_us();
}

void typ_delay_ms(uint32_t ms) {
    if (fast) {
        fast_us += (ms ? ms : 1) * 1000;
        if (sound_on) {
            make_sound();
        }
    } else {
        usleep(ms * 1000);
    }
}

bool typ_poll(typ_event_t* ev) {
    const uint32_t now = typ_ticks_ms();
    if (now >= run_ms || ty_script_ended()) {
        finish();
    }
#ifdef TYHOST_USB
    return ty_script_poll(now, ev) || ty_input_poll(ev);
#else
    return ty_script_poll(now, ev);
#endif
}

void typ_pad(typ_pad_t* out) {
#ifdef TYHOST_USB
    ty_input_pad(out);  // the script's "pad" lines are reports of the USB device
#else
    *out = (typ_pad_t){ty_script_pad(), 0, 0};
#endif
}

bool typ_audio_start(typ_audio_fill_t fill) {
    char name[512];
    snprintf(name, sizeof(name), "%s/sound-44100-s16-stereo.raw", out_dir);
    sound    = fopen(name, "wb");
    fill_fn  = fill;
    sound_on = true;
    if (!fast) {
        pthread_create(&sound_thread, NULL, sound_main, NULL);
    }
    return true;
}

void typ_audio_stop(void) {
    sound_on = false;
    if (!fast) {
        pthread_join(sound_thread, NULL);
    }
}

void typ_audio_lock(void) {
    pthread_mutex_lock(&lock);
}

void typ_audio_unlock(void) {
    pthread_mutex_unlock(&lock);
}

void typ_log(bool error, const char* line) {
    printf("%s: %s\n", error ? "stderr" : "engine", line);
}

const char* typ_save_dir(void) {
    return out_dir;
}

void typ_exit(int status, const char* why) {
    printf("host: exit(%d) %s\n", status, why);
    finish();
    abort();
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        fprintf(stderr, "tyhost <data folder> <output folder> <seconds> [script] -- [the engine's options]\n");
        return 2;
    }
    fast    = getenv("TYHOST_FAST") != NULL;
    out_dir = argv[2];
    mkdir(out_dir, 0777);
    run_ms = (uint32_t)(atof(argv[3]) * 1000);
    int at = 4;
    if (at < argc && strcmp(argv[at], "--") != 0) {
#ifdef TYHOST_USB
        if (!usb_sim_start(argv[at], typ_ticks_ms)) {
            return 2;
        }
#endif
        if (!ty_script_load(argv[at++])) {
            fprintf(stderr, "no script\n");
            return 2;
        }
    }
    if (at < argc && strcmp(argv[at], "--") == 0) {
        at++;
    }
    static char data[512];
    snprintf(data, sizeof(data), "--data=%s", argv[1]);
    char* args[32] = {"opentyrian2000", data};
    int   n        = 2;
    while (at < argc && n < 31) {
        args[n++] = argv[at++];
    }
    unsetenv("HOME");
    unsetenv("XDG_CONFIG_HOME");
    opentyrian_main(n, args);
    typ_exit(0, "");
}
