// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
#pragma once
// The part of FreeRTOS that the input code uses, on threads (usb_sim.c). A
// tick is a millisecond, as in the badge's sdkconfig.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
typedef uint32_t TickType_t;
typedef int      BaseType_t;
typedef unsigned UBaseType_t;
#define pdTRUE            1
#define pdFALSE           0
#define pdPASS            1
#define portMAX_DELAY     0xffffffffu
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
void sim_lock(void);
void sim_unlock(void);
#define taskENTER_CRITICAL(mux) ((void)(mux), sim_lock())
#define taskEXIT_CRITICAL(mux)  ((void)(mux), sim_unlock())
#if !defined(__GLIBC__) || __GLIBC__ < 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ < 38)
size_t strlcpy(char* to, const char* from, size_t size);
#endif
