/**
 * @file mock_config.hpp
 */
#pragma once

#if defined(ESP_PLATFORM)

#include <esp_log.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <freertos/timers.h>

#define MOCK_LOG_TAG "mock"
#define MOCK_DEBUG 1
#if MOCK_DEBUG
#define MOCK_LOGI(...) ESP_LOGI(MOCK_LOG_TAG, __VA_ARGS__)
#define MOCK_LOGW(...) ESP_LOGW(MOCK_LOG_TAG, __VA_ARGS__)
#define MOCK_LOGE(...) ESP_LOGE(MOCK_LOG_TAG, __VA_ARGS__)
#else
#define MOCK_LOGI(...)                                                         \
  do {                                                                         \
  } while (0)
#define MOCK_LOGW(...)                                                         \
  do {                                                                         \
  } while (0)
#define MOCK_LOGE(...)                                                         \
  do {                                                                         \
  } while (0)
#endif /* MOCK_DEBUG */

#endif /* ESP_PLATFORM */
