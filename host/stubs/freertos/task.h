// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
#pragma once
#include "freertos/FreeRTOS.h"
typedef struct sim_task* TaskHandle_t;
typedef enum { eSetValueWithOverwrite } eNotifyAction;
BaseType_t   xTaskCreatePinnedToCore(void (*code)(void*), const char* name, uint32_t stack, void* arg, unsigned priority,
                                     TaskHandle_t* handle, int core);
void         vTaskDelete(TaskHandle_t task);
void         vTaskDelay(TickType_t ticks);
TaskHandle_t xTaskGetCurrentTaskHandle(void);
BaseType_t   xTaskNotify(TaskHandle_t task, uint32_t value, eNotifyAction action);
uint32_t     ulTaskNotifyTake(BaseType_t clear, TickType_t wait);
