// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// The part of SDL 2 that OpenTyrian2000 uses, for a build without SDL. The
// names and the numbers are SDL 2's. port/ty_sdl.c has the functions. The
// window, the renderer and the textures are only names here: port/ty_video.c
// takes the place of the engine's video.c.

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "SDL_endian.h"
#include "SDL_types.h"

typedef enum { SDL_FALSE = 0, SDL_TRUE = 1 } SDL_bool;

#define SDL_VERSION_ATLEAST(x, y, z) 0

#define SDL_INIT_AUDIO    0x00000010u
#define SDL_INIT_VIDEO    0x00000020u
#define SDL_INIT_JOYSTICK 0x00000200u

int         SDL_Init(Uint32 flags);
int         SDL_InitSubSystem(Uint32 flags);
void        SDL_QuitSubSystem(Uint32 flags);
void        SDL_Quit(void);
const char* SDL_GetError(void);
Uint32      SDL_GetTicks(void);
void        SDL_Delay(Uint32 ms);
size_t      SDL_strlcpy(char* dst, const char* src, size_t size);

// Video

typedef struct SDL_Rect {
    int x, y, w, h;
} SDL_Rect;

typedef struct SDL_Color {
    Uint8 r, g, b, a;
} SDL_Color;

typedef struct SDL_PixelFormat {
    Uint8 BitsPerPixel, BytesPerPixel;
} SDL_PixelFormat;

typedef struct SDL_Surface {
    Uint32           flags;
    SDL_PixelFormat* format;
    int              w, h, pitch;
    void*            pixels;
} SDL_Surface;

typedef struct SDL_Window  SDL_Window;
typedef struct SDL_Texture SDL_Texture;

// 8 bit surfaces only; the masks are ignored.
SDL_Surface* SDL_CreateRGBSurface(Uint32 flags, int w, int h, int depth, Uint32 r, Uint32 g, Uint32 b, Uint32 a);
void         SDL_FreeSurface(SDL_Surface* surface);
int          SDL_FillRect(SDL_Surface* dst, const SDL_Rect* rect, Uint32 color);
// RGB565, whatever the format says: the panel's.
Uint32       SDL_MapRGB(const SDL_PixelFormat* format, Uint8 r, Uint8 g, Uint8 b);
int          SDL_GetNumVideoDisplays(void);
int          SDL_GetWindowDisplayIndex(SDL_Window* window);

// Mouse

#define SDL_BUTTON_LEFT   1
#define SDL_BUTTON_MIDDLE 2
#define SDL_BUTTON_RIGHT  3
int SDL_ShowCursor(int toggle);
int SDL_SetRelativeMouseMode(SDL_bool enabled);

// Keys

