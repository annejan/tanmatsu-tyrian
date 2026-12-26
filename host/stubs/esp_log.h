// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdio.h>
#define ESP_LOG_NONE 0
#define ESP_LOG_ERROR 1
#define ESP_LOG_WARN 2
#define ESP_LOG_INFO 3
#define ESP_LOG_DEBUG 4
#define ESP_LOGE(tag, f, ...) printf("E %s: " f "\n", tag, ##__VA_ARGS__)
#define ESP_LOGW(tag, f, ...) printf("W %s: " f "\n", tag, ##__VA_ARGS__)
#define ESP_LOGI(tag, f, ...) ((void)(tag))
#define ESP_LOGD(tag, f, ...) ((void)(tag))
#define ESP_LOG_BUFFER_HEX(tag, data, size) ((void)(tag), (void)(data), (void)(size))
#define ESP_LOG_ENABLED(level) 0
#define esp_log_level_set(tag, level) ((void)0)
