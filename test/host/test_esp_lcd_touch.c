/*
 * The device of a panel of esp_lcd_touch at the pace of its controller (dgx_di_esp_lcd_touch_reports), over a made-up
 * controller as the AXS15231B is: a report 60 times a second while a finger is down, an INT with each; a read gives
 * the point of a report not read yet, else none, as if the finger were up. Read every 10 ms, as a program does.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "dgx_di_esp_lcd_touch.h"

/* the clock, in microseconds; the controller: its last report, read or not; the finger */
static int64_t clock_us;
static int64_t next_report_us;
static bool    finger, unread, in_report;
static int     finger_x, report_x, ints;
static gpio_isr_t int_handler; /* the handler of the INT pin */
static void      *int_arg;

static esp_lcd_touch_t panel = {.config = {.x_max = 320, .y_max = 480, .int_gpio_num = GPIO_NUM_NC}};

int64_t esp_timer_get_time(void)
{
    return clock_us;
}

esp_err_t esp_lcd_touch_read_data(esp_lcd_touch_handle_t tp)
{
    (void)tp;
    in_report = unread && finger, unread = false;
    return ESP_OK;
}

esp_err_t esp_lcd_touch_get_data(esp_lcd_touch_handle_t tp, esp_lcd_touch_point_data_t *data, uint8_t *point_cnt, uint8_t max_point_cnt)
{
    (void)tp, (void)max_point_cnt;
    *point_cnt = in_report;
    if (in_report) data[0] = (esp_lcd_touch_point_data_t){.x = (uint16_t)report_x, .y = 240, .strength = 30};
    in_report = false;
    return ESP_OK;
}

esp_err_t gpio_install_isr_service(int flags)
{
    (void)flags;
    return ESP_ERR_INVALID_STATE; /* installed already, by the program */
}

esp_err_t gpio_isr_handler_add(gpio_num_t pin, gpio_isr_t handler, void *arg)
{
    if (pin != 3) return ESP_ERR_INVALID_ARG;
    int_handler = handler, int_arg = arg;
    return ESP_OK;
}

esp_err_t gpio_intr_enable(gpio_num_t pin)
{
    return pin == 3 ? ESP_OK : ESP_ERR_INVALID_ARG;
}

/* time goes on to us: the controller reports every 1/60 s while the finger is down, its INT with each */
static void go(int64_t us)
{
    while (next_report_us <= us) {
        clock_us = next_report_us;
        if (finger) {
            unread = true, report_x = finger_x;
            if (int_handler) ++ints, int_handler(int_arg);
        }
        next_report_us += 16667;
    }
    clock_us = us;
}

typedef struct {
    int empty_held; /* reads with no point while the finger was down, after its first point */
    int up_ms;      /* from the lift to the first read with no point */
    int stale_most; /* the most a point read was behind the finger, in pixels (the finger moves 1 a ms) */
} run_t;

/* the finger down for a second, moving, then up; read every 10 ms from 3 ms in */
static run_t run(dgx_di_esp_lcd_touch_t *t)
{
    run_t r = {0, -1, 0};
    bool  seen = false;
    for (int ms = 3; ms < 1400; ms += 10) {
        finger   = ms >= 100 && ms < 1100;
        finger_x = ms - 100;
        go((int64_t)ms * 1000);
        dgx_di_point_t p[2];
        const int      n = t->device.read(&t->device, p, 2);
        if (finger && n) seen = true;
        if (finger && seen && !n) ++r.empty_held;
        if (finger && n && finger_x - p[0].x > r.stale_most) r.stale_most = finger_x - p[0].x;
        if (!finger && ms >= 1100 && !n && r.up_ms < 0) r.up_ms = ms - 1100;
    }
    return r;
}

static void reset(void)
{
    clock_us = 0, next_report_us = 0, finger = unread = in_report = false, ints = 0;
    int_handler = NULL, int_arg = NULL;
}

