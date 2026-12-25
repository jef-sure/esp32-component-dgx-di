/*
 * Text drawn by DGX itself, as JSON: of a few of DGX's own fonts, the bounds of some strings and their pixels drawn from
 * a baseline; and the labels of the ready Latin keyboard on the 7" display in one of them, key by key. The fonts are
 * read from the same C by tools/keyboard-editor/Fonts.js, and tools/keyboard-editor/test.js compares: the editor must
 * draw a label of a font of DGX pixel for pixel where DGX-DI draws it. Two fonts of soft edges too (fonts/), in one color
 * over another, and the keyboards in them: their pixels with the color of each.
 */
#include <stdio.h>

#include "dgx_di_keyboard.h"
#include "dgx_draw.h"
#include "dgx_font.h"
#include "dgx_vscreen.h"
#include "fonts/DejaVuSansBook32.h"
#include "fonts/LiberationSansRegular12.h"
#include "fonts/TerminusTTFMedium12.h"

extern const dgx_font_t LabelsSoft4, DigitsSoft2; /* of 4 and 2 bits a pixel */

static const struct {
    const char       *file;
    const dgx_font_t *font;
} fonts[] = {{"LiberationSansRegular12.c", &LiberationSansRegular12}, {"TerminusTTFMedium12.c", &TerminusTTFMedium12}, {"DejaVuSansBook32.c", &DejaVuSansBook32}};

/* letters of a font, letters past it (a glyph missing advances by its first: a letter after one), several scripts */
static const char *const strings[] = {"H",   "Ag", "1/2", "\xc3\xa4\xc3\x9f\xe2\x82\xac", "\xd0\x9f\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82", "q Q",
                                      "x\xe2\x82\xacx", "\xd0\x9fq"};

/* the pixels of a color in a rectangle of the screen, as [x, y] pairs */
static void pixels(dgx_screen_t *s, int x0, int y0, int w, int h, uint32_t color)
{
    bool first = true;
    printf("[");
    for (int y = y0; y < y0 + h; ++y)
        for (int x = x0; x < x0 + w; ++x)
            if (s->get_pixel(s, x, y) == color) printf("%s[%d, %d]", first ? "" : ", ", x, y), first = false;
    printf("]");
}

/* the pixels in a rectangle of the screen not of the color of the paper, as [x, y, color] */
static void colors(dgx_screen_t *s, int w, int h, uint32_t paper)
{
    bool first = true;
    printf("[");
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const uint32_t c = s->get_pixel(s, x, y);
            if (c != paper) printf("%s[%d, %d, %u]", first ? "" : ", ", x, y, (unsigned)c), first = false;
        }
    printf("]");
}

static void json_string(const char *s)
{
    printf("\"");
    for (; *s; ++s) printf(*s == '"' || *s == '\\' ? "\\%c" : "%c", *s);
    printf("\"");
}

