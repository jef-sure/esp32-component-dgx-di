# Host tests of DGX-DI, the part that is plain C (the glue of a pointer, the gestures of a touch).
# Run: make -C test/host
#
# The headers of DGX (a screen: its size and orientation) are taken from the managed component of the project DGX-DI
# sits in, else from a checkout next to DGX-DI's (../esp32-component-dgx); DGX=<path> takes another copy.
ROOT   := ../..
DGX    ?= $(firstword $(wildcard $(ROOT)/../../managed_components/jef-sure__dgx) $(ROOT)/../esp32-component-dgx)
CC     ?= gcc
CFLAGS ?= -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
CFLAGS += -std=gnu11 -Wall -Wextra -Wno-unused-parameter -I$(ROOT)/include -I$(DGX)/include
# the stubs of ESP-IDF for the host, as DGX gives them: its screen's header takes esp_err.h (0.11.1)
CFLAGS += -I$(DGX)/host/stubs
BUILD  := build

# with Python, the ready layouts of the keyboard made again of their JSON and compared; with Node, the geometry of the
# keyboard's editor compared with the C's
TOOLS := $(if $(shell command -v python3),check-layouts check-pad-layouts) $(if $(shell command -v node),check-keyboard-js check-pad-js) \
	$(if $(and $(shell command -v python3),$(shell command -v node)),check-templates) \
	$(if $(and $(shell command -v python3),$(shell command -v node),$(shell command -v cmake)),check-keyboard-font)

# with SDL2 and a DGX whose window gives its mouse (dgx_host_input.h), the touch of a window of DGX on the computer
HOST_TOUCH := $(if $(and $(shell command -v sdl2-config),$(shell grep -l dgx_host_screen_fingers $(DGX)/host/window/dgx_host_input.h 2>/dev/null)),run-test_host_touch)

all: run-test_pointer run-test_touch run-test_calibration run-test_calibrate run-test_rects run-test_pad run-test_keyboard run-test_esp_lcd_touch $(HOST_TOUCH) $(TOOLS)

run-%: $(BUILD)/%
	./$<

$(BUILD)/test_pointer: test_pointer.c check.h $(ROOT)/src/dgx_di_pointer.c $(ROOT)/include/dgx_di.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ test_pointer.c $(ROOT)/src/dgx_di_pointer.c

$(BUILD)/test_calibration: test_calibration.c check.h $(ROOT)/src/dgx_di_calibration.c $(ROOT)/src/dgx_di_pointer.c $(ROOT)/include/dgx_di.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ test_calibration.c $(ROOT)/src/dgx_di_calibration.c $(ROOT)/src/dgx_di_pointer.c -lm

# the device of esp_lcd_touch over a made-up controller: esp_lcd_touch.h, esp_timer.h, esp_attr.h and driver/gpio.h of stubs/ (before
# DGX's), the test's functions
$(BUILD)/test_esp_lcd_touch: test_esp_lcd_touch.c check.h stubs/esp_lcd_touch.h stubs/esp_timer.h stubs/esp_attr.h stubs/driver/gpio.h $(ROOT)/include/dgx_di_esp_lcd_touch.h $(ROOT)/include/dgx_di.h
	mkdir -p $(BUILD)
	$(CC) -Istubs $(CFLAGS) -o $@ test_esp_lcd_touch.c

$(BUILD)/test_touch: test_touch.c check.h $(ROOT)/src/dgx_di_touch.c $(ROOT)/include/dgx_di.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ test_touch.c $(ROOT)/src/dgx_di_touch.c

$(BUILD)/test_rects: test_rects.c check.h $(ROOT)/src/dgx_di_rects.c $(ROOT)/src/dgx_di_pointer.c $(ROOT)/include/dgx_di.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ test_rects.c $(ROOT)/src/dgx_di_rects.c $(ROOT)/src/dgx_di_pointer.c

