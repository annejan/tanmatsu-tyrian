// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// What the SDL stand-in (ty_sdl.c), the picture (ty_video.c) and the files
// (ty_files.c) need from the machine below them. The badge has it in
// ty_tanmatsu.c, a PC in host/host_platform.c.

#pragma once

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The largest picture: the panel, for the unscaled mode.
#define TYP_MAX_W 800
#define TYP_MAX_H 480

#define TYP_AUDIO_RATE 44100

typedef enum {
    TYP_NONE = 0,
    TYP_KEY_DOWN,     // code: an SDL scancode
    TYP_KEY_UP,
    TYP_MOVE,         // dx, dy: how far the mouse moved
    TYP_BUTTON_DOWN,  // code: 1 left, 2 middle, 3 right
    TYP_BUTTON_UP,
    TYP_QUIT,
} typ_event_type_t;

typedef struct {
    typ_event_type_t type;
    uint32_t         code;
    int              dx, dy;
} typ_event_t;

// The gamepad, buttons by their place on an Xbox pad.
enum {
    TYP_PAD_A     = 1 << 0,
    TYP_PAD_B     = 1 << 1,
    TYP_PAD_X     = 1 << 2,
    TYP_PAD_Y     = 1 << 3,
    TYP_PAD_START = 1 << 4,
    TYP_PAD_BACK  = 1 << 5,
    TYP_PAD_LB    = 1 << 6,
    TYP_PAD_RB    = 1 << 7,
    TYP_PAD_LT    = 1 << 8,
    TYP_PAD_RT    = 1 << 9,
    TYP_PAD_UP    = 1 << 10,
    TYP_PAD_DOWN  = 1 << 11,
    TYP_PAD_LEFT  = 1 << 12,
    TYP_PAD_RIGHT = 1 << 13,
};
typedef struct {
    uint32_t buttons;  // down now, or down for a moment since the last call
    int16_t  lx, ly;   // left stick, -32767 to 32767, down is positive
} typ_pad_t;
void typ_pad(typ_pad_t* out);  // all zero without a pad

// A picture of TYP_MAX_W x TYP_MAX_H RGB565 pixels that nothing reads now.
// Between two pictures its number stays the same buffer (0 to 2).
uint16_t* typ_picture(int* number);
// Shows the left w pixels and top h lines of it, lines w pixels apart, as
// large as fits. A pixel is `aspect` times as tall as it is wide.
void typ_present(const uint16_t* picture, int w, int h, float aspect);

// Memory for one of the engine's 320x200 screens: the fastest there is.
void* typ_alloc_screen(size_t bytes);

uint32_t typ_ticks_ms(void);
uint32_t typ_micros(void);
void     typ_delay_ms(uint32_t ms);

bool typ_poll(typ_event_t* ev);

// Fills `frames` stereo frames of signed 16 bit at TYP_AUDIO_RATE.
typedef void (*typ_audio_fill_t)(int16_t* samples, int frames);
bool typ_audio_start(typ_audio_fill_t fill);
void typ_audio_stop(void);
void typ_audio_lock(void);
void typ_audio_unlock(void);

// A line of the engine's, for the log. `error`: it went to stderr.
void typ_log(bool error, const char* line);

// The game's files and its saves. The engine is started with
// --data=<data folder>, and writes its saves to the folder ".".
const char* typ_save_dir(void);

// The end of the program. status 0 is a normal end. `why` is the last thing
// the engine wrote to stderr.
void typ_exit(int status, const char* why) __attribute__((noreturn));

// Counted by ty_sdl.c and ty_video.c, for the heartbeat line. A call takes
// the numbers and sets them to zero.
typedef struct {
    uint32_t frames;      // pictures presented
    uint32_t convert_us;  // 8 bit to RGB565
    uint32_t present_us;  // in typ_picture() and typ_present()
    uint32_t mix_us;      // in the sound callback
    uint32_t mix_worst;   // the longest one
    uint32_t delay_us;    // in SDL_Delay(): the time the game had to spare
} typ_stats_t;
void typ_take_stats(typ_stats_t* out);
void typ_count_frame(uint32_t convert_us, uint32_t present_us);
