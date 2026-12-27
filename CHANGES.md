# Changes

## 0.3.1 - 2026-12-27

No call of DGX-DI changes. Checked by the host tests, one of them new, the
measure of a calibration with a made-up finger and clock; by a program of
every part of DGX-DI built with ESP-IDF 5.5.5, 6.0.3 and 6.1 for the ESP32 and
the ESP32-P4, and with 5.5.5 and 6.1 for the linux target; by
examples/touch_check built with 5.5.5, 6.0.3 and 6.1 for the ESP32-S3, its
round board and the linux target with 6.1, and worked through by its script on
the computer; with DGX 0.13.3, all with no warning. Not run on a board.

Fixed:

- **Quick taps were lost on some boards.** A calibration could make the
  pointer wait 50 to 130 ms before a finger counted as down, and a quick tap is
  on the glass for 40 to 80 ms. `dgx_di_calibration_steady()` makes `down_ms`
  30 now if the panel showed a finger near the glass, and 0 if not, whatever
  `blink_ms` says. A program whose calibration is made with that call, as
  jef-sure/boards does, needs nothing else. A calibration pasted into a program
  keeps the `down_ms` it was printed with: write 30 there if it is more.
- **The measure of a calibration took a quick touch of a target for the panel
  seeing a finger near the glass**, and `blink_ms` came out at 60 to 100 ms. A
  touch too short for a press, with the target touched again half a second
  later or more, is told in the log as a quick touch and not counted.

## 0.3.0 - 2026-12-25

On DGX 0.13, the first with the names and forms DGX 1.0 will keep. DGX-DI
takes DGX from 0.13.0 to 1.0.x (`>=0.13,<=1.0` in its manifest), so DGX 1.0
needs no other DGX-DI. No call of DGX-DI changes. A program that stays on DGX
0.12 stays on DGX-DI 0.2. Checked by the host tests and the tests of both
editors in a browser; by a program of every part of DGX-DI built with ESP-IDF
5.5.5, 6.0.3 and 6.1 for the ESP32 and the ESP32-P4, with a component of its
own that names only DGX-DI and esp_lcd_touch and includes the adapter, and
with 5.5.5 and 6.1 for the linux target; by examples/touch_check built with
5.5.5, 6.0.3 and 6.1 for the ESP32-S3, its round board with 5.5.5 and 6.1,
and with 6.1 for the linux target; with DGX 0.13.0 of the registry, all with
no warning. Not run on a board.

A program's own calls of DGX may need a change: the page `changes-1.0-en.md`
in the docs of DGX lists them. The compiler does not find one kind of them,
the calls that return `esp_err_t` now and returned `bool` before, such as
`dgx_overlay_set()`.

New:

- **Labels of a keyboard with soft edges.** A font of 2 or 4 bits a pixel is
  drawn with its soft edges on every display. Before, a display behind a bus,
  which cannot be read, showed it as a font of one bit. In a layout `"bits"`
  of its `"font"`, 2 or 4, asks for such a font: the keyboard editor has a
  choice of the edges and shows them, and `dgx_di_keyboard_font()` has DGX
  make the font so. Labels in a font of one bit are drawn as before.
- **The letters a font has not are told.** Opening a keyboard names in the
  log, once, the letters of its labels that the font has not. Their keys
  stayed empty without a word, and still are drawn without them.
- **`make -C examples/touch_check check`** runs the program of
  examples/touch_check on the computer with nobody at it: the calibration,
  the gestures and the pad, played by a script and compared with what the
  program tells. It needs Python and what `make` there needs.

Fixed:

- **A keyboard in a font without the letter H**, one of digits alone for
  example, had its labels in the upper half of the keys. They are in the
  middle now.
- **The keyboard editor** opened a font that font2c of DGX 0.12.1 or later
  wrote as a font with no letters, without a word, and showed the labels of
  the keys empty. It reads such fonts now, and those of before, and refuses a
  file whose glyphs it cannot read.

## 0.2.2 - 2026-11-27