int main(void)
{
    /* read at any time, as before: between two reports no point, as if the finger were up */
    {
        reset();
        dgx_di_esp_lcd_touch_t t;
        dgx_di_esp_lcd_touch_init(&t, &panel, 1, false);
        const run_t r = run(&t);
        printf("at any read: %d empty while down, up after %d ms, %d px behind at most\n", r.empty_held, r.up_ms, r.stale_most);
        CHECK(r.empty_held > 30);
    }
    /* 60 a second, no INT: read no sooner than 19 ms; never empty while down, up within 50 ms, a point a period old at most */
    {
        reset();
        dgx_di_esp_lcd_touch_t t;
        dgx_di_esp_lcd_touch_init(&t, &panel, 1, false);
        CHECK(dgx_di_esp_lcd_touch_reports(&t, 60) && !t.by_int && t.period_ms == 17);
        const run_t r = run(&t);
        printf("60 a second, no INT: %d empty while down, up after %d ms, %d px behind at most\n", r.empty_held, r.up_ms, r.stale_most);
        CHECK(r.empty_held == 0 && r.up_ms >= 0 && r.up_ms <= 50 && r.stale_most <= 40);
    }
    /* by its INT: read when a report is ready; never empty while down, up within 35 ms, fresher */
    {
        reset();
        panel.config.int_gpio_num = 3;
        dgx_di_esp_lcd_touch_t t;
        dgx_di_esp_lcd_touch_init(&t, &panel, 1, false);
        CHECK(dgx_di_esp_lcd_touch_reports(&t, 60) && t.by_int && int_arg == &t);
        const run_t r = run(&t);
        printf("60 a second, by INT: %d empty while down, up after %d ms, %d px behind at most, %d INTs\n", r.empty_held, r.up_ms, r.stale_most, ints);
        CHECK(r.empty_held == 0 && r.up_ms >= 0 && r.up_ms <= 35 && r.stale_most <= 30 && ints > 50);
        panel.config.int_gpio_num = GPIO_NUM_NC;
    }
    /* an INT with no report after it (one during a read of the last): the point kept, the next read tells */
    {
        reset();
        panel.config.int_gpio_num = 3;
        dgx_di_esp_lcd_touch_t t;
        dgx_di_esp_lcd_touch_init(&t, &panel, 1, false);
        CHECK(dgx_di_esp_lcd_touch_reports(&t, 60));
        dgx_di_point_t p[1];
        finger = true, finger_x = 50, go(20000);
        CHECK(t.device.read(&t.device, p, 1) == 1 && p[0].x == 50);
        int_handler(int_arg), clock_us = 22000; /* a spare INT, nothing unread */
        CHECK(t.device.read(&t.device, p, 1) == 1 && p[0].x == 50);
        finger_x = 60, go(34000); /* the next report */
        CHECK(t.device.read(&t.device, p, 1) == 1 && p[0].x == 60);
        panel.config.int_gpio_num = GPIO_NUM_NC;
    }
    /* an INT that never comes: read by the pace all the same */
    {
        reset();
        panel.config.int_gpio_num = 3;
        dgx_di_esp_lcd_touch_t t;
        dgx_di_esp_lcd_touch_init(&t, &panel, 1, false);
        CHECK(dgx_di_esp_lcd_touch_reports(&t, 60) && t.by_int);
        int_handler = NULL; /* its handler gone */
        const run_t r = run(&t);
        printf("by INT that never comes: %d empty while down, up after %d ms\n", r.empty_held, r.up_ms);
        CHECK(r.empty_held == 0 && r.up_ms >= 0 && r.up_ms <= 60);
        panel.config.int_gpio_num = GPIO_NUM_NC;
    }
    /* 0: as before, at any read */
    {
        reset();
        dgx_di_esp_lcd_touch_t t;
        dgx_di_esp_lcd_touch_init(&t, &panel, 1, false);
        CHECK(dgx_di_esp_lcd_touch_reports(&t, 0) && t.period_ms == 0 && !t.by_int);
    }
    CHECK_DONE();
}
