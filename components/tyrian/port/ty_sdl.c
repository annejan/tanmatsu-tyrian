// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The functions of shim/SDL.h on ty_platform.h. The engine calls them from
// one task; only audio_fill() runs on another.

#include "SDL.h"
#include "ty_engine.h"
#include "ty_platform.h"

static volatile uint32_t stat_frames, stat_convert, stat_present, stat_mix, stat_mix_worst, stat_delay;

void typ_count_frame(uint32_t convert_us, uint32_t present_us) {
    stat_frames++;
    stat_convert += convert_us;
    stat_present += present_us;
}

void typ_take_stats(typ_stats_t* out) {
    out->frames     = stat_frames;
    out->convert_us = stat_convert;
    out->present_us = stat_present;
    out->mix_us     = stat_mix;
    out->mix_worst  = stat_mix_worst;
    out->delay_us   = stat_delay;
    stat_frames = stat_convert = stat_present = stat_mix = stat_mix_worst = stat_delay = 0;
}

// General

int SDL_Init(Uint32 flags) {
    (void)flags;
    return 0;
}

int SDL_InitSubSystem(Uint32 flags) {
    (void)flags;
    return 0;
}

void SDL_QuitSubSystem(Uint32 flags) {
    (void)flags;
}

void SDL_Quit(void) {
}

const char* SDL_GetError(void) {
    return "not there";
}

Uint32 SDL_GetTicks(void) {
    return typ_ticks_ms();
}

void SDL_Delay(Uint32 ms) {
    const uint32_t start = typ_micros();
    typ_delay_ms(ms);
    stat_delay += typ_micros() - start;
}

size_t SDL_strlcpy(char* dst, const char* src, size_t size) {
    const size_t len = strlen(src);
    if (size > 0) {
        const size_t n = len < size - 1 ? len : size - 1;
        memcpy(dst, src, n);
        dst[n] = '\0';
    }
    return len;
}

// Surfaces

SDL_Surface* SDL_CreateRGBSurface(Uint32 flags, int w, int h, int depth, Uint32 r, Uint32 g, Uint32 b, Uint32 a) {
    static SDL_PixelFormat format8 = {8, 1};
    (void)flags, (void)depth, (void)r, (void)g, (void)b, (void)a;
    SDL_Surface* s = calloc(1, sizeof(*s));
    if (s == NULL) {
        return NULL;
    }
    s->format = &format8;
    s->w      = w;
    s->h      = h;
    s->pitch  = w;
    s->pixels = typ_alloc_screen((size_t)w * h);
    if (s->pixels == NULL) {
        free(s);
        return NULL;
    }
    memset(s->pixels, 0, (size_t)w * h);
    return s;
}

void SDL_FreeSurface(SDL_Surface* surface) {
    if (surface != NULL) {
        free(surface->pixels);
        free(surface);
    }
}

int SDL_FillRect(SDL_Surface* dst, const SDL_Rect* rect, Uint32 color) {
    int x0 = 0, y0 = 0, x1 = dst->w, y1 = dst->h;
    if (rect != NULL) {
        x0 = rect->x > 0 ? rect->x : 0;
        y0 = rect->y > 0 ? rect->y : 0;
        x1 = rect->x + rect->w < x1 ? rect->x + rect->w : x1;
        y1 = rect->y + rect->h < y1 ? rect->y + rect->h : y1;
    }
    for (int y = y0; y < y1 && x1 > x0; y++) {
        memset((uint8_t*)dst->pixels + (size_t)y * dst->pitch + x0, (int)color, (size_t)(x1 - x0));
    }
    return 0;
}

Uint32 SDL_MapRGB(const SDL_PixelFormat* format, Uint8 r, Uint8 g, Uint8 b) {
    (void)format;
    return (Uint32)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
}

int SDL_GetNumVideoDisplays(void) {
    return 1;
}

int SDL_GetWindowDisplayIndex(SDL_Window* window) {
    (void)window;
    return 0;
}

