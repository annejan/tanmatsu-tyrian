// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT

#pragma once

#include "ty_platform.h"

void ty_input_start(void);
void ty_input_stop(void);
bool ty_input_poll(typ_event_t* ev);
void ty_input_pad(typ_pad_t* out);

// The power button (ty_tanmatsu.c).
void ty_tanmatsu_leave(void);