A touch controller that has a new point only so many times a second. Tried
on the Guition JC3248W535. Checked by the host tests, one of them over a
made-up controller that reports as the AXS15231B does; by a program of every
part of DGX-DI built with ESP-IDF 5.5.5, 6.0.3 and 6.1 for the ESP32 and the
ESP32-P4, with a component of its own that names only DGX-DI and
esp_lcd_touch and includes the adapter, and with 5.5.5 and 6.1 for the linux
target; by examples/touch_check built with 5.5.5, 6.0.3 and 6.1 for the
ESP32-S3, its round board with 5.5.5 and 6.1, and with 6.1 for the linux
target; with DGX 0.12.13 of the registry, all with no warning.

Changes a program may see:

- **`dgx_di_esp_lcd_touch_reports()`**: a controller that has a new point
  only so many times a second, and none for a read in between (the
  AXS15231B, 60 times), is read at that pace: when its INT pin says a point
  is ready, or without one no sooner than a period and 2 ms after the last
  read; in between the last points again. Before, read every 10 ms, such a
  panel showed a finger at three reads of five and a calibration never took
  a press. On the Guition JC3248W535 (its AXS15231B through
  `esp_lcd_axs15231b` 2.1.1~1, its INT on GPIO3), read by INT: a finger held
  seen at every read, every 10, 20 and 34 ms, while drawing too; the
  calibration took every press at once, 14.9 pixels off without it and 6.4
  in its third round. The header of the adapter now includes `driver/gpio.h`,
  `esp_attr.h` and `esp_timer.h`; DGX-DI requires `esp_driver_gpio` and
  `esp_timer` publicly, so a component that includes it builds.

## 0.2.1 - 2026-11-27

Round displays and small ones. Tried on the Waveshare
ESP32-S3-Touch-AMOLED-1.32, a round AMOLED of 466x466, 33.5 mm across, with a
CST820, by examples/touch_check on DGX 0.12.13: the panel lies turned by 180
degrees, 13.8 pixels off without the calibration and 2.1 with it; a trace of
the finger ran under it, at the rim too; 9 of 9 gestures (the panel sees one
finger). Checked by the host tests; by a program of every part of DGX-DI
built with ESP-IDF 5.5.5, 6.0.3 and 6.1 for the ESP32 and the ESP32-P4 and
with 5.5.5 and 6.1 for the linux target; by examples/touch_check built with
5.5.5, 6.0.3 and 6.1 for the ESP32-S3, its round board with 5.5.5 and 6.1,
and with 6.1 for the linux target; with DGX 0.12.13 of the registry, all with
no warning.

Changes a program may see:

