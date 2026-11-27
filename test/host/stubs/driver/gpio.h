/* The GPIO of ESP-IDF that dgx_di_esp_lcd_touch.h uses, for the host: the functions are the test's. */
#pragma once

#include "esp_err.h"

typedef int gpio_num_t;
#define GPIO_NUM_NC (-1)

typedef void (*gpio_isr_t)(void *arg);

esp_err_t gpio_install_isr_service(int flags);
esp_err_t gpio_isr_handler_add(gpio_num_t pin, gpio_isr_t handler, void *arg);
esp_err_t gpio_intr_enable(gpio_num_t pin);
