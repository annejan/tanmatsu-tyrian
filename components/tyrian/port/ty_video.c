// SPDX-FileCopyrightText: 2007-2009 The OpenTyrian Development Team
// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// In the place of the engine's video.c, video_scale.c and
// video_scale_hqNx.c: the engine's 8 bit screens straight to RGB565, and the
// PPA makes them large (tpk_display). The engine's "Scaling Mode" menu item
// works; its scalers and its choice of a display are gone (sources.cmake
// takes them out of the menu).

#include "video.h"

#include <stdio.h>
#include <string.h>

#include "config.h"
#include "palette.h"
#include "ty_engine.h"
#include "ty_platform.h"
#include "video_scale.h"

const char* const scaling_mode_names[ScalingMode_MAX] = {
    "Center",
    "Integer",
    "Fit 8:5",
    "Fit 4:3",
};

int fullscreen_display;
// The game was drawn for a 4:3 monitor.
ScalingMode scaling_mode = SCALE_ASPECT_4_3;

SDL_Surface *VGAScreen, *VGAScreenSeg;
SDL_Surface* VGAScreen2;
SDL_Surface* game_screen;

SDL_Window*             main_window;
static SDL_PixelFormat  format565 = {16, 2};
SDL_PixelFormat*        main_window_tex_format = &format565;

uint                 scaler;
const struct Scalers scalers[]     = {{vga_width, vga_height, NULL, NULL, "None"}};
const uint           scalers_count = 1;

void set_scaler_by_name(const char* name) {
    (void)name;
}

bool init_scaler(unsigned int new_scaler) {
    (void)new_scaler;
    return true;
}

void init_video(void) {
    if (VGAScreen != NULL) {
        return;
    }
    // The one the engine draws to most comes first: it gets the best memory.
    game_screen  = SDL_CreateRGBSurface(0, vga_width, vga_height, 8, 0, 0, 0, 0);
    VGAScreenSeg = SDL_CreateRGBSurface(0, vga_width, vga_height, 8, 0, 0, 0, 0);
    VGAScreen2   = SDL_CreateRGBSurface(0, vga_width, vga_height, 8, 0, 0, 0, 0);
    VGAScreen    = VGAScreenSeg;
    if (game_screen == NULL || VGAScreenSeg == NULL || VGAScreen2 == NULL) {
        fprintf(stderr, "error: no memory for the screen\n");
        exit(EXIT_FAILURE);
    }
}

void deinit_video(void) {
    // The program ends right after this.
}

void reinit_fullscreen(int new_display) {
    fullscreen_display = new_display;
}

void toggle_fullscreen(void) {
}

void video_on_win_resize(void) {
}

bool set_scaling_mode_by_name(const char* name) {
    for (int i = 0; i < ScalingMode_MAX; i++) {
        if (strcmp(name, scaling_mode_names[i]) == 0) {
            scaling_mode = (ScalingMode)i;
            return true;
        }
    }
    return false;
}

void JE_clr256(SDL_Surface* screen) {
    SDL_FillRect(screen, NULL, 0);
}

void JE_showVGA(void) {
    // The picture in a larger black one gives the two scales without a
    // fraction: 400x240 fills the panel at exactly 2, and 800x480 at 1.
    static const struct {
        int   w, h;
        float aspect;
    } shapes[ScalingMode_MAX] = {
        [SCALE_CENTER]     = {800, 480, 1.0f},
        [SCALE_INTEGER]    = {400, 240, 1.0f},
        [SCALE_ASPECT_8_5] = {vga_width, vga_height, 1.0f},
        [SCALE_ASPECT_4_3] = {vga_width, vga_height, 1.2f},
    };
    static int shape_of[3] = {-1, -1, -1};  // whose black border a buffer has

    const uint32_t start = typ_micros();
    int            number;
    uint16_t*      picture = typ_picture(&number);
    const uint32_t got     = typ_micros();

    const int w = shapes[scaling_mode].w, h = shapes[scaling_mode].h;
    if (shape_of[number] != (int)scaling_mode) {
        shape_of[number] = (int)scaling_mode;
        memset(picture, 0, (size_t)w * h * 2);
    }

    // Two pixels to a word: the picture is in PSRAM.
    uint16_t table[256];
    for (int i = 0; i < 256; i++) {
        table[i] = (uint16_t)rgb_palette[i];
    }
    const uint8_t* src = VGAScreen->pixels;
    uint16_t*      dst = picture + (size_t)((h - vga_height) / 2) * w + (w - vga_width) / 2;
    for (int y = 0; y < vga_height; y++) {
        uint32_t* out = (uint32_t*)(void*)dst;
        for (int x = 0; x < vga_width; x += 4) {
            const uint32_t a = table[src[x]] | (uint32_t)table[src[x + 1]] << 16;
            const uint32_t b = table[src[x + 2]] | (uint32_t)table[src[x + 3]] << 16;
            *out++           = a;
            *out++           = b;
        }
        src += VGAScreen->pitch;
        dst += w;
    }
    const uint32_t converted = typ_micros();
    typ_present(picture, w, h, shapes[scaling_mode].aspect);
    typ_count_frame(converted - got, (got - start) + (typ_micros() - converted));
}

// The mouse. ty_sdl.c has a window of 640x400, two pixels for one of ours,
// whatever the size on the panel is.

void mapScreenPointToWindow(Sint32* const x, Sint32* const y) {
    *x = 2 * *x + 1;
    *y = 2 * *y + 1;
}

void mapWindowPointToScreen(Sint32* const x, Sint32* const y) {
    *x /= 2;
    *y /= 2;
}

// Of the odd half pixel the engine's own version loses the sign: a slow
// mouse would drift. Keep the rest for the next time.
void scaleWindowDistanceToScreen(Sint32* const x, Sint32* const y) {
    static Sint32 rest_x, rest_y;
    const Sint32  dx = *x + rest_x, dy = *y + rest_y;
    *x     = dx / 2;
    *y     = dy / 2;
    rest_x = dx - *x * 2;
    rest_y = dy - *y * 2;
}

void ty_engine_save(void) {
    JE_saveConfiguration();
}
