/*
 * The measure of a calibration (dgx_di_calibrate.c) with a made-up finger on a made-up clock: what it takes for the
 * panel seeing a finger near the glass before a press, and what for a quick touch of the person at the board.
 */
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "dgx_di_calibrate.h"
#include "dgx_vscreen.h"
#include "esp_timer.h"
#include "freertos/task.h"

enum { W = 480, H = 272, E = H / 8, LIFTED = 500, HELD = 700 };

static uint32_t clock_ms;

int64_t esp_timer_get_time(void)
{
    return (int64_t)clock_ms * 1000;
}

void test_delay(uint32_t ms)
{
    clock_ms += ms;
}

/* before each press the panel shows the finger so long, then loses it so long, up to twice (0: no more) */
static struct {
    uint32_t seen, gone;
} before[2];

/* the finger at the targets one after another: lifted, what is before the press, held on the target */
static int finger(dgx_di_device_t *device, dgx_di_point_t *points, int max)
{
    static const int x[9] = {E, W - 1 - E, W - 1 - E, E, W / 2, W - 1 - E, W / 2, E, W / 2};
    static const int y[9] = {E, E, H - 1 - E, H - 1 - E, E, H / 2, H - 1 - E, H / 2, H / 2};
    const uint32_t   one = LIFTED + before[0].seen + before[0].gone + before[1].seen + before[1].gone + HELD;
    const uint32_t   target = clock_ms / one;
    uint32_t         t = clock_ms % one;
    if (target >= 9 || t < LIFTED) return 0;
    t -= LIFTED;
    bool sees = true;
    for (int i = 0; i < 2; ++i) {
        if (t < before[i].seen) break;
        t -= before[i].seen;
        if (t < before[i].gone) {
            sees = false;
            break;
        }
        t -= before[i].gone;
    }
    if (!sees) return 0;
    points[0] = (dgx_di_point_t){.x = (int16_t)x[target], .y = (int16_t)y[target], .id = DGX_DI_NO_ID};
    return 1;
}

static dgx_di_calibration_t measured(uint32_t seen0, uint32_t gone0, uint32_t seen1, uint32_t gone1)
{
    dgx_di_device_t      panel = {.read = finger, .fingers = 1, .x_max = W - 1, .y_max = H - 1};
    dgx_di_calibration_t c     = {0};
    dgx_screen_t        *s     = dgx_vscreen_init(W, H, 16, DgxScreenRGB);
    clock_ms       = 0;
    before[0].seen = seen0, before[0].gone = gone0, before[1].seen = seen1, before[1].gone = gone1;
    CHECK(dgx_di_calibrate_measure(&panel, s, 1, &c));
    CHECK(c.flags == 0 && c.worst_tenths == 0 && c.gap_ms == 0); /* every press taken on its target */
    dgx_screen_destroy(&s);
    return c;
}

int main(void)
{
    dgx_di_calibration_t c = measured(0, 0, 0, 0);
    CHECK(c.blink_ms == 0 && c.down_ms == 0);

    /* the finger seen near the glass, then the press: a blink; the longest of two */
    c = measured(20, 150, 0, 0);
    CHECK(c.blink_ms == 20 && c.down_ms == 30);
    c = measured(20, 50, 10, 200);
    CHECK(c.blink_ms == 20);

    /* landing: lost for a moment as it comes down */
    c = measured(60, 30, 0, 0);
    CHECK(c.blink_ms == 0 && c.down_ms == 0);

    /* a quick touch, too short for a press, and the target touched again: no blink, with what is before it or after */
    c = measured(60, 900, 0, 0);
    CHECK(c.blink_ms == 0 && c.down_ms == 0);
    c = measured(90, 560, 0, 0);
    CHECK(c.blink_ms == 0 && c.down_ms == 0);
    c = measured(20, 150, 70, 900);
    CHECK(c.blink_ms == 20);
    c = measured(70, 900, 20, 150);
    CHECK(c.blink_ms == 20);
    CHECK_DONE();
}