typedef enum {
    SDL_SCANCODE_UNKNOWN = 0,
    SDL_SCANCODE_A       = 4,
    SDL_SCANCODE_B,
    SDL_SCANCODE_C,
    SDL_SCANCODE_D,
    SDL_SCANCODE_E,
    SDL_SCANCODE_F,
    SDL_SCANCODE_G,
    SDL_SCANCODE_H,
    SDL_SCANCODE_I,
    SDL_SCANCODE_J,
    SDL_SCANCODE_K,
    SDL_SCANCODE_L,
    SDL_SCANCODE_M,
    SDL_SCANCODE_N,
    SDL_SCANCODE_O,
    SDL_SCANCODE_P,
    SDL_SCANCODE_Q,
    SDL_SCANCODE_R,
    SDL_SCANCODE_S,
    SDL_SCANCODE_T,
    SDL_SCANCODE_U,
    SDL_SCANCODE_V,
    SDL_SCANCODE_W,
    SDL_SCANCODE_X,
    SDL_SCANCODE_Y,
    SDL_SCANCODE_Z,
    SDL_SCANCODE_1 = 30,
    SDL_SCANCODE_2,
    SDL_SCANCODE_3,
    SDL_SCANCODE_4,
    SDL_SCANCODE_5,
    SDL_SCANCODE_6,
    SDL_SCANCODE_7,
    SDL_SCANCODE_8,
    SDL_SCANCODE_9,
    SDL_SCANCODE_0,
    SDL_SCANCODE_RETURN       = 40,
    SDL_SCANCODE_ESCAPE       = 41,
    SDL_SCANCODE_BACKSPACE    = 42,
    SDL_SCANCODE_TAB          = 43,
    SDL_SCANCODE_SPACE        = 44,
    SDL_SCANCODE_MINUS        = 45,
    SDL_SCANCODE_EQUALS       = 46,
    SDL_SCANCODE_LEFTBRACKET  = 47,
    SDL_SCANCODE_RIGHTBRACKET = 48,
    SDL_SCANCODE_BACKSLASH    = 49,
    SDL_SCANCODE_SEMICOLON    = 51,
    SDL_SCANCODE_APOSTROPHE   = 52,
    SDL_SCANCODE_GRAVE        = 53,
    SDL_SCANCODE_COMMA        = 54,
    SDL_SCANCODE_PERIOD       = 55,
    SDL_SCANCODE_SLASH        = 56,
    SDL_SCANCODE_CAPSLOCK     = 57,
    SDL_SCANCODE_F1           = 58,
    SDL_SCANCODE_F2,
    SDL_SCANCODE_F3,
    SDL_SCANCODE_F4,
    SDL_SCANCODE_F5,
    SDL_SCANCODE_F6,
    SDL_SCANCODE_F7,
    SDL_SCANCODE_F8,
    SDL_SCANCODE_F9,
    SDL_SCANCODE_F10,
    SDL_SCANCODE_F11,
    SDL_SCANCODE_F12,
    SDL_SCANCODE_SCROLLLOCK   = 71,
    SDL_SCANCODE_INSERT       = 73,
    SDL_SCANCODE_HOME         = 74,
    SDL_SCANCODE_PAGEUP       = 75,
    SDL_SCANCODE_DELETE       = 76,
    SDL_SCANCODE_END          = 77,
    SDL_SCANCODE_PAGEDOWN     = 78,
    SDL_SCANCODE_RIGHT        = 79,
    SDL_SCANCODE_LEFT         = 80,
    SDL_SCANCODE_DOWN         = 81,
    SDL_SCANCODE_UP           = 82,
    SDL_SCANCODE_NUMLOCKCLEAR = 83,
    SDL_SCANCODE_KP_MINUS     = 86,
    SDL_SCANCODE_KP_PLUS      = 87,
    SDL_SCANCODE_KP_ENTER     = 88,
    SDL_SCANCODE_KP_1         = 89,
    SDL_SCANCODE_KP_2,
    SDL_SCANCODE_KP_3,
    SDL_SCANCODE_KP_4,
    SDL_SCANCODE_KP_5,
    SDL_SCANCODE_KP_6,
    SDL_SCANCODE_KP_7,
    SDL_SCANCODE_KP_8,
    SDL_SCANCODE_KP_9,
    SDL_SCANCODE_KP_0,
    SDL_SCANCODE_LCTRL  = 224,
    SDL_SCANCODE_LSHIFT = 225,
    SDL_SCANCODE_LALT   = 226,
    SDL_SCANCODE_LGUI   = 227,
    SDL_SCANCODE_RCTRL  = 228,
    SDL_SCANCODE_RSHIFT = 229,
    SDL_SCANCODE_RALT   = 230,
    SDL_NUM_SCANCODES   = 512
} SDL_Scancode;

typedef enum {
    KMOD_NONE   = 0,
    KMOD_LSHIFT = 0x0001,
    KMOD_RSHIFT = 0x0002,
    KMOD_LCTRL  = 0x0040,
    KMOD_RCTRL  = 0x0080,
    KMOD_LALT   = 0x0100,
    KMOD_RALT   = 0x0200,
    KMOD_LGUI   = 0x0400,
    KMOD_RGUI   = 0x0800,
    KMOD_CTRL   = 0x00c0,
    KMOD_SHIFT  = 0x0003,
    KMOD_ALT    = 0x0300,
    KMOD_GUI    = 0x0c00
} SDL_Keymod;

SDL_Keymod   SDL_GetModState(void);
const char*  SDL_GetScancodeName(SDL_Scancode scancode);
SDL_Scancode SDL_GetScancodeFromName(const char* name);

// Events

typedef enum {
    SDL_QUIT            = 0x100,
    SDL_WINDOWEVENT     = 0x200,
    SDL_KEYDOWN         = 0x300,
    SDL_KEYUP           = 0x301,
    SDL_TEXTEDITING     = 0x302,
    SDL_TEXTINPUT       = 0x303,
    SDL_MOUSEMOTION     = 0x400,
    SDL_MOUSEBUTTONDOWN = 0x401,
    SDL_MOUSEBUTTONUP   = 0x402
} SDL_EventType;

enum { SDL_WINDOWEVENT_RESIZED = 5, SDL_WINDOWEVENT_FOCUS_GAINED = 12, SDL_WINDOWEVENT_FOCUS_LOST = 13 };
enum { SDL_RELEASED = 0, SDL_PRESSED = 1 };
enum { SDL_QUERY = -1, SDL_IGNORE = 0, SDL_ENABLE = 1 };

