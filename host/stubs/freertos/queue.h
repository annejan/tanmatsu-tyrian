// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
#pragma once
#include "freertos/FreeRTOS.h"
typedef struct sim_queue* QueueHandle_t;
QueueHandle_t xQueueCreate(unsigned length, unsigned item);
BaseType_t    xQueueSend(QueueHandle_t q, const void* item, TickType_t wait);
BaseType_t    xQueueReceive(QueueHandle_t q, void* item, TickType_t wait);