int SDL_ShowCursor(int toggle) {
    return toggle;
}

int SDL_SetRelativeMouseMode(SDL_bool enabled) {
    (void)enabled;
    return 0;
}

// Keys

// The names SDL has for them: opentyrian.cfg holds them.
static const struct {
    uint16_t    code;
    char        plain, shifted;  // on a US keyboard, for SDL_TEXTINPUT
    const char* name;
} keys[] = {
    {SDL_SCANCODE_1, '1', '!', "1"},
    {SDL_SCANCODE_2, '2', '@', "2"},
    {SDL_SCANCODE_3, '3', '#', "3"},
    {SDL_SCANCODE_4, '4', '$', "4"},
    {SDL_SCANCODE_5, '5', '%', "5"},
    {SDL_SCANCODE_6, '6', '^', "6"},
    {SDL_SCANCODE_7, '7', '&', "7"},
    {SDL_SCANCODE_8, '8', '*', "8"},
    {SDL_SCANCODE_9, '9', '(', "9"},
    {SDL_SCANCODE_0, '0', ')', "0"},
    {SDL_SCANCODE_RETURN, 0, 0, "Return"},
    {SDL_SCANCODE_ESCAPE, 0, 0, "Escape"},
    {SDL_SCANCODE_BACKSPACE, 0, 0, "Backspace"},
    {SDL_SCANCODE_TAB, 0, 0, "Tab"},
    {SDL_SCANCODE_SPACE, ' ', ' ', "Space"},
    {SDL_SCANCODE_MINUS, '-', '_', "-"},
    {SDL_SCANCODE_EQUALS, '=', '+', "="},
    {SDL_SCANCODE_LEFTBRACKET, '[', '{', "["},
    {SDL_SCANCODE_RIGHTBRACKET, ']', '}', "]"},
    {SDL_SCANCODE_BACKSLASH, '\\', '|', "\\"},
    {SDL_SCANCODE_SEMICOLON, ';', ':', ";"},
    {SDL_SCANCODE_APOSTROPHE, '\'', '"', "'"},
    {SDL_SCANCODE_GRAVE, '`', '~', "`"},
    {SDL_SCANCODE_COMMA, ',', '<', ","},
    {SDL_SCANCODE_PERIOD, '.', '>', "."},
    {SDL_SCANCODE_SLASH, '/', '?', "/"},
    {SDL_SCANCODE_CAPSLOCK, 0, 0, "CapsLock"},
    {SDL_SCANCODE_F1, 0, 0, "F1"},
    {SDL_SCANCODE_F2, 0, 0, "F2"},
    {SDL_SCANCODE_F3, 0, 0, "F3"},
    {SDL_SCANCODE_F4, 0, 0, "F4"},
    {SDL_SCANCODE_F5, 0, 0, "F5"},
    {SDL_SCANCODE_F6, 0, 0, "F6"},
    {SDL_SCANCODE_F7, 0, 0, "F7"},
    {SDL_SCANCODE_F8, 0, 0, "F8"},
    {SDL_SCANCODE_F9, 0, 0, "F9"},
    {SDL_SCANCODE_F10, 0, 0, "F10"},
    {SDL_SCANCODE_F11, 0, 0, "F11"},
    {SDL_SCANCODE_F12, 0, 0, "F12"},
    {SDL_SCANCODE_SCROLLLOCK, 0, 0, "ScrollLock"},
    {SDL_SCANCODE_INSERT, 0, 0, "Insert"},
    {SDL_SCANCODE_HOME, 0, 0, "Home"},
    {SDL_SCANCODE_PAGEUP, 0, 0, "PageUp"},
    {SDL_SCANCODE_DELETE, 0, 0, "Delete"},
    {SDL_SCANCODE_END, 0, 0, "End"},
    {SDL_SCANCODE_PAGEDOWN, 0, 0, "PageDown"},
    {SDL_SCANCODE_RIGHT, 0, 0, "Right"},
    {SDL_SCANCODE_LEFT, 0, 0, "Left"},
    {SDL_SCANCODE_DOWN, 0, 0, "Down"},
    {SDL_SCANCODE_UP, 0, 0, "Up"},
    {SDL_SCANCODE_NUMLOCKCLEAR, 0, 0, "Numlock"},
    {SDL_SCANCODE_KP_MINUS, '-', '-', "Keypad -"},
    {SDL_SCANCODE_KP_PLUS, '+', '+', "Keypad +"},
    {SDL_SCANCODE_KP_ENTER, 0, 0, "Keypad Enter"},
    {SDL_SCANCODE_KP_1, '1', '1', "Keypad 1"},
    {SDL_SCANCODE_KP_2, '2', '2', "Keypad 2"},
    {SDL_SCANCODE_KP_3, '3', '3', "Keypad 3"},
    {SDL_SCANCODE_KP_4, '4', '4', "Keypad 4"},
    {SDL_SCANCODE_KP_5, '5', '5', "Keypad 5"},
    {SDL_SCANCODE_KP_6, '6', '6', "Keypad 6"},
    {SDL_SCANCODE_KP_7, '7', '7', "Keypad 7"},
    {SDL_SCANCODE_KP_8, '8', '8', "Keypad 8"},
    {SDL_SCANCODE_KP_9, '9', '9', "Keypad 9"},
    {SDL_SCANCODE_KP_0, '0', '0', "Keypad 0"},
    {SDL_SCANCODE_LCTRL, 0, 0, "Left Ctrl"},
    {SDL_SCANCODE_LSHIFT, 0, 0, "Left Shift"},
    {SDL_SCANCODE_LALT, 0, 0, "Left Alt"},
    {SDL_SCANCODE_LGUI, 0, 0, "Left GUI"},
    {SDL_SCANCODE_RCTRL, 0, 0, "Right Ctrl"},
    {SDL_SCANCODE_RSHIFT, 0, 0, "Right Shift"},
    {SDL_SCANCODE_RALT, 0, 0, "Right Alt"},
};
#define KEYS (sizeof(keys) / sizeof(keys[0]))

