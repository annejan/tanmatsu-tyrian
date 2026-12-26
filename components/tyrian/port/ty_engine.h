// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
//
// Between the port's own files.

#pragma once

#include <stdbool.h>

// main() of the engine's opentyr.c (sources.cmake renames it).
int opentyrian_main(int argc, char* argv[]);

// Settings, high scores and saved games to their files (ty_video.c, which
// sees the engine's headers).
void ty_engine_save(void);

// True when SDL_PollEvent() has given the engine an SDL_QUIT.
bool ty_sdl_quit_sent(void);
