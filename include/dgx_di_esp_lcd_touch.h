#pragma once

#include "dgx_di.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_lcd_touch.h"
#include "esp_timer.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * A touch panel with a driver of ESP-IDF's esp_lcd_touch (GT911, FT5x06, CST816, XPT2046 and the rest) as a device of
 * DGX-DI. All of it static inline: it is compiled only where it is included, so DGX-DI needs no esp_lcd_touch, the
 * program that includes this needs it and its panel's driver.
 *
 * The driver's own mirroring and swapping are better left off (its config's flags 0): the pointer does them, and a
 * calibration finds them. Its numbers of fingers (track_id) are taken when it gives any: give 0 for a driver that does
 * not (DGX-DI follows them by nearness then). Its strength is the size of a point.
 *
 * A controller that gives a new point only so many times a second, and none to a read in between, as if the finger
 * were up (the AXS15231B, 60 times): dgx_di_esp_lcd_touch_reports.
 */
typedef struct {
    dgx_di_device_t        device; /* what a pointer reads: dgx_di_pointer_init(&pointer, &touch.device, ...) */
    esp_lcd_touch_handle_t handle;
    bool                   numbered; /* the driver's track_id is a finger's own number */
    /* the pace of its controller (dgx_di_esp_lcd_touch_reports): */
    bool                   by_int;   /* read when its INT tells a point is ready */
    volatile bool          ready;    /* its INT since the last read of it */
    bool                   kept;     /* the points kept over an empty read, once */
    uint8_t                n;        /* so many points at the last read of it */
    uint16_t               period_ms; /* a new point so often; 0: at any read */
    uint32_t               asked_ms; /* when it was read last */
    dgx_di_point_t         last[DGX_DI_FINGERS];
} dgx_di_esp_lcd_touch_t;

/* the fingers its controller gives now: so many, at most max */
static inline int dgx_di_esp_lcd_touch_ask(dgx_di_esp_lcd_touch_t *t, dgx_di_point_t *points, int max)
{
    esp_lcd_touch_point_data_t data[DGX_DI_FINGERS];
    uint8_t                    n = 0;
    if (max > DGX_DI_FINGERS) max = DGX_DI_FINGERS;
    if (!t->handle || max <= 0 || esp_lcd_touch_read_data(t->handle) != ESP_OK || esp_lcd_touch_get_data(t->handle, data, &n, (uint8_t)max) != ESP_OK)
        return 0;
    for (int i = 0; i < n; ++i)
        points[i] = (dgx_di_point_t){.x = (int16_t)data[i].x, .y = (int16_t)data[i].y, .size = data[i].strength,
                                     .id = t->numbered ? (uint8_t)data[i].track_id : (uint8_t)DGX_DI_NO_ID};
    return n;
}

/*
 * the fingers on the panel now: so many, at most max (a dgx_di_read_fn). At the pace of its controller, when it has one:
 * it is read when its INT came, or after a period and a half without (up, which it may not tell; or its INT does not
 * come after all); without INT no sooner than a period and 2 ms after the last read. In between the points of the last
 * read; an empty read after points keeps them once (it may fall between two reports), but for one after a quiet INT:
 * the next read tells up.
 */
static inline int dgx_di_esp_lcd_touch_read(dgx_di_device_t *device, dgx_di_point_t *points, int max)
{
    dgx_di_esp_lcd_touch_t *t = (dgx_di_esp_lcd_touch_t *)device;
    if (!t->period_ms) return dgx_di_esp_lcd_touch_ask(t, points, max);
    if (max > DGX_DI_FINGERS) max = DGX_DI_FINGERS;
    const uint32_t now = (uint32_t)(esp_timer_get_time() / 1000), since = now - t->asked_ms;
    if (t->by_int ? t->ready || since >= t->period_ms * 3u / 2u : since >= t->period_ms + 2u) {
        dgx_di_point_t fresh[DGX_DI_FINGERS];
        const bool     quiet = t->by_int && !t->ready; /* no INT for a period and a half: an empty read is up */
        t->ready = false, t->asked_ms = now;
        const int n = dgx_di_esp_lcd_touch_ask(t, fresh, DGX_DI_FINGERS);
        if (!n && t->n && !t->kept && !quiet) {
            t->kept = true;
        } else {
            t->kept = false, t->n = (uint8_t)n;
            for (int i = 0; i < n; ++i) t->last[i] = fresh[i];
        }
    }
    const int n = t->n < max ? t->n : max;
    for (int i = 0; i < n; ++i) points[i] = t->last[i];
    return n;
}

/* its INT: a point is ready (in the interrupt of its pin; in IRAM, for a program whose ISR service is ESP_INTR_FLAG_IRAM) */
static inline IRAM_ATTR void dgx_di_esp_lcd_touch_int(void *touch)
{
    ((dgx_di_esp_lcd_touch_t *)touch)->ready = true;
}

/*
 * The panel of a driver made already (esp_lcd_touch_new_...): it sees so many fingers at once (its driver's most), its
 * coordinates 0..x_max-1 and 0..y_max-1 of its config; numbered: its track_id stays with a finger.
 */
static inline void dgx_di_esp_lcd_touch_init(dgx_di_esp_lcd_touch_t *t, esp_lcd_touch_handle_t handle, int fingers, bool numbered)
{
    t->handle = handle, t->numbered = numbered;
    t->by_int = false, t->ready = false, t->kept = false, t->n = 0, t->period_ms = 0, t->asked_ms = 0;
    t->device = (dgx_di_device_t){.read = dgx_di_esp_lcd_touch_read, .fingers = (uint8_t)(fingers > 0 ? fingers : 1), .x_min = 0,
                                  .x_max = (int16_t)(handle->config.x_max - 1), .y_min = 0, .y_max = (int16_t)(handle->config.y_max - 1)};
}

/*
 * Its controller gives a new point hz times a second and no faster, and a read between two gets none (the AXS15231B:
 * 60): the panel is read at that pace (dgx_di_esp_lcd_touch_read). When the config of its driver has an INT pin, read
 * when the INT tells a point is ready: the handler of that pin (gpio_isr_handler_add) is this one's then, any other the
 * program gave it goes; its edge is as its driver set it (the AXS15231B's: falling), none at all leaves the pace alone.
 * 0: at every read, as most controllers give their last point at any time. After dgx_di_esp_lcd_touch_init; false when
 * its INT could not be listened to (it is read by the pace alone then).
 */
static inline bool dgx_di_esp_lcd_touch_reports(dgx_di_esp_lcd_touch_t *t, int hz)
{
    t->period_ms = (uint16_t)(hz > 0 ? (1000 + hz - 1) / hz : 0), t->by_int = false, t->ready = false, t->kept = false, t->n = 0;
    if (!t->period_ms || !t->handle || t->handle->config.int_gpio_num == GPIO_NUM_NC) return true;
    const gpio_num_t pin = t->handle->config.int_gpio_num;
    const esp_err_t  service = gpio_install_isr_service(0); /* a program's own may be there already */
    t->by_int = (service == ESP_OK || service == ESP_ERR_INVALID_STATE) && gpio_isr_handler_add(pin, dgx_di_esp_lcd_touch_int, t) == ESP_OK &&
                gpio_intr_enable(pin) == ESP_OK;
    return t->by_int;
}

#ifdef __cplusplus
}
#endif