const char* SDL_GetScancodeName(SDL_Scancode scancode) {
    static char letter[2];
    if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_Z) {
        letter[0] = (char)('A' + scancode - SDL_SCANCODE_A);
        return letter;
    }
    for (size_t i = 0; i < KEYS; i++) {
        if (keys[i].code == scancode) {
            return keys[i].name;
        }
    }
    return "";
}

SDL_Scancode SDL_GetScancodeFromName(const char* name) {
    if (name[0] != '\0' && name[1] == '\0') {
        const char c = (char)(name[0] & ~0x20);
        if (c >= 'A' && c <= 'Z') {
            return (SDL_Scancode)(SDL_SCANCODE_A + c - 'A');
        }
    }
    for (size_t i = 0; i < KEYS; i++) {
        if (strcmp(keys[i].name, name) == 0) {
            return (SDL_Scancode)keys[i].code;
        }
    }
    return SDL_SCANCODE_UNKNOWN;
}

static uint16_t mod_state;

SDL_Keymod SDL_GetModState(void) {
    return (SDL_Keymod)mod_state;
}

static uint16_t mod_of(uint32_t code) {
    switch (code) {
        case SDL_SCANCODE_LCTRL: return KMOD_LCTRL;
        case SDL_SCANCODE_RCTRL: return KMOD_RCTRL;
        case SDL_SCANCODE_LSHIFT: return KMOD_LSHIFT;
        case SDL_SCANCODE_RSHIFT: return KMOD_RSHIFT;
        case SDL_SCANCODE_LALT: return KMOD_LALT;
        case SDL_SCANCODE_RALT: return KMOD_RALT;
        case SDL_SCANCODE_LGUI: return KMOD_LGUI;
        default: return 0;
    }
}

