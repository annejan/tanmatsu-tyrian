// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// In front of every file of the engine (-include). The badge has no working
// folder, no terminal and no process that can end: ty_files.c has the
// functions that take their place.

#pragma once

// These first: the names below are macros from here on.
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

FILE* ty_fopen(const char* path, const char* mode);
int   ty_fclose(FILE* f);
int   ty_printf(const char* format, ...) __attribute__((format(printf, 1, 2)));
int   ty_fprintf(FILE* f, const char* format, ...) __attribute__((format(printf, 2, 3)));
int   ty_mkdir(const char* path, int mode);
void  ty_exit(int status) __attribute__((noreturn));

#define fopen   ty_fopen
#define fclose  ty_fclose
#define printf  ty_printf
#define fprintf ty_fprintf
#define mkdir   ty_mkdir
#define exit    ty_exit
