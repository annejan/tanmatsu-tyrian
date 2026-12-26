// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#define TY_SD_MOUNT "/sd"
#ifdef TY_TEST_ENGINE
// A test build with another engine (-DTY_ENGINE=...), for the data of 2.1.
#define TY_FOLDER "/tyrian/test21"
#else
#define TY_FOLDER "/tyrian"  // as the player sees it on the card
#endif
#define TY_GAME_DIR TY_SD_MOUNT TY_FOLDER  // the game's files, the log
#define TY_SAVE_DIR TY_GAME_DIR "/saves"   // saved games, high scores, settings
#define TY_RECORD   TY_GAME_DIR "/test-record.txt"

// Shows a text until a key goes down, then starts the launcher.
typedef void (*ty_fatal_fn)(const char* text);

// Starts the game on a task of its own and returns.
void ty_tanmatsu_start(ty_fatal_fn fatal);