static char text_of(uint32_t code) {
    if ((mod_state & (KMOD_CTRL | KMOD_LALT | KMOD_GUI)) != 0) {
        return 0;
    }
    const bool shift = (mod_state & KMOD_SHIFT) != 0;
    if (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_Z) {
        return (char)((shift ? 'A' : 'a') + code - SDL_SCANCODE_A);
    }
    for (size_t i = 0; i < KEYS; i++) {
        if (keys[i].code == code) {
            return shift ? keys[i].shifted : keys[i].plain;
        }
    }
    return 0;
}

// Events

#define PUSHED_MAX 64
static SDL_Event pushed[PUSHED_MAX];
static int       pushed_head, pushed_count;
static bool      quit_sent;

bool ty_sdl_quit_sent(void) {
    return quit_sent;
}

int SDL_PushEvent(SDL_Event* event) {
    if (pushed_count == PUSHED_MAX) {
        return 0;
    }
    pushed[(pushed_head + pushed_count) % PUSHED_MAX] = *event;
    pushed_count++;
    return 1;
}

// The window the engine thinks it has: two of its pixels for one of the
// game's, so that one count of a mouse is half a pixel of the game.
#define WINDOW_W 640
#define WINDOW_H 400
static int mouse_at_x = WINDOW_W / 2, mouse_at_y = WINDOW_H / 2;

static int clamp(int v, int max) {
    return v < 0 ? 0 : (v > max ? max : v);
}

// An arrow that stays down repeats, as SDL's keys do: the menus use it. Only
// the arrows, one repeat for each time the game looks, never a row of them.
#define REPEAT_FIRST_MS 400
#define REPEAT_NEXT_MS  100
static uint32_t repeat_key, repeat_at;

static void key_event(SDL_Event* e, uint32_t code, bool down) {
    memset(e, 0, sizeof(*e));
    const uint16_t mod = mod_of(code);
    mod_state          = (uint16_t)(down ? (mod_state | mod) : (mod_state & ~mod));
    e->type                = down ? SDL_KEYDOWN : SDL_KEYUP;
    e->key.state           = down ? SDL_PRESSED : SDL_RELEASED;
    e->key.keysym.scancode = (SDL_Scancode)code;
    e->key.keysym.mod      = mod_state;
}

int SDL_PollEvent(SDL_Event* event) {
    static bool focus_sent;
    if (!focus_sent) {
        // The engine takes no mouse movement in play before this.
        focus_sent = true;
        memset(event, 0, sizeof(*event));
        event->type         = SDL_WINDOWEVENT;
        event->window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        return 1;
    }
    if (pushed_count > 0) {
        *event      = pushed[pushed_head];
        pushed_head = (pushed_head + 1) % PUSHED_MAX;
        pushed_count--;
        return 1;
    }
    typ_event_t ev;
    while (typ_poll(&ev)) {
        switch (ev.type) {
            case TYP_KEY_DOWN:
            case TYP_KEY_UP: {
                const bool down = ev.type == TYP_KEY_DOWN;
                key_event(event, ev.code, down);
                if (ev.code >= SDL_SCANCODE_RIGHT && ev.code <= SDL_SCANCODE_UP) {
                    if (down) {
                        repeat_key = ev.code;
                        repeat_at  = typ_ticks_ms() + REPEAT_FIRST_MS;
                    } else if (repeat_key == ev.code) {
                        repeat_key = 0;
                    }
                }
                const char c = down ? text_of(ev.code) : 0;
                if (c != 0) {
                    SDL_Event text;
                    memset(&text, 0, sizeof(text));
                    text.type         = SDL_TEXTINPUT;
                    text.text.text[0] = c;
                    SDL_PushEvent(&text);
                }
                return 1;
            }
            case TYP_MOVE: {
                const int x = clamp(mouse_at_x + ev.dx, WINDOW_W - 1), y = clamp(mouse_at_y + ev.dy, WINDOW_H - 1);
                memset(event, 0, sizeof(*event));
                event->type        = SDL_MOUSEMOTION;
                event->motion.x    = x;
                event->motion.y    = y;
                event->motion.xrel = ev.dx;
                event->motion.yrel = ev.dy;
                mouse_at_x         = x;
                mouse_at_y         = y;
                return 1;
            }
            case TYP_BUTTON_DOWN:
            case TYP_BUTTON_UP:
                memset(event, 0, sizeof(*event));
                event->type          = ev.type == TYP_BUTTON_DOWN ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
                event->button.button = (Uint8)ev.code;
                event->button.state  = ev.type == TYP_BUTTON_DOWN ? SDL_PRESSED : SDL_RELEASED;
                event->button.x      = mouse_at_x;
                event->button.y      = mouse_at_y;
                return 1;
            case TYP_QUIT:
                memset(event, 0, sizeof(*event));
                event->type = SDL_QUIT;
                quit_sent   = true;
                return 1;
            default:
                break;
        }
    }
    if (repeat_key != 0 && (int32_t)(typ_ticks_ms() - repeat_at) >= 0) {
        repeat_at = typ_ticks_ms() + REPEAT_NEXT_MS;
        key_event(event, repeat_key, true);
        event->key.repeat = 1;
        return 1;
    }
    return 0;
}

