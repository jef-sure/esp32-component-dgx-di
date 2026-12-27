/* vTaskDelay for the host: a wait of the test's clock (esp_timer.h). */
#pragma once

#include "freertos/FreeRTOS.h"

void test_delay(uint32_t ms);
#define vTaskDelay(ticks) test_delay((uint32_t)(ticks) * portTICK_PERIOD_MS)