int main(void)
{
    dgx_screen_t *s = dgx_vscreen_init(1024, 600, 16, DgxScreenRGB);
    printf("{\"fonts\": [\n");
    for (size_t f = 0; f < sizeof fonts / sizeof *fonts; ++f) {
        const dgx_font_context_t text = {.scr = s, .font = fonts[f].font, .color = 0xFFFF};
        printf("%s  {\"file\": \"%s\", \"strings\": [", f ? ",\n" : "", fonts[f].file);
        for (size_t i = 0; i < sizeof strings / sizeof *strings; ++i) {
            int       top = 0, height = 0;
            const int width = dgx_font_bounds(&text, strings[i], &top, &height);
            dgx_fill_rectangle(s, 0, 0, 1024, 200, 0);
            dgx_font_draw(&text, 10, 100, strings[i]);
            printf("%s\n    {\"text\": ", i ? "," : "");
            json_string(strings[i]);
            printf(", \"width\": %d, \"top\": %d, \"height\": %d, \"from\": [10, 100], \"pixels\": ", width, top, height);
            pixels(s, 0, 0, 1024, 200, 0xFFFF);
            printf("}");
        }
        printf("]}");
    }
    /* soft edges: letters of each over two papers, a dark one and a light one, letters missing and letters that touch among them */
    static const struct {
        const char       *file;
        const dgx_font_t *font;
        const char       *text;
        uint16_t          ink, paper;
    } soft[] = {{"LabelsSoft4.c", &LabelsSoft4, "Hag fjord.Q?123", 0xFFFF, 0x4A8B}, {"LabelsSoft4.c", &LabelsSoft4, "waves", 0x1082, 0xE73C},
                {"DigitsSoft2.c", &DigitsSoft2, "0123456789", 0xFD20, 0x0011}};
    printf("\n], \"soft\": [");
    for (size_t i = 0; i < sizeof soft / sizeof *soft; ++i) {
        const dgx_font_context_t text = {.scr = s, .font = soft[i].font, .color = soft[i].ink, .bg = soft[i].paper, .flags = DGX_FONT_BG};
        dgx_fill_rectangle(s, 0, 0, 400, 60, soft[i].paper);
        dgx_font_draw(&text, 10, 40, soft[i].text);
        printf("%s\n  {\"file\": \"%s\", \"text\": \"%s\", \"ink\": %u, \"paper\": %u, \"from\": [10, 40], \"pixels\": ", i ? "," : "", soft[i].file, soft[i].text,
               soft[i].ink, soft[i].paper);
        colors(s, 400, 60, soft[i].paper);
        printf("}");
    }
    /*
     * the Latin keyboard on the 7" in DejaVu Sans 32, in Liberation Sans 12 (its capital of an odd height) and in soft edges, and the
     * code in the digits alone, a font with no H: their keys' labels, white, each in its key (the signs too: told apart by the
     * editor); of soft edges the pixels covered whole
     */
    static const struct {
        const char       *layout, *file;
        const uint8_t    *blob;
        const size_t     *size;
        const dgx_font_t *font;
    } boards[] = {{"latin", "DejaVuSansBook32.c", dgx_di_keyboard_latin, &dgx_di_keyboard_latin_size, &DejaVuSansBook32},
                  {"latin", "LiberationSansRegular12.c", dgx_di_keyboard_latin, &dgx_di_keyboard_latin_size, &LiberationSansRegular12},
                  {"latin", "LabelsSoft4.c", dgx_di_keyboard_latin, &dgx_di_keyboard_latin_size, &LabelsSoft4},
                  {"digits", "DigitsSoft2.c", dgx_di_keyboard_digits, &dgx_di_keyboard_digits_size, &DigitsSoft2}};
    printf("\n], \"keyboards\": [");
    for (size_t f = 0; f < sizeof boards / sizeof *boards; ++f) {
        dgx_di_keyboard_t kb;
        dgx_fill_rectangle(s, 0, 0, 1024, 600, 0);
        const bool open = dgx_di_keyboard_open(&kb, s, 154, 86, boards[f].blob, *boards[f].size, boards[f].font, NULL);
        printf("%s\n  {\"layout\": \"%s\", \"font\": \"%s\", \"display\": {\"width\": 1024, \"height\": 600, \"widthMm\": 154, \"heightMm\": 86}, \"open\": %s, \"keys\": [",
               f ? "," : "", boards[f].layout, boards[f].file, open ? "true" : "false");
        for (int k = 0; open && k < kb.count; ++k) {
            const dgx_di_rect_t *r = &kb.keys[k];
            printf("%s\n    {\"rect\": [%d, %d, %d, %d], \"pixels\": ", k ? "," : "", r->x, r->y, r->w, r->h);
            pixels(s, r->x, r->y, r->w, r->h, 0xFFFF);
            printf("}");
        }
        printf("]}");
    }
    printf("]}\n");
    dgx_screen_destroy(&s);
    return 0;
}