// The gamepad. The engine looks for joysticks once, at its start, and gives
// the first six buttons of one to: fire, change the rear weapon's mode, left
// sidekick, right sidekick, menu, pause.

struct SDL_Joystick {
    typ_pad_t state;
};
static SDL_Joystick the_pad;

#define PAD_BUTTONS 6
static const uint32_t pad_buttons[PAD_BUTTONS] = {
    TYP_PAD_A | TYP_PAD_RT, TYP_PAD_B | TYP_PAD_LT, TYP_PAD_X | TYP_PAD_LB,
    TYP_PAD_Y | TYP_PAD_RB, TYP_PAD_START,          TYP_PAD_BACK,
};

int SDL_NumJoysticks(void) {
    return 1;
}

SDL_Joystick* SDL_JoystickOpen(int index) {
    return index == 0 ? &the_pad : NULL;
}

void SDL_JoystickClose(SDL_Joystick* joystick) {
    (void)joystick;
}

const char* SDL_JoystickName(SDL_Joystick* joystick) {
    (void)joystick;
    return "USB gamepad";
}

int SDL_JoystickNumAxes(SDL_Joystick* joystick) {
    (void)joystick;
    return 2;
}

int SDL_JoystickNumButtons(SDL_Joystick* joystick) {
    (void)joystick;
    return PAD_BUTTONS;
}

int SDL_JoystickNumHats(SDL_Joystick* joystick) {
    (void)joystick;
    return 1;
}

void SDL_JoystickUpdate(void) {
    typ_pad(&the_pad.state);
}

int SDL_JoystickEventState(int state) {
    return state;
}

Sint16 SDL_JoystickGetAxis(SDL_Joystick* joystick, int axis) {
    return axis == 0 ? joystick->state.lx : (axis == 1 ? joystick->state.ly : 0);
}

Uint8 SDL_JoystickGetButton(SDL_Joystick* joystick, int button) {
    return button >= 0 && button < PAD_BUTTONS && (joystick->state.buttons & pad_buttons[button]) != 0;
}

Uint8 SDL_JoystickGetHat(SDL_Joystick* joystick, int hat) {
    const uint32_t b = hat == 0 ? joystick->state.buttons : 0;
    return (Uint8)((b & TYP_PAD_UP ? SDL_HAT_UP : 0) | (b & TYP_PAD_RIGHT ? SDL_HAT_RIGHT : 0) |
                   (b & TYP_PAD_DOWN ? SDL_HAT_DOWN : 0) | (b & TYP_PAD_LEFT ? SDL_HAT_LEFT : 0));
}