- **`dgx_di_calibrate_measure_round()`**: the measure on a round display.
  The targets of `dgx_di_calibrate_measure()` stand 48 pixels in from the
  edges, and on a round display four of them are off the glass (on 466x466
  the corners are 261 pixels from the middle, the glass's radius 233). Here
  eight targets stand on a ring near the rim, the middles of the edges
  straight out from the middle and the corners on the diagonals, then the
  middle.
- **`DGX_DI_KNOTS` is 5**, so `dgx_di_calibration_t` is 16 bytes larger:
  the ring stands at five places along each axis, and a calibration keeps a
  point at each. `DGX_DI_CALIBRATION_VERSION` is still 1. A calibration
  pasted into a program (`.size = sizeof(dgx_di_calibration_t)`) is taken
  as before. One kept in NVS as a blob has the old size, and
  `dgx_di_pointer_calibrate()` refuses it: measure the board again.
- **Gestures on a small display.** Under `DGX_DI_SMALL_MM` (40 mm) across
  its smaller side, the band of an edge is 0.15 of that side and a swipe
  0.25 of it, not 9 and 15 mm, which would take most of a watch's glass:
  5.1 and 8.5 mm on 34 mm. From 40 mm on nothing changes.
  `dgx_di_touch_band_tenths()` and `dgx_di_touch_travel_tenths()` tell what
  they are on the display given.

Other:

- The measure warns when a round's calibration has no points along an axis.
  `dgx_di_calibration_make()` says when it keeps none: along an axis the
  targets stand at more than `DGX_DI_KNOTS` places of, or were not taken in
  their order along. Before, `knots_x = 0` in the code was the only sign.
  Five places along an axis were too many for 0.2.0, which kept up to
  three.
- examples/touch_check: the AMOLED-1.32 as a board of it, its calibration
  measured there. On a round display it measures on the ring, centres each
  line in the circle and keeps the text clear of the button in the middle;
  after a calibration a trace of the finger, told under it or beside it by
  two buttons; no pad where a board has no room for one. A swipe's arrow is
  as long as the swipe the display needs and 3 mm more (it was shorter than
  15 mm on a small glass). Its menuconfig can put each page in the log as a
  snapshot of DGX. It takes `jef-sure/dgx` ^0.12.4, the first with the
  CO5300.

## 0.2.0 - 2026-11-21

On DGX 0.12.0, whose fonts are constants and whose calls that DGX 1.0 takes
away warn: DGX-DI uses none of those, and its keyboard takes a font as a
constant. Checked by the host tests against DGX 0.12.0; by a program of
every part of DGX-DI built with ESP-IDF 5.5.5, 6.0.3 and 6.1 for the ESP32
and the ESP32-P4 and with 5.5.5 and 6.1 for the linux target, and run there;
by examples/touch_check built with 5.5.5, 6.0.3 and 6.1 for the ESP32-S3 and
with 6.1 for the linux target; with DGX 0.12.0 of the registry, all with no
warning. The keyboard, its labels and the pad are drawn the same, pixel for
pixel, as by 0.1.7 on DGX 0.11.5. Not run on a board.

Changes a program may see:

- **`jef-sure/dgx` ^0.12.0.**
- **`dgx_di_keyboard_open()` takes a `const dgx_font_t *`**, and
  `dgx_di_keyboard_t` keeps it so: give it `&dgx_font_keys`. A program that
  copies `kb.font` into a `dgx_font_t *` gets an error under ESP-IDF.
  `dgx_font_keys()`, as programs wrote it before, builds with a warning of
  DGX until DGX 1.0.

Other:

- **The names of DGX 0.12** in the sources, the example and the tests:
  `dgx_fill_circle()`, `dgx_fill_triangle()`, `dgx_draw_thick_line()`,
  `dgx_screen_batch_begin()` and `_end()`, the labels drawn and measured by
  `dgx_font_draw()` and `dgx_font_bounds()` with a `dgx_font_context_t`,
  `dgx_vscreen.h`. DGX-DI builds with no warning of a deprecated name.
- **The keyboard editor** reads a font of DGX as a constant, as font2c writes
  it since DGX 0.12, and as a function, as font2c wrote it before.
- **examples/touch_check** on DGX ^0.12.0, its font `&dgx_font_check`.
- **README:** `&dgx_font_keys`, `DGX_VSCREEN_SCALE()` in the recipe of the
  pad, `const` in the table of the keyboard, the version.
- **Host tests:** DGX's fonts taken as constants; the keyboard editor reads
  each of them the same in both forms.

## 0.1.7 - 2026-11-18

A mirror of the display: the keyboard and the pad drawn where the display
has them on another screen, a strip of a picture composed again for a
display that cannot be read. Still on DGX 0.11.0. Checked by the host tests
against DGX 0.11.0 and 0.11.5, and by a program of every part of DGX-DI, the
mirror too, built with ESP-IDF 5.5.5, 6.0.3 and 6.1 for the ESP32 and the
ESP32-P4 and with 5.5.5 and 6.1 for the linux target, and run there, with
DGX 0.11.5 of the registry, all with no warning. Not run on a board.

- **`dgx_di_keyboard_draw_to(kb, scr, ox, oy)`:** the keyboard as the display
  has it now, its page, its shift and the keys held pressed, drawn on another
  screen of 16 bits, the display's pixel (ox, oy) at its (0, 0), cut by it.
  Only the rows of the band and the keys that meet the screen are drawn.
  Nothing of the keyboard changes: it may be called between two takes.
- **`dgx_di_pad_draw_to(pad, scr, ox, oy)`:** the pad as the display shows it
  now, mixed over what the screen holds by the alpha it was shown with, in
  the 32 steps DGX mixes the layer in: the same pixels as the display's.
  `dgx_di_pad_t` keeps that alpha in a new member at its end, `alpha`.
- **README:** a recipe, "A mirror of the display"; the version it tells is
  this one again (it said 0.1.2).
- **Host tests:** the keyboard drawn in strips of 8 rows and in tiles the same
  as drawn whole and as the display, pixel for pixel, its labels in a font of
  DGX, with shift, on both pages, a key held; the pad mixed into strips the
  same as the display shows it through its layer, of every ready layout, of
  several alphas, an item held. They build again with DGX 0.11.1 and later,
  whose screen's header takes the stubs of ESP-IDF.

## 0.1.6 - 2026-11-14

On DGX 0.11.0, to stay in step with it. DGX-DI calls none of what 0.11
changed, the constructors of the displays with a backlight and reading a
display back through its window, and its code is the same. Checked by the
host tests against DGX 0.11.0; by a program of every part of DGX-DI built
with ESP-IDF 5.5.5, 6.0.3 and 6.1 for the ESP32 and the ESP32-P4 and with
5.5.5 and 6.1 for the linux target, and run there; and by
examples/touch_check built with make, with ESP-IDF 6.1 for the linux target
and with 5.5.5 and 6.1 for the ESP32-S3, all with no warning, the ESP-IDF
builds with DGX 0.11.0 of the registry. Not run on a board.

- **`jef-sure/dgx` ^0.11.0**, and examples/touch_check with it.
- **The package** is what its manifest lists and nothing else, as DGX's is
  (`exclude: "**/*"`, then `include`): a new file in the directory, an
  editor's index say, stays out. `.gitignore` is no longer in it.

## 0.1.5 - 2026-11-06

On the computer, in the window of DGX, both ways DGX builds there: with make
and for the linux target of ESP-IDF. On DGX 0.10.10, whose window gives its
mouse. Checked by the host tests against DGX 0.10.10, and examples/touch_check
built with make and by ESP-IDF 6.1 for the linux target and the ESP32-S3,
with DGX 0.10.10 of the registry; on the computer it opened its menu, the
same picture by both builds. Tried by a hand with the mouse: the calibration
found flags 0, 1.2 px off without it and 0.7 with it (the hand's aim);
gestures 9 of 9, the pad 7 of 7, those of more fingers left out.

- **`dgx_di_host.h`:** the mouse over a window of DGX (`dgx_host_screen_init()`)
  as a device of one finger, `dgx_di_host_touch_init()`. Its points are pixels
  of the glass upright, as a panel under it gives them: the pointer lies by
  flags 0, needs no calibration and turns them with the screen. Static inline,
  for a program built for the computer only.
- **`host/dgx_di_host.mk`:** DGX-DI's sources for a make build, beside DGX's
  `host/dgx_host.mk`, by groups; the measure of a board in a group of the
  window.
- **The linux target of ESP-IDF:** DGX-DI builds there, all but the GSL3680
  and its I2C.
- **DGX 0.10.10** (`jef-sure/dgx` ^0.10.10): the mouse of its window.
- **examples/touch_check:** a board of the computer, `board_computer.c`: a
  window with the JC4827W543's glass and pad, the mouse the finger; built by
  its Makefile with make, or by ESP-IDF for the linux target. A gesture or a
  task of the pad for more fingers than the panel sees is left out and said
  so (the mouse and an XPT2046 see one). The font of its text has the letters
  of the boards' names too: the J of the JC4827W543 was missing. Its font
  need is a needs file, `main/fonts.needs`, read by both builds.
- **Host tests:** `test_host_touch`, where SDL2 is: the mouse on a window of
  DGX as a finger of the display, the glass straight and turned as the CYD is
  held, the screen turned by DGX.

## 0.1.4 - 2026-10-30

A pointer a header can name, a crash fixed, an option of a tool gone, the numbers of the 4.3-inch
board as they are on DGX 0.10. Still on DGX 0.10. Checked by the host tests against DGX 0.10.1 and
by ESP-IDF 5.5.5, 6.0.3 and 6.1 builds for the ESP32 and the ESP32-P4 with DGX 0.10.1 of the
registry and a keyboard font made at the build.

- **`dgx_di_pointer_t`** has a struct tag, `struct dgx_di_pointer`: a header can name it without
  including `dgx_di.h`.
- **`dgx_di_pointer_read()`** no longer crashes on a pointer made with no screen: it reads nothing.
- **`tools/keyboard_blob.py --letters`** is gone: it served a font made by hand with `font2c -f`,
  which leaves out a letter the face lacks and says nothing. `dgx_di_keyboard_font()` writes the
  letters, and a letter the font lacks stops the build.
- **examples/touch_check:** the measure of a board's panel and the try of
  its gestures and pad, on the board, every step told and drawn on its
  display, the results there and in the log; a board is a file of it and a
  choice in its menuconfig. Its first board, the Guition JC4827W543 (4.3",
  ESP32-S3, GT911), was tried by it on DGX 0.8: gestures 11 of 11, its own
  smaller pad 9 of 9 (the classic does not fit 95 x 54 mm). Its calibration
  is one measured on DGX 0.10, flags 0, 4.4 px off without it and 2.4 with
  it; the numbers of 2026-10-23 belonged to DGX 0.8, where MADCTL did not
  reach the panel. Built on DGX 0.10.1, not yet run on it. Not in the package.
- **README:** the JC4827W543 among the boards it was tried on, lying as it
  does on DGX 0.10.

## 0.1.3 - 2026-10-30

On DGX 0.10; the code of DGX-DI is as it was. Checked by the host tests
against DGX 0.10.1 and by ESP-IDF 5.5.5, 6.0.3 and 6.1 builds for the ESP32
and the ESP32-P4 with DGX 0.10.1 of the registry and a keyboard font made at
the build.

- **DGX 0.10** (`jef-sure/dgx` ^0.10.1, 0.8 no more). DGX-DI used none of
  what 0.9 and 0.10 changed. 0.10.1 is asked for because 0.10.0 is not in the
  registry.
- **README:** the pad needs DGX's virtual screen, `CONFIG_DGX_ENABLE_VSCREEN=y`
  (off in DGX unless asked for); without it a program does not link.

## 0.1.2 - 2026-10-22

On DGX 0.8: a keyboard's font made by DGX at the build, of the layout's face
and size with the letters of its labels, and the keyboard editor drawing the
labels in that font. Checked by the host tests against DGX 0.8.0 and by
ESP-IDF 5.5.5, 6.0.3 and 6.1 builds for the ESP32 and the ESP32-P4 with DGX
0.8.0 of the registry and a keyboard font made at the build.

- **DGX 0.8** (`jef-sure/dgx` ^0.8.0, 0.7 no more). DGX-DI used none of
  what 0.8 took away (Arial and Verdana, for their licenses): only its host
  test of the editor's labels drew in them, and it draws in their free
  successors, `LiberationSansRegular12()` and `DejaVuSansBook32()`, the
  capital of the first still of an odd height. The host tests take DGX's
  sources and stubs of ESP-IDF from DGX's own `host/dgx_host.mk`, so the
  list follows DGX.
- **The keyboard editor draws the labels in the font chosen:** the
  browser's own, a font of the computer (Chrome and Edge list them), a font
  file (TTF, OTF), or a font of DGX (the C of font2c, the JSON of DGX-GE's
  `dgx_ge_font.py`), drawn pixel for pixel where DGX-DI draws it (compared
  with DGX's own drawing, glyph and label). A key whose letters the font has
  not is marked and told among the problems. The font is saved with the
  layout (`"font"`: a face by its PostScript name at a size in millimetres,
  or a font of DGX by its name). The blob is the same as before.
- **Undo in the keyboard editor** on any layout of the computer's keyboard
  (Ctrl+Я is Ctrl+Z on ЙЦУКЕН, which typed nothing) and from a list; its
  steps live while the tab does, through a reload.
- **`dgx_di_keyboard_font(<name> <layout.json> [FILE <font.c>])`** for a
  program's CMakeLists (DGX-DI's `project_include.cmake`): the font of a
  layout's labels asked of DGX's font needs, its face and size as the
  editor saved them, the letters of its labels in a file of the build,
  written only when they change; DGX need not know the layout. The program
  gives the keyboard `dgx_font_<name>()`.
- `tools/keyboard_blob.py --letters OUT layout.json` writes the letters of
  the labels past ASCII, for a font made by hand with `font2c -f OUT`.
- On the 7-inch board the keyboard of the Russian template typed all its
  tasks in a font DGX 0.7.2 made of the layout at the build; on DGX 0.8 it
  is built, not yet tried on a board.

## 0.1.1 - 2026-10-21

On DGX 0.7, which has its sources grouped by topic and mixes the overlay
layer into every transfer of a screen, the turned ones too. DGX-DI uses none
of what 0.7 took away (the oriented functions of a virtual screen, the
pixels of an area one by one, dgx_bw_page_screen.h).

- **DGX 0.7** (`jef-sure/dgx` ^0.7.0, 0.6 no more). The host tests build
  DGX's sources where the checkout given has them, 0.7 or 0.6, and pass
  against DGX 0.7.3 and 0.6.6; the board programs build with ESP-IDF 5.5.5,
  6.0.3 and 6.1 for the CYD and the 7- and 10-inch boards (with DGX 0.7.0).
- **Quick taps of two keys both typed.** A finger lost a moment is held
  down for `up_ms`, and it took any point meanwhile: a tap of another key
  less than `up_ms` after the last went up moved the last finger there, with
  no press (a GSL3680 calibrated at 110 ms lost the second digit of "02"
  typed quickly; a GT911 giving the new finger the number 0 again, the
  same). Now a finger lost takes only a point within an eighth of the
  display's smaller side of its last place; one farther is a new finger,
  pressed where it lands, with the device's number or with none.
- The GSL3680 read: a count of more than ten fingers (a read as the chip
  resets, `0xff` throughout) is not taken for points.
- `dgx_di_pad_hide()` (and `dgx_di_pad_free()`) leaves another layer laid
  over the display.
- `tools/gsl_firmware.py`, `tools/pad_blob.py` and `tools/keyboard_blob.py`
  refuse an array not closed, a word past 32 bits, an item, shape, page, row
  or key that is not an object, with what is wrong instead of a traceback; a
  color missing from the keyboard's theme is named.
- The package of the registry leaves the host tests out; they are in the
  repository.
- **README:** installed from the registry, DGX-DI and DGX both go into
  `managed_components/`, and that is all. Only a checkout of DGX of one's
  own, in place of the registry's, must sit in a directory named
  `jef-sure__dgx`, in `components/` or where an `override_path` points: ESP-IDF
  names a local component after its directory.

## 0.1.0 - 2026-10-21

- **The pad editor made friendlier.** New shows each template drawn on the
  display chosen; the looks (Default, Flat, Glass, Outline, Neon) are shown
  as they draw a cross and a button, for every item and for one; a button's
  bit is a chip, the edge or the middle an item's place is measured from a
  grid of nine, its color a swatch; items are copied, nudged by the arrow
  keys, ordered, taken away by Delete, their names in words (Button A, Cross,
  Left stick). An item's pictures open in place of the display, large, each
  state a tab with the item drawn in it, and beside them the item in the
  pixels of the display, as DGX-DI will draw it; a line under the display
  says what the mouse does now. Try lights the buttons held and shows the
  sticks' knobs and axes on the right. For the program gives the blob
  `dgx_di_pad_open()` takes straight from the browser (a `.pad` file, a C
  file, or the C array in the clipboard), the same bytes as
  `tools/pad_blob.py` makes, and refuses a layout the program would refuse,
  with what is wrong. A help (`?`) tells how the editor is used; a grid of
  centimetres lies over the display. Undo and Redo are named at the top and
  offered under the display after an item is taken away, work on any layout
  of the keyboard (Ctrl+Я is Ctrl+Z) and from any control but a field of
  text, and their steps live through a reload of the tab; Revert takes every
  change back at once, to the layout as it was opened, begun of a template
  or last saved.

## 0.0.2 - 2026-10-20

On DGX 0.6.6, as 0.0.1.

- **A keyboard on the display** (`dgx_di_keyboard.h`). Opaque keys in a
  band of the display, sized in millimetres, at the bottom in the middle or
  at the top when the band would cover the program's field; drawn straight
  on the display in batches of DGX, a key pressed drawn so. What the fingers
  type comes out as code points, as from a keyboard of wires: characters,
  U+0008 erase, U+000A done, U+001B cancel. A key types when let go inside
  it, however long held, nothing when the finger is led out; fingers type
  over one another; erase held types again and again; shift for one
  character; pages. A finger on the band is the keyboard's, never the
  program's first nor one of its rectangles. No layer, no PSRAM: 764 bytes
  and the layout where it lies.
- **Its layouts are data:** JSON, made in the keyboard editor
  (`tools/keyboard-editor`, in the browser: a display chosen by its pixels
  and millimetres, the layout drawn on it as DGX-DI draws it, its keys, rows,
  pages, sizes and colors edited, typing tried), and a blob of it made by
  `tools/keyboard_blob.py`, a file to embed or a C array, which the keyboard
  opens and checks. The ready ones: `dgx_di_keyboard_digits` (a code) and
  `dgx_di_keyboard_latin` (letters with shift, digits and signs).
- **A pad of a layout made in an editor** (`dgx_di_pad_open`). Its items
  and how each looks are JSON, made in the pad editor (`tools/pad-editor`,
  in the browser: a display chosen by its pixels and millimetres, a game
  made up under the pad, the layer mixed over it as DGX mixes it; items
  dragged and resized, their kinds, buttons, places and colors; themes;
  pictures drawn of shapes; fingers tried), and a blob of it made by
  `tools/pad_blob.py`. Each item may have pictures of its own — a button's
  normal and pressed, a cross's normal and an arm held each way, a stick's
  well, knob and knob held — of circles, rings, rectangles with round
  corners, convex polygons and lines drawn by hand, in tenths of a
  millimetre, drawn by DGX in the pixels of the display it is opened on; a
  shape's color its own, or the item's, lighter or darker. The layer's
  colors are those the layout uses. Ready layouts as blobs: classic, flat,
  twin. `dgx_di_pad_init` and `dgx_di_pad_classic` stay as they were.
- **The editors begin of templates** (New): the pad editor of the pads of
  the usual games (retro, super, arcade, shooter, platformer, racing, mini
  for 2.8"), the keyboard editor of a phone's number, a number, hexadecimal,
  Russian and German, besides DGX-DI's own layouts.
- **A cross drawn as the flat skin of Delta draws one:** a plus with a
  light rim, as the buttons have, round corners, a chevron on each arm and a
  ring round its middle, where a finger holds no way; an arm held lighter,
  its chevron white. The editor's themes have the chevrons too.
- **A cross shows its diagonals:** it lies on a round plate, darker, all of
  which a finger takes, with a bracket in each corner between two arms,
  white while that diagonal is held (none on a cross of four ways). The
  corners of a cross drawn as a plus were empty, and a finger there, which
  holds both ways, did not look like it would (the 7-inch board's first try
  told so). In pictures of their own, a cross has a corner held of each
  diagonal besides its arms held.
- **A button of a way has its chevron:** LEFT, RIGHT, UP and DOWN drawn by
  default, and in the editor's themes, with a chevron as a cross's, as START,
  BACK and HOME have their signs.
- **A finger is up after 30 ms without it at least, not 60** (a
  calibration's steadying): two quick taps of a key on the 7-inch board
  lifted for 40 ms between them and were one. A panel that loses a finger
  held for longer has that from its calibration anyway.
- **A device's numbers of fingers are not taken blindly.** A read with a
  number twice is torn and not taken; a point of one finger's number lying
  on another finger, far from its own, is that finger's echo. The GT911 of
  the 7-inch JC1060P470 tears a read so when one of two fingers goes up: the
  finger going up seemed to leave from under the other, and a key held while
  another was typed was not typed.

## 0.0.1 - 2026-10-19

The first version. It stands on DGX 0.6.6.

- **A device and a pointer** (`dgx_di.h`). A device is a touch panel's
  driver: the fingers on it, with the numbers the panel keeps for them, and
  the range of its coordinates. A pointer makes them fingers of the display:
  mirrored and swapped as the panel lies under the display, scaled to its
  pixels, corrected by the board's calibration, and turned as the screen of
  DGX is turned now, so the fingers turn with the display. Up to 10 fingers,
  followed by the panel's numbers or, for a panel that keeps none, by
  nearness; down and up steadied for each finger in milliseconds; the point
  of a press where the panel first saw the finger; the first finger, for a
  program of one pointer.
- **A calibration measured once on the board** (`dgx_di_calibrate.h`).
  Targets blink on the display in the corners, at the middles of the edges
  and in the middle, a finger goes down on each, round after round. It finds
  how the panel lies by itself, corrects a skew by an affine of least squares
  and what bends by points along each axis, takes each target at the median
  of its touches, and tells from how the panel blinks how to steady it (up
  after 60 ms at least). After each round it logs the result in words and as
  C to paste into the program; a flat struct, it may be kept in NVS as well.
- **The gestures of a touch, in millimetres.** Pressed and released; a swipe
  from an edge (down within 9 mm of it, then 15 mm away), a plain swipe
  (15 mm), a long press (500 ms within 3 mm, not at an edge). One gesture a
  touch, told once, as on a phone. The touch takes points from anything: the
  first finger, a mouse, a script.
- **Rectangles for buttons the program draws.** A finger belongs to the one
  it went down in until it goes up: held, inside, pressed, released, clicked
  (let go inside, no long press before), a long press. Several fingers at
  once. No layer, no PSRAM: a resistive panel of one finger does as well.
- **A game pad on the display** (`dgx_di_pad.h`). A cross, buttons and
  sticks given in millimetres from an edge or the middle of the display,
  drawn translucent over a game in a layer of DGX; the buttons and axes of
  DGX-GE out of it, one for one. A finger that goes down on it is the pad's
  until it goes up, never the program's first finger nor a rectangle's. A
  button is held within one and a half of its radius, a cross gives what is
  drawn under the finger (an arm its way, a corner between two arms both), a
  stick its whole travel at its rim, its middle fixed or where the finger went
  down. An item pressed is drawn lighter, and its place is marked for the
  owner of the display to send again. The classic layout is ready:
  `dgx_di_pad_classic`.
- **A driver of the Silead GSL3680** (`dgx_di_gsl3680.h`) for all its 10
  fingers, its firmware and the range of its coordinates given as data, and
  `tools/gsl_firmware.py`, which makes that data from a vendor's C array.
- **Any panel of ESP-IDF's `esp_lcd_touch`** as a device
  (`dgx_di_esp_lcd_touch.h`, all `static inline`: DGX-DI does not depend on
  `esp_lcd_touch`).
- **Tests on the host**, with the sanitizers: the pointer, the making of a
  calibration, the gestures, the rectangles, and the pad with DGX built for
  the host.

Tried on the 10.1-inch Guition JC8012P4A1C (GSL3680), the 7-inch Guition
JC1060P470 (GT911) and the CYD (XPT2046): each calibrated, the gestures 11 of
11 on the two Guition boards and 9 of 9 on the CYD, the pad 9 of 9 on both
Guition boards. Built with ESP-IDF 5.5.5, 6.0.3 and 6.1.
