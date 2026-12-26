// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#include "ty_script.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t ms;
    char     what[8];
    int      a, b;
} line_t;

static line_t*  lines;
static size_t   count, next;
static bool     shot, ended;
static uint32_t pad;
static uint32_t release_key, release_at;

bool ty_script_load(const char* path) {
    FILE* f = fopen(path, "r");
    if (f == NULL) {
        return false;
    }
    char   text[160];
    size_t room = 0;
    while (fgets(text, sizeof(text), f) != NULL) {
        line_t   l  = {0};
        unsigned ms = 0;
        if (text[0] == '#' || sscanf(text, "%u %7s %d %d", &ms, l.what, &l.a, &l.b) < 2) {
            continue;
        }
        l.ms = ms;
        if (count == room) {
            room         = room ? room * 2 : 64;
            line_t* more = realloc(lines, room * sizeof(*lines));
            if (more == NULL) {
                break;
            }
            lines = more;
        }
        lines[count++] = l;
    }
    fclose(f);
    return count > 0;
}

bool ty_script_poll(uint32_t now_ms, typ_event_t* ev) {
    if (release_key != 0 && (int32_t)(now_ms - release_at) >= 0) {
        *ev         = (typ_event_t){TYP_KEY_UP, release_key, 0, 0};
        release_key = 0;
        return true;
    }
    while (release_key == 0 && next < count && lines[next].ms <= now_ms) {
        const line_t* l = &lines[next++];
        if (strcmp(l->what, "key") == 0) {
            *ev         = (typ_event_t){TYP_KEY_DOWN, (uint32_t)l->a, 0, 0};
            release_key = (uint32_t)l->a;
            release_at  = now_ms + 60;
            return true;
        } else if (strcmp(l->what, "down") == 0) {
            *ev = (typ_event_t){TYP_KEY_DOWN, (uint32_t)l->a, 0, 0};
            return true;
        } else if (strcmp(l->what, "up") == 0) {
            *ev = (typ_event_t){TYP_KEY_UP, (uint32_t)l->a, 0, 0};
            return true;
        } else if (strcmp(l->what, "move") == 0) {
            *ev = (typ_event_t){TYP_MOVE, 0, l->a, l->b};
            return true;
        } else if (strcmp(l->what, "mdown") == 0) {
            *ev = (typ_event_t){TYP_BUTTON_DOWN, (uint32_t)l->a, 0, 0};
            return true;
        } else if (strcmp(l->what, "mup") == 0) {
            *ev = (typ_event_t){TYP_BUTTON_UP, (uint32_t)l->a, 0, 0};
            return true;
        } else if (strcmp(l->what, "quit") == 0) {
            *ev = (typ_event_t){TYP_QUIT, 0, 0, 0};
            return true;
        } else if (strcmp(l->what, "pad") == 0) {
            pad = (uint32_t)l->a;
        } else if (strcmp(l->what, "shot") == 0) {
            shot = true;
        } else if (strcmp(l->what, "end") == 0) {
            ended = true;
        }
    }
    return false;
}

bool ty_script_take_shot(void) {
    const bool s = shot;
    shot         = false;
    return s;
}

bool ty_script_ended(void) {
    return ended;
}

uint32_t ty_script_pad(void) {
    return pad;
}