// Sound: the engine mixes signed 16 bit mono, the codec takes stereo.

static SDL_AudioCallback mix;
static void*             mix_data;
static volatile bool     mix_paused = true;

static void audio_fill(int16_t* samples, int frames) {
    const uint32_t start = typ_micros();
    typ_audio_lock();
    if (mix_paused || mix == NULL) {
        memset(samples, 0, (size_t)frames * 4);
    } else {
        // Mono into the second half, then spread from the front: a place is
        // read before it is written over.
        int16_t* mono = samples + frames;
        mix(mix_data, (Uint8*)mono, frames * 2);
        for (int i = 0; i < frames; i++) {
            const int16_t v    = mono[i];
            samples[2 * i]     = v;
            samples[2 * i + 1] = v;
        }
    }
    typ_audio_unlock();
    const uint32_t took = typ_micros() - start;
    stat_mix += took;
    if (took > stat_mix_worst) {
        stat_mix_worst = took;
    }
}

SDL_AudioDeviceID SDL_OpenAudioDevice(const char* device, int iscapture, const SDL_AudioSpec* desired,
                                      SDL_AudioSpec* obtained, int allowed_changes) {
    (void)device, (void)iscapture, (void)allowed_changes;
    if (desired->format != AUDIO_S16SYS || desired->channels != 1) {
        return 0;
    }
    *obtained      = *desired;
    obtained->freq = TYP_AUDIO_RATE;
    mix            = desired->callback;
    mix_data       = desired->userdata;
    mix_paused     = true;
    return typ_audio_start(audio_fill) ? 1 : 0;
}

void SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on) {
    (void)dev;
    typ_audio_lock();
    mix_paused = pause_on != 0;
    typ_audio_unlock();
}

void SDL_CloseAudioDevice(SDL_AudioDeviceID dev) {
    SDL_PauseAudioDevice(dev, 1);
    typ_audio_stop();
}

void SDL_LockAudioDevice(SDL_AudioDeviceID dev) {
    (void)dev;
    typ_audio_lock();
}

void SDL_UnlockAudioDevice(SDL_AudioDeviceID dev) {
    (void)dev;
    typ_audio_unlock();
}

int SDL_BuildAudioCVT(SDL_AudioCVT* cvt, SDL_AudioFormat src_format, Uint8 src_channels, int src_rate,
                      SDL_AudioFormat dst_format, Uint8 dst_channels, int dst_rate) {
    if (src_format != AUDIO_S8 || dst_format != AUDIO_S16SYS || src_channels != 1 || dst_channels != 1 ||
        src_rate <= 0 || dst_rate < src_rate) {
        return -1;
    }
    memset(cvt, 0, sizeof(*cvt));
    cvt->src_rate = src_rate;
    cvt->dst_rate = dst_rate;
    cvt->len_mult = 2 * ((dst_rate + src_rate - 1) / src_rate);
    return 1;
}

// In place, from the end to the front: the output is the longer one. Between
// two samples a straight line.
int SDL_ConvertAudio(SDL_AudioCVT* cvt) {
    const int     n   = cvt->len;
    const int     out = (int)((int64_t)n * cvt->dst_rate / cvt->src_rate);
    const int8_t* in  = (const int8_t*)cvt->buf;
    int16_t*      dst = (int16_t*)(void*)cvt->buf;
    for (int i = out - 1; i >= 0; i--) {
        const int64_t at   = (int64_t)i * cvt->src_rate;
        const int     k    = (int)(at / cvt->dst_rate);
        const int     part = (int)(at % cvt->dst_rate);
        const int     a = in[k], b = k + 1 < n ? in[k + 1] : 0;
        dst[i] = (int16_t)(a * 256 + (int)((int64_t)(b - a) * 256 * part / cvt->dst_rate));
    }
    cvt->len_cvt = out * 2;
    return 0;
}