#define SDL_TEXTINPUTEVENT_TEXT_SIZE 32

typedef struct SDL_Keysym {
    SDL_Scancode scancode;
    Sint32       sym;
    Uint16       mod;
    Uint32       unused;
} SDL_Keysym;

typedef struct SDL_WindowEvent {
    Uint32 type;
    Uint8  event;
} SDL_WindowEvent;

typedef struct SDL_KeyboardEvent {
    Uint32     type;
    Uint8      state, repeat;
    SDL_Keysym keysym;
} SDL_KeyboardEvent;

typedef struct SDL_TextInputEvent {
    Uint32 type;
    char   text[SDL_TEXTINPUTEVENT_TEXT_SIZE];
} SDL_TextInputEvent;

typedef struct SDL_MouseMotionEvent {
    Uint32 type;
    Sint32 x, y, xrel, yrel;
} SDL_MouseMotionEvent;

typedef struct SDL_MouseButtonEvent {
    Uint32 type;
    Uint8  button, state;
    Sint32 x, y;
} SDL_MouseButtonEvent;

typedef union SDL_Event {
    Uint32               type;
    SDL_WindowEvent      window;
    SDL_KeyboardEvent    key;
    SDL_TextInputEvent   text;
    SDL_MouseMotionEvent motion;
    SDL_MouseButtonEvent button;
} SDL_Event;

int SDL_PollEvent(SDL_Event* event);
int SDL_PushEvent(SDL_Event* event);

// Joystick: one, always there, for the USB gamepad.

typedef struct SDL_Joystick SDL_Joystick;

#define SDL_HAT_CENTERED 0x00
#define SDL_HAT_UP       0x01
#define SDL_HAT_RIGHT    0x02
#define SDL_HAT_DOWN     0x04
#define SDL_HAT_LEFT     0x08

int           SDL_NumJoysticks(void);
SDL_Joystick* SDL_JoystickOpen(int index);
void          SDL_JoystickClose(SDL_Joystick* joystick);
const char*   SDL_JoystickName(SDL_Joystick* joystick);
int           SDL_JoystickNumAxes(SDL_Joystick* joystick);
int           SDL_JoystickNumButtons(SDL_Joystick* joystick);
int           SDL_JoystickNumHats(SDL_Joystick* joystick);
void          SDL_JoystickUpdate(void);
int           SDL_JoystickEventState(int state);
Sint16        SDL_JoystickGetAxis(SDL_Joystick* joystick, int axis);
Uint8         SDL_JoystickGetButton(SDL_Joystick* joystick, int button);
Uint8         SDL_JoystickGetHat(SDL_Joystick* joystick, int hat);

// Sound

typedef Uint16 SDL_AudioFormat;
#define AUDIO_S8     0x8008
#define AUDIO_S16SYS 0x8010

#define SDL_AUDIO_ALLOW_FREQUENCY_CHANGE 0x01
#define SDL_AUDIO_ALLOW_SAMPLES_CHANGE   0x08

typedef void (*SDL_AudioCallback)(void* userdata, Uint8* stream, int len);

typedef struct SDL_AudioSpec {
    int               freq;
    SDL_AudioFormat   format;
    Uint8             channels, silence;
    Uint16            samples;
    Uint32            size;
    SDL_AudioCallback callback;
    void*             userdata;
} SDL_AudioSpec;

typedef Uint32 SDL_AudioDeviceID;

// One device: signed 16 bit mono at TYP_AUDIO_RATE.
SDL_AudioDeviceID SDL_OpenAudioDevice(const char* device, int iscapture, const SDL_AudioSpec* desired,
                                      SDL_AudioSpec* obtained, int allowed_changes);
void              SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on);
void              SDL_CloseAudioDevice(SDL_AudioDeviceID dev);
void              SDL_LockAudioDevice(SDL_AudioDeviceID dev);
void              SDL_UnlockAudioDevice(SDL_AudioDeviceID dev);

// Signed 8 bit mono to signed 16 bit mono at another rate only.
typedef struct SDL_AudioCVT {
    int    src_rate, dst_rate;
    Uint8* buf;
    int    len, len_cvt, len_mult;
} SDL_AudioCVT;
int SDL_BuildAudioCVT(SDL_AudioCVT* cvt, SDL_AudioFormat src_format, Uint8 src_channels, int src_rate,
                      SDL_AudioFormat dst_format, Uint8 dst_channels, int dst_rate);
int SDL_ConvertAudio(SDL_AudioCVT* cvt);