# the pad draws with DGX: its sources and the stubs of ESP-IDF for the host, as DGX gives them (0.8: host/dgx_host.mk)
include $(DGX)/host/dgx_host.mk
DGX_SRCS  := $(DGX_HOST_SRCS_SCREEN) $(DGX_HOST_SRCS_DRAW) $(DGX_HOST_SRCS_VSCREEN) $(DGX_HOST_SRCS_TEXT) $(DGX_HOST_SRCS_MORPH) $(DGX_HOST_SRCS_FB)
DGX_FLAGS := $(DGX_HOST_CPPFLAGS) -I$(DGX)/src -Wno-format -Wno-sign-compare

$(BUILD)/test_pad: test_pad.c check.h $(ROOT)/src/dgx_di_pad.c $(ROOT)/src/dgx_di_pad_layouts.c $(ROOT)/src/dgx_di_pointer.c $(ROOT)/include/dgx_di.h $(ROOT)/include/dgx_di_pad.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(DGX_FLAGS) -o $@ test_pad.c $(ROOT)/src/dgx_di_pad.c $(ROOT)/src/dgx_di_pad_layouts.c $(ROOT)/src/dgx_di_pointer.c $(DGX_SRCS) -lm

# the window of DGX in place of a display, the mouse over it the finger: SDL's own events, no window opened
$(BUILD)/test_host_touch: test_host_touch.c check.h $(ROOT)/src/dgx_di_pointer.c $(ROOT)/include/dgx_di.h $(ROOT)/include/dgx_di_host.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(DGX_FLAGS) $(DGX_HOST_WINDOW_CPPFLAGS) -o $@ test_host_touch.c $(ROOT)/src/dgx_di_pointer.c $(DGX_SRCS) \
		$(DGX_HOST_WINDOW_SRCS) -lm $(DGX_HOST_WINDOW_LDLIBS)

KEYBOARD := $(ROOT)/src/dgx_di_keyboard.c $(ROOT)/src/dgx_di_keyboard_layouts.c $(ROOT)/src/dgx_di_rects.c $(ROOT)/src/dgx_di_pointer.c

# fonts of soft edges, 4 and 2 bits a pixel, made by font2c of DGX (font2c -n LabelsSoft4 -b 4 -f <letters> DejaVuSans.ttf 24)
SOFT_FONTS := fonts/LabelsSoft4.c fonts/DigitsSoft2.c

# the measure of a calibration, its finger and its clock made up: esp_timer.h and freertos/task.h of stubs/ (before DGX's)
$(BUILD)/test_calibrate: test_calibrate.c check.h stubs/esp_timer.h stubs/freertos/task.h $(ROOT)/src/dgx_di_calibrate.c $(ROOT)/src/dgx_di_calibration.c $(ROOT)/src/dgx_di_pointer.c $(ROOT)/include/dgx_di.h $(ROOT)/include/dgx_di_calibrate.h
	mkdir -p $(BUILD)
	$(CC) -Istubs $(CFLAGS) $(DGX_FLAGS) -o $@ test_calibrate.c $(ROOT)/src/dgx_di_calibrate.c $(ROOT)/src/dgx_di_calibration.c $(ROOT)/src/dgx_di_pointer.c $(DGX_SRCS) -lm

# its mirror drawn with labels in one of DGX's fonts
$(BUILD)/test_keyboard: test_keyboard.c check.h $(KEYBOARD) $(SOFT_FONTS) $(ROOT)/include/dgx_di.h $(ROOT)/include/dgx_di_keyboard.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(DGX_FLAGS) -o $@ test_keyboard.c $(KEYBOARD) $(SOFT_FONTS) $(DGX)/src/fonts/DejaVuSansBook32.c $(DGX_SRCS) -lm

# includes the keyboard's source (its lay() of each page): the rest of it only
$(BUILD)/keyboard_dump: keyboard_dump.c $(KEYBOARD) $(ROOT)/include/dgx_di_keyboard.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(DGX_FLAGS) -o $@ keyboard_dump.c $(filter-out %/dgx_di_keyboard.c,$(KEYBOARD)) $(DGX_SRCS) -lm

