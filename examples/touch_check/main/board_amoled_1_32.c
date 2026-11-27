/*
 * The Waveshare ESP32-S3-Touch-AMOLED-1.32: an ESP32-S3, a round AMOLED of 466x466 under a CO5300 on QSPI (data 12..15,
 * clock 11, select 10, reset 8; DGX's dgx_co5300_init, 0.12.4 and later), no backlight; a CST820 on I2C (SDA 47, SCL
 * 48), its reset on GPIO7 and its interrupt on GPIO6, at 0x15, driven as a CST816S (espressif/esp_lcd_touch_cst816s).
 *
 * The glass is a circle of 1.32 inches, 33.5 mm across. The CST820 sees one finger, in the display's pixels; it lies
 * turned by 180 degrees under the glass: the calibration finds it (flags 3).
 */
#include "sdkconfig.h"

#if CONFIG_TOUCH_CHECK_BOARD_AMOLED_1_32

#include "board.h"
#include "bus/dgx_qspi_esp32.h"
#include "dgx_di_esp_lcd_touch.h"
#include "driver/i2c_master.h"
#include "drivers/co5300.h"
#include "esp_lcd_touch_cst816s.h"
#include "esp_log.h"

const char board_name[] = "Waveshare AMOLED 1.32\"";
const int  board_mm_w = 34, board_mm_h = 34; /* the circle's square: 33.5 mm */
const bool board_round = true;

/* no pad: a round glass of 33 mm has no room for one */
const dgx_di_pad_item_t *const board_pad       = NULL;
const int                      board_pad_count = -1;

/* measured by this check on one board of these, 2026-11-27, on the ring (dgx_di_calibrate_measure_round): 13.8 pixels off on average without it, 2.1 with it */
static const dgx_di_calibration_t calibration = {.version = 1, .size = sizeof(dgx_di_calibration_t), .x_min = 0, .x_max = 465, .y_min = 0, .y_max = 465, .width = 466, .height = 466, .flags = 3, .knots_x = 5, .knots_y = 5, .rounds = 3, .affine = {62216, -378, 131178, -1394, 62519, 445492}, .x = {{37, 30}, {85, 90}, {234, 233}, {376, 375}, {433, 435}}, .y = {{27, 30}, {88, 90}, {239, 233}, {371, 375}, {434, 435}}, .down_ms = 0, .up_ms = 30, .blink_ms = 0, .gap_ms = 0, .off_tenths = 138, .worst_tenths = 220, .left_tenths = 21, .left_worst_tenths = 50};
const dgx_di_calibration_t *const board_calibration = &calibration;

dgx_screen_t *board_display(void)
{
    dgx_bus_protocols_t *bus = dgx_qspi_init(SPI2_HOST, SPI_DMA_CH_AUTO, GPIO_NUM_12, GPIO_NUM_13, GPIO_NUM_14, GPIO_NUM_15, GPIO_NUM_11 /* sclk */,
                                             GPIO_NUM_10 /* cs */, 40 * 1000 * 1000, 0);
    return bus ? dgx_co5300_init(bus, GPIO_NUM_8, 16, DgxScreenRGB, DGX_CO5300_466X466) : NULL;
}

static dgx_di_esp_lcd_touch_t touch;

dgx_di_device_t *board_touch(void)
{
    const i2c_master_bus_config_t bus_config = {.i2c_port = I2C_NUM_0, .sda_io_num = GPIO_NUM_47, .scl_io_num = GPIO_NUM_48,
                                                .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true};
    i2c_master_bus_handle_t       i2c;
    if (i2c_new_master_bus(&bus_config, &i2c) != ESP_OK) return NULL;
    esp_lcd_panel_io_handle_t     io;
    esp_lcd_panel_io_i2c_config_t io_config = ESP_LCD_TOUCH_IO_I2C_CST816S_CONFIG();
    if (esp_lcd_new_panel_io_i2c(i2c, &io_config, &io) != ESP_OK) return NULL;
    const esp_lcd_touch_config_t config = {.x_max = 466, .y_max = 466, .rst_gpio_num = GPIO_NUM_7, .int_gpio_num = GPIO_NUM_6};
    esp_lcd_touch_handle_t       handle;
    if (esp_lcd_touch_new_i2c_cst816s(io, &config, &handle) != ESP_OK) {
        ESP_LOGE("board", "no CST820 at 0x%02X", ESP_LCD_TOUCH_IO_I2C_CST816S_ADDRESS);
        return NULL;
    }
    dgx_di_esp_lcd_touch_init(&touch, handle, 1, false);
    return &touch.device;
}

#endif
