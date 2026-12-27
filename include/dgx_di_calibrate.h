#pragma once

#include <stdbool.h>

#include "dgx_di.h"
#include "dgx_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The calibration of a board measured, once: not the program but a check the developer runs on the board (before the
 * program goes out, say), its result to paste into the program or keep (dgx_di.h: dgx_di_calibration_t). Nothing of
 * the program's is taken: the device is read as it is, its flags found, so it works on a board never seen.
 *
 * A target blinks on the display in turn — the corners, the middles of the edges, the middle — and a finger goes down
 * on it and stays a moment: a finger already down does not count, it has to come down on the target. From the second
 * round on, a thin dot where the panel sees a finger not yet pressed and a thick ring where the press is taken, by the
 * calibration of the rounds before; the log tells how far off. After each round of nine: how far off on average and
 * at worst, and the calibration of the rounds so far (each target where the median of its touches has it, of the last
 * 15 rounds: a touch beside the target does not move it), in words and as C to paste; then round again. Near the glass
 * a panel shows a finger before it is pressed, held it loses one now and then: the longest of each makes how it is
 * steadied. A touch too short for a press (under 100 ms), the target touched again half a second later or more, is
 * neither.
 *
 * Blocks, round after round: call it from the task that owns the display, nothing else drawing meanwhile; it takes some
 * 3 KB of that task's stack (the ESP32's main task has 3.5 by default: give it more) and 2 KB of the heap. rounds: so
 * many, then the calibration of them all into *calibration and true (false: no device or no memory); 0: rounds without
 * end, logged.
 */
bool dgx_di_calibrate_measure(dgx_di_device_t *device, dgx_screen_t *screen, int rounds, dgx_di_calibration_t *calibration);

/*
 * The same on a round display, whose corners are not glass: the eight targets on a ring round the middle of the circle
 * of the display's smaller side, near its rim, their crosses inside it: the middles of the edges straight out from the
 * middle, the corners on the diagonals (on 466x466 the ring's radius is 202: the middles of the edges at 30 and 435, the
 * corners at 90 and 375). Five places along each axis, all kept as its points. In the same order as
 * dgx_di_calibrate_measure, the ninth the middle.
 */
bool dgx_di_calibrate_measure_round(dgx_di_device_t *device, dgx_screen_t *screen, int rounds, dgx_di_calibration_t *calibration);

#ifdef __cplusplus
}
#endif