check-layouts:
	mkdir -p $(BUILD)
	python3 $(ROOT)/tools/keyboard_blob.py --builtin $(BUILD)/dgx_di_keyboard_layouts.c $(ROOT)/tools/keyboard-editor/examples/*.json
	cmp $(BUILD)/dgx_di_keyboard_layouts.c $(ROOT)/src/dgx_di_keyboard_layouts.c && echo "the ready layouts: as their JSON makes them"

# text drawn by DGX in some of its own fonts, and the Latin keyboard's labels in one: the editor's labels compared
DGX_FONTS := $(addprefix $(DGX)/src/fonts/, LiberationSansRegular12.c TerminusTTFMedium12.c DejaVuSansBook32.c)
$(BUILD)/font_dump: font_dump.c $(KEYBOARD) $(SOFT_FONTS) $(ROOT)/include/dgx_di_keyboard.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(DGX_FLAGS) -o $@ font_dump.c $(KEYBOARD) $(SOFT_FONTS) $(DGX_FONTS) $(DGX_SRCS) -lm

check-keyboard-js: $(BUILD)/keyboard_dump $(BUILD)/font_dump
	./$(BUILD)/keyboard_dump > $(BUILD)/keyboard-geometry.json
	./$(BUILD)/font_dump > $(BUILD)/font-dump.json
	mkdir -p $(BUILD)/keyboard-templates
	node $(ROOT)/tools/keyboard-editor/test.js $(BUILD)/keyboard-geometry.json $(BUILD)/keyboard-templates $(BUILD)/font-dump.json $(DGX)/src/fonts fonts

check-pad-layouts:
	mkdir -p $(BUILD)
	python3 $(ROOT)/tools/pad_blob.py --builtin $(BUILD)/dgx_di_pad_layouts.c $(ROOT)/tools/pad-editor/examples/*.json
	cmp $(BUILD)/dgx_di_pad_layouts.c $(ROOT)/src/dgx_di_pad_layouts.c && echo "the ready pads: as their JSON makes them"

$(BUILD)/pad_dump: pad_dump.c $(ROOT)/src/dgx_di_pad.c $(ROOT)/src/dgx_di_pad_layouts.c $(ROOT)/src/dgx_di_pointer.c $(ROOT)/include/dgx_di_pad.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $(DGX_FLAGS) -o $@ pad_dump.c $(ROOT)/src/dgx_di_pad.c $(ROOT)/src/dgx_di_pad_layouts.c $(ROOT)/src/dgx_di_pointer.c $(DGX_SRCS) -lm

check-pad-js: $(BUILD)/pad_dump
	./$(BUILD)/pad_dump > $(BUILD)/pad-geometry.json
	mkdir -p $(BUILD)/pad-templates
	node $(ROOT)/tools/pad-editor/test.js $(BUILD)/pad-geometry.json $(BUILD)/pad-templates

# the templates of the editors, as they write them: the tools make blobs of them; the pad editor's own blobs of them
# (For the program) the same as pad_blob.py's, byte for byte
check-templates: check-keyboard-js check-pad-js
	python3 $(ROOT)/tools/keyboard_blob.py --builtin $(BUILD)/keyboard-templates.c $(BUILD)/keyboard-templates/*.json
	python3 $(ROOT)/tools/pad_blob.py --builtin $(BUILD)/pad-templates.c $(BUILD)/pad-templates/*.json
	@for f in $(BUILD)/pad-templates/*.json; do python3 $(ROOT)/tools/pad_blob.py $$f $${f%.json}.py.pad && cmp $${f%.json}.pad $${f%.json}.py.pad || exit 1; done
	@echo "the templates of the editors: the tools make blobs of them; the pad editor's blobs as pad_blob.py's"

clean:
	rm -rf $(BUILD)

# dgx_di_keyboard_font() of project_include.cmake, run by CMake as a script: the letters and the request of the fonts
# of the ready layouts and the templates
check-keyboard-font: check-keyboard-js
	python3 check_keyboard_font.py $(BUILD)/keyboard-font $(ROOT)/tools/keyboard-editor/examples/*.json $(BUILD)/keyboard-templates/*.json

.PHONY: all clean check-layouts check-keyboard-js check-pad-layouts check-pad-js check-templates check-keyboard-font
