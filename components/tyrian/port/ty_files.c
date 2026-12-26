// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: GPL-2.0-or-later
//
// The engine's files, its messages and its end (ty_prefix.h).
//
// Without HOME, OpenTyrian2000 keeps its saves and its settings in ".":
// here that is typ_save_dir(). It writes all of the saved games as one file,
// so a badge that loses its power in the middle of that would lose them all.
// A save is therefore written next to the old one, and takes its place when
// it is complete.

#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ty_engine.h"
#include "ty_platform.h"

static char error_line[240];

static struct {
    FILE* f;
    char  temp[200];
    char  path[200];
} saving;

FILE* ty_fopen(const char* path, const char* mode) {
    char full[200];
    if (path[0] == '.' && path[1] == '/') {
        snprintf(full, sizeof(full), "%s/%s", typ_save_dir(), path + 2);
        path = full;
        if (mode[0] == 'w' && saving.f == NULL) {
            snprintf(saving.path, sizeof(saving.path), "%s", full);
            snprintf(saving.temp, sizeof(saving.temp), "%s/new.tmp", typ_save_dir());
            saving.f = fopen(saving.temp, mode);
            return saving.f;
        }
        if (mode[0] == 'r') {
            // The power went between the two steps of ty_fclose().
            struct stat st;
            char        old[210];
            snprintf(old, sizeof(old), "%s.old", full);
            if (stat(full, &st) != 0 && stat(old, &st) == 0) {
                rename(old, full);
            }
        }
    }
    FILE* f = fopen(path, mode);
    if (f != NULL && mode[0] == 'r') {
        // The engine reads a byte or a word at a time.
        setvbuf(f, NULL, _IOFBF, 16384);
    }
    return f;
}

int ty_fclose(FILE* f) {
    if (f == NULL || f != saving.f) {
        return fclose(f);
    }
    saving.f      = NULL;
    const bool ok = fflush(f) == 0 && ferror(f) == 0;
    fsync(fileno(f));
    if (fclose(f) != 0 || !ok) {
        unlink(saving.temp);
        typ_log(true, "error: a file could not be saved: is the card full?");
        return EOF;
    }
    // FAT does not rename over a file that is there.
    char old[210];
    snprintf(old, sizeof(old), "%s.old", saving.path);
    unlink(old);
    rename(saving.path, old);
    if (rename(saving.temp, saving.path) != 0) {
        rename(old, saving.path);
        typ_log(true, "error: a file could not be saved");
        return EOF;
    }
    unlink(old);
    return 0;
}

int ty_mkdir(const char* path, int mode) {
    // The save folder is there before the engine starts.
    if (strcmp(path, ".") == 0) {
        return 0;
    }
    return mkdir(path, (mode_t)mode);
}

// Whole lines for the log: the engine writes some in parts.
static void put(bool error, const char* format, va_list args) {
    static char   line[2][240];
    static size_t used[2];
    char          text[240];
    vsnprintf(text, sizeof(text), format, args);
    for (const char* p = text; *p != '\0'; p++) {
        char*   l = line[error];
        size_t* n = &used[error];
        if (*p != '\n' && *n < sizeof(line[0]) - 1) {
            l[(*n)++] = *p;
        }
        if (*p == '\n' || *n == sizeof(line[0]) - 1) {
            l[*n] = '\0';
            if (*n > 0) {
                typ_log(error, l);
                if (error && strncmp(l, "error", 5) == 0 && error_line[0] == '\0') {
                    snprintf(error_line, sizeof(error_line), "%s", l);
                }
            }
            *n = 0;
        }
    }
}

int ty_printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    put(false, format, args);
    va_end(args);
    return 0;
}

int ty_fprintf(FILE* f, const char* format, ...) {
    va_list args;
    va_start(args, format);
    int res = 0;
    if (f == stdout || f == stderr) {
        put(f == stderr, format, args);
    } else {
        res = vfprintf(f, format, args);
    }
    va_end(args);
    return res;
}

void ty_exit(int status) {
    // The power button ends the engine from its event loop, where it does
    // not save its settings and high scores as it does behind "Quit".
    if (status == 0 && ty_sdl_quit_sent()) {
        ty_engine_save();
    }
    typ_exit(status, error_line);
}
