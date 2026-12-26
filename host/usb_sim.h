// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
#pragma once

#include <stdbool.h>
#include <stdint.h>

// Starts the badge's own USB input code with the devices of a script.
bool usb_sim_start(const char* path, uint32_t (*now_ms)(void));
