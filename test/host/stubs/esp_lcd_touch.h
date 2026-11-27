/* The part of ESP-IDF's esp_lcd_touch that dgx_di_esp_lcd_touch.h uses, for the host: the functions are the test's. */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"

typedef struct esp_lcd_touch_s esp_lcd_touch_t, *esp_lcd_touch_handle_t;

typedef struct {
    uint16_t x, y, strength;
    uint8_t  track_id;
} esp_lcd_touch_point_data_t;

typedef struct {
    uint16_t   x_max, y_max;
    gpio_num_t int_gpio_num;
} esp_lcd_touch_config_t;

struct esp_lcd_touch_s {
    esp_lcd_touch_config_t config;
};

esp_err_t esp_lcd_touch_read_data(esp_lcd_touch_handle_t tp);
esp_err_t esp_lcd_touch_get_data(esp_lcd_touch_handle_t tp, esp_lcd_touch_point_data_t *data, uint8_t *point_cnt, uint8_t max_point_cnt);
