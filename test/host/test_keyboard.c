/*
 * The keyboard on the display: its band and keys placed from millimetres (the 7" Guition's display, 1024x600 over
 * 154x86 mm, worked out by hand); a key typed when let go inside it, however long held, nothing when led out; erase
 * again and again when held; shift for one character; pages; several fingers over one another; the fingers on the band claimed, the others
 * not; the band at the top when the field is under it; the queue of what is typed; blobs not of the format refused;
 * the band drawn, a key pressed drawn so and its neighbours not, the signs drawn without a font; the mirror of it drawn
 * on other screens, whole and in strips, the same as the display; labels of soft edges on a display that cannot be read;
 * labels of a font with no H; the letters a font has not told.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "check.h"
#include "dgx_di.h"
#include "dgx_di_keyboard.h"
#include "dgx_draw.h"
#include "dgx_font.h"
#include "dgx_vscreen.h"
#include "fonts/DejaVuSansBook32.h"

extern const dgx_font_t LabelsSoft4, DigitsSoft2; /* fonts/: of 4 bits a pixel; of 2, the digits alone */

typedef struct {
    dgx_di_device_t device;
    int             n;
    dgx_di_point_t  points[4];
} fake_t;

static int fake_read(dgx_di_device_t *device, dgx_di_point_t *points, int max)
{
    const fake_t *f = (const fake_t *)device;
    const int     n = f->n < max ? f->n : max;
    memcpy(points, f->points, sizeof *points * (size_t)n);
    return n;
}

enum { W = 1024, H = 600, MM_W = 154, MM_H = 86 };

static fake_t            f = {.device = {.read = fake_read, .fingers = 4, .x_min = 0, .x_max = W - 1, .y_min = 0, .y_max = H - 1}};
static dgx_di_pointer_t  p;
static uint32_t          now;
static uint32_t          typed[64];
static int               n_typed, take_max = 64; /* a take gives at most so many */
static dgx_di_keyboard_t kb;

/* fingers at these places (id, x, y), or none; a read 10 ms later, the keyboard taken: what it typed added to typed */
static void look(int n, const int (*at)[3])
{
    f.n = n;
    for (int i = 0; i < n; ++i) f.points[i] = (dgx_di_point_t){.x = (int16_t)at[i][1], .y = (int16_t)at[i][2], .id = (uint8_t)at[i][0]};
    now += 10;
    dgx_di_pointer_read(&p, now);
    n_typed += dgx_di_keyboard_take(&kb, &p, now, typed + n_typed, take_max < 64 - n_typed ? take_max : 64 - n_typed);
}

static void one(int x, int y)
{
    const int at[1][3] = {{1, x, y}};
    look(1, at);
}

static void none(void)
{
    look(0, NULL);
}

/* the middle of key k of the page shown */
static int mid_x(int k)
{
    return kb.keys[k].x + kb.keys[k].w / 2;
}
static int mid_y(int k)
{
    return kb.keys[k].y + kb.keys[k].h / 2;
}

/* a tap on key k: down, a read held, up */
static void tap(int k)
{
    one(mid_x(k), mid_y(k)), one(mid_x(k), mid_y(k)), none();
}

/* typed since the last call, as a string of code points (the control ones as ^H, ^J, ^[) */
static const char *got(void)
{
    static char s[256];
    int         at = 0;
    for (int i = 0; i < n_typed && at < 250; ++i) {
        const uint32_t c = typed[i];
        if (c == 0x08) at += sprintf(s + at, "^H");
        else if (c == 0x0a) at += sprintf(s + at, "^J");
        else if (c == 0x1b) at += sprintf(s + at, "^[");
        else s[at++] = (char)c;
    }
    s[at]   = 0;
    n_typed = 0;
    return s;
}

static unsigned pixel(dgx_screen_t *s, int x, int y)
{
    return (unsigned)s->get_pixel(s, x, y);
}

enum { UNDER = 0x1234 }; /* what a screen of the mirror holds before the keyboard is drawn on it */

static void fill(dgx_screen_t *s, uint16_t c)
{
    dgx_fill_rectangle(s, 0, 0, s->width, s->height, c);
}

/*
 * The mirror of the keyboard as it is now: drawn whole on a screen of the display's size, and in tiles of tw x th over
 * the display (the last ones past its edge, cut by their screens), each tile copied into another such screen: the two
 * the same pixel for pixel, and the band the same as the display has it; nothing drawn outside the band, nothing of the
 * keyboard changed. How many pixels differ.
 */
static int mirror_differs(dgx_screen_t *display, int tw, int th)
{
    static dgx_di_keyboard_t before;
    memcpy(&before, &kb, sizeof kb);
    dgx_screen_t *whole = dgx_vscreen_init(W, H, 16, DgxScreenRGB), *tiles = dgx_vscreen_init(W, H, 16, DgxScreenRGB);
    dgx_screen_t *tile = dgx_vscreen_init(tw, th, 16, DgxScreenRGB);
    fill(whole, UNDER), fill(tiles, 0);
    dgx_di_keyboard_draw_to(&kb, whole, 0, 0);
    for (int oy = 0; oy < H; oy += th)
        for (int ox = 0; ox < W; ox += tw) {
            fill(tile, UNDER);
            dgx_di_keyboard_draw_to(&kb, tile, ox, oy);
            for (int y = 0; y < th && oy + y < H; ++y)
                for (int x = 0; x < tw && ox + x < W; ++x) tiles->set_pixel(tiles, ox + x, oy + y, tile->get_pixel(tile, x, y));
        }
    int differ = 0;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            const bool     in   = x >= kb.x && x < kb.x + kb.w && y >= kb.y && y < kb.y + kb.h;
            const unsigned seen = pixel(whole, x, y);
            if (seen != pixel(tiles, x, y) || seen != (in ? pixel(display, x, y) : UNDER)) ++differ;
        }
    CHECK(!memcmp(&before, &kb, sizeof kb));
    dgx_screen_destroy(&whole), dgx_screen_destroy(&tiles), dgx_screen_destroy(&tile);
    return differ;
}

/* the keyboard opened, what it logs meanwhile */
static const char *told(dgx_screen_t *display, const uint8_t *layout, size_t size, const dgx_font_t *font)
{
    static char said[1024];
    FILE       *log = tmpfile();
    const int   err = dup(2);
    fflush(stderr), dup2(fileno(log), 2);
    const bool open = dgx_di_keyboard_open(&kb, display, MM_W, MM_H, layout, size, font, NULL);
    fflush(stderr), dup2(err, 2), close(err);
    rewind(log);
    said[fread(said, 1, sizeof said - 1, log)] = 0;
    fclose(log);
    CHECK(open);
    return said;
}

/* the rows of key k that have a pixel of its label's color, the first and the last */
static void ink_rows(dgx_screen_t *display, int k, int *first, int *last)
{
    const dgx_di_rect_t *r = &kb.keys[k];
    *first = -1, *last = -1;
    for (int y = r->y; y < r->y + r->h; ++y)
        for (int x = r->x; x < r->x + r->w; ++x)
            if (pixel(display, x, y) == kb.color[DGX_DI_KEYBOARD_LABEL]) *first = *first < 0 ? y : *first, *last = y;
}

int main(void)
{
    dgx_screen_t *display = dgx_vscreen_init(W, H, 16, DgxScreenRGB);
    dgx_di_pointer_init(&p, &f.device, 0, display);

    /* the code: 3 keys of 20 mm at most (133 px) across, 4 rows of 10 mm (70 px), gaps of 1.5 mm (10 px), a margin of 2 mm
       (13 px across, 14 down); at the bottom in the middle */
    CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, dgx_di_keyboard_digits, dgx_di_keyboard_digits_size, NULL, NULL));
    CHECK(kb.unit == 133 && kb.key_h == 70 && kb.gap_x == 10 && kb.gap_y == 10 && kb.margin_x == 13 && kb.margin_y == 14 && kb.radius == 14);
    CHECK(kb.x == 289 && kb.y == 262 && kb.w == 445 && kb.h == 338 && kb.count == 12);
    CHECK(kb.keys[0].x == 302 && kb.keys[0].y == 276 && kb.keys[0].w == 133 && kb.keys[0].h == 70);
    CHECK(kb.keys[1].x == 445 && kb.keys[2].x == 588 && kb.keys[2].x + kb.keys[2].w + kb.margin_x == kb.x + kb.w);
    CHECK(kb.keys[9].y == 516 && kb.keys[9].y + kb.keys[9].h + kb.margin_y == H);

    /* drawn: the band from its top color down to its bottom one, the keys of characters plain, erase special with its sign */
    const uint16_t back_top = kb.color[DGX_DI_KEYBOARD_BACK_TOP], back_bottom = kb.color[DGX_DI_KEYBOARD_BACK_BOTTOM];
    const uint16_t plain = kb.color[DGX_DI_KEYBOARD_KEY], special = kb.color[DGX_DI_KEYBOARD_SPECIAL], pressed = kb.color[DGX_DI_KEYBOARD_PRESSED];
    const uint16_t label = kb.color[DGX_DI_KEYBOARD_LABEL];
    CHECK(back_top != back_bottom && plain != special && pressed != plain);
    CHECK(pixel(display, kb.x + 2, kb.y) == back_top && pixel(display, kb.x + 2, kb.y + kb.h - 1) == back_bottom);
    CHECK(pixel(display, kb.x - 1, kb.y + 5) == 0 && pixel(display, kb.x + 5, kb.y - 1) == 0); /* nothing outside it */
    CHECK(pixel(display, mid_x(0), mid_y(0)) == plain && pixel(display, kb.keys[0].x, kb.keys[0].y) != plain); /* its corner rounded off */
    CHECK(pixel(display, kb.keys[9].x + 3, mid_y(9)) == special && pixel(display, mid_x(9), mid_y(9)) == label);

    /* a key typed when let go inside it; drawn pressed while held, its neighbour not */
    one(mid_x(0), mid_y(0));
    CHECK(!strcmp(got(), "") && pixel(display, kb.keys[0].x + 3, mid_y(0)) == pressed && pixel(display, mid_x(1), mid_y(1)) == plain);
    CHECK(p.fingers[0].claimed); /* the keyboard's */
    none();
    CHECK(!strcmp(got(), "1") && pixel(display, kb.keys[0].x + 3, mid_y(0)) == plain);
    /* led out and let go: nothing; back in and let go: typed */
    one(mid_x(1), mid_y(1)), one(mid_x(1), mid_y(1) - 60), none();
    CHECK(!strcmp(got(), ""));
    one(mid_x(1), mid_y(1)), one(mid_x(1), mid_y(1) - 60), one(mid_x(1), mid_y(1)), none();
    CHECK(!strcmp(got(), "2"));
    /* a finger down in a gap: the keyboard's, types nothing; one beside the band: the program's first */
    int x, y;
    one(kb.keys[0].x + kb.keys[0].w + kb.gap_x / 2, mid_y(0));
    CHECK(p.fingers[0].claimed && !dgx_di_pointer_first(&p, &x, &y));
    none();
    CHECK(!strcmp(got(), ""));
    one(100, 100);
    CHECK(!p.fingers[0].claimed && dgx_di_pointer_first(&p, &x, &y) && x == 100 && y == 100);
    one(mid_x(0), mid_y(0)), none(); /* went down beside it, over a key after: nothing */
    CHECK(!strcmp(got(), ""));
    /* erase, done */
    tap(9), tap(11);
    CHECK(!strcmp(got(), "^H^J"));
    /* erase held: once at the long press (500 ms), then every 100 ms; nothing more when let go */
    one(mid_x(9), mid_y(9));
    for (int i = 0; i < 49; ++i) one(mid_x(9), mid_y(9)); /* 490 ms */
    CHECK(!strcmp(got(), ""));
    one(mid_x(9), mid_y(9)); /* 500 */
    CHECK(!strcmp(got(), "^H"));
    for (int i = 0; i < 25; ++i) one(mid_x(9), mid_y(9)); /* 750: at 600 and 700 */
    none();
    CHECK(!strcmp(got(), "^H^H"));
    for (int i = 0; i < 20; ++i) none();
    tap(9); /* after it, a while later, a tap: one erase, the repeat gone with the finger */
    CHECK(!strcmp(got(), "^H"));
    /* two fingers over one another: 7 down, 8 down, 7 up, 8 up */
    {
        const int both[2][3] = {{1, mid_x(6), mid_y(6)}, {2, mid_x(7), mid_y(7)}}, second[1][3] = {{2, mid_x(7), mid_y(7)}};
        look(1, both), look(2, both), look(1, second), none();
        CHECK(!strcmp(got(), "78"));
        /* slowly: 7 held long (past a long press) while 8 goes down, both held long, then let go: still typed */
        look(1, both);
        for (int i = 0; i < 60; ++i) look(1, both);
        for (int i = 0; i < 60; ++i) look(2, both);
        look(1, second);
        for (int i = 0; i < 30; ++i) look(1, second);
        none();
        CHECK(!strcmp(got(), "78"));
        /* a key held long alone: typed when let go; led out after a long hold: not */
        one(mid_x(4), mid_y(4));
        for (int i = 0; i < 80; ++i) one(mid_x(4), mid_y(4));
        none();
        CHECK(!strcmp(got(), "5"));
        one(mid_x(4), mid_y(4));
        for (int i = 0; i < 80; ++i) one(mid_x(4), mid_y(4));
        one(mid_x(4), mid_y(4) - 100), none();
        CHECK(!strcmp(got(), ""));
    }
    /* the queue: what does not fit into one take stays for the next */
    {
        uint32_t two[2];
        take_max = 0;
        for (int i = 0; i < 3; ++i) one(mid_x(i), mid_y(i)), none();
        take_max = 64;
        now += 10, dgx_di_pointer_read(&p, now);
        CHECK(dgx_di_keyboard_take(&kb, &p, now, two, 2) == 2 && two[0] == '1' && two[1] == '2');
        CHECK(dgx_di_keyboard_take(&kb, &p, now, two, 2) == 1 && two[0] == '3');
        n_typed = 0;
    }
    /* closed: nothing taken, nothing claimed */
    dgx_di_keyboard_close(&kb);
    one(mid_x(0), mid_y(0));
    CHECK(!p.fingers[0].claimed);
    none();
    CHECK(!strcmp(got(), ""));

    /* the field at the bottom, under the band: the band at the top */
    const dgx_di_rect_t field = {.x = 100, .y = 500, .w = 600, .h = 60};
    CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, dgx_di_keyboard_digits, dgx_di_keyboard_digits_size, NULL, &field) && kb.y == 0);
    const dgx_di_rect_t beside = {.x = 0, .y = 500, .w = 200, .h = 60};
    CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, dgx_di_keyboard_digits, dgx_di_keyboard_digits_size, NULL, &beside) && kb.y == 262);

    /* Latin: 10 keys across at most, 93 px each (the 154 mm let 14 mm, not 16), gaps of 8; letters with shift; pages */
    CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, dgx_di_keyboard_latin, dgx_di_keyboard_latin_size, NULL, NULL));
    CHECK(kb.unit == 93 && kb.gap_x == 8 && kb.key_h == 70 && kb.x == 1 && kb.w == 1022 && kb.y == 276 && kb.h == 324 && kb.count == 33);
    CHECK(kb.keys[19].w == 6 * 93 / 4 && kb.keys[30].w == 20 * 93 / 4); /* shift of 6 quarters, the space bar of 20 */
    tap(0), tap(10);
    CHECK(!strcmp(got(), "qa"));
    tap(19), tap(0), tap(1); /* shift: Q, then w */
    CHECK(!strcmp(got(), "Qw") && !kb.shift);
    tap(19), tap(19), tap(0); /* shift twice: none */
    CHECK(!strcmp(got(), "q"));
    tap(19), tap(28), tap(29), tap(0); /* shift, to the other page and back: shift no more */
    CHECK(!strcmp(got(), "q") && !kb.shift);
    tap(30), tap(31), tap(29), tap(32); /* space, the dot, cancel, done */
    CHECK(!strcmp(got(), " .^[^J"));
    tap(28); /* to the digits and signs */
    CHECK(kb.page == 1 && kb.count == 34 && !strcmp(got(), ""));
    tap(0), tap(19), tap(20);
    CHECK(!strcmp(got(), "1'_"));
    tap(29); /* back */
    CHECK(kb.page == 0 && kb.count == 33);
    tap(0);
    CHECK(!strcmp(got(), "q"));

    /* the mirror (dgx_di_keyboard_draw_to): as the display has it, in strips of 8 rows across and in tiles of 333 x 7, a
       label cut by them; with shift and a key held pressed, then on the other page with another held; the code's signs */
    {
        fill(display, 0);
        CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, dgx_di_keyboard_latin, dgx_di_keyboard_latin_size, &DejaVuSansBook32, NULL));
        tap(19), one(mid_x(3), mid_y(3)); /* shift, R held */
        CHECK(kb.shift && kb.drawn[3] && !kb.drawn[2] && pixel(display, kb.keys[3].x + 3, mid_y(3)) == pressed);
        CHECK(mirror_differs(display, W, 8) == 0);
        CHECK(mirror_differs(display, 333, 7) == 0);
        none(), tap(28), one(mid_x(12), mid_y(12)); /* the other page, a key of its second row held */
        CHECK(kb.page == 1 && kb.drawn[12]);
        CHECK(mirror_differs(display, W, 8) == 0);
        CHECK(mirror_differs(display, 333, 7) == 0);
        none();
        fill(display, 0);
        CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, dgx_di_keyboard_digits, dgx_di_keyboard_digits_size, NULL, NULL));
        one(mid_x(9), mid_y(9)); /* erase held */
        CHECK(mirror_differs(display, W, 8) == 0);
        none();
        /* a screen off the band: untouched; another of 8 bits, the keyboard closed: nothing drawn */
        dgx_screen_t *off = dgx_vscreen_init(64, 8, 16, DgxScreenRGB), *eight = dgx_vscreen_init(64, 8, 8, DgxScreenRGB);
        fill(off, UNDER), dgx_fill_rectangle(eight, 0, 0, 64, 8, 7);
        dgx_di_keyboard_draw_to(&kb, off, 0, 0), dgx_di_keyboard_draw_to(&kb, eight, kb.x, kb.y);
        dgx_di_keyboard_close(&kb);
        dgx_di_keyboard_draw_to(&kb, off, kb.x, kb.y);
        int changed = 0;
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 64; ++x) changed += pixel(off, x, y) != UNDER || pixel(eight, x, y) != 7;
        CHECK(changed == 0);
        dgx_screen_destroy(&off), dgx_screen_destroy(&eight);
    }

    /*
     * soft labels on a display that cannot be read (one behind a bus: no get_pixel): the same pixels as on one that can,
     * their edges mixed with the key's own color, a plain key's and a pressed one's
     */
    {
        dgx_screen_t *bus = dgx_vscreen_init(W, H, 16, DgxScreenRGB);
        __typeof__(bus->get_pixel) const get_pixel = bus->get_pixel;
        fill(display, 0), fill(bus, 0);
        bus->get_pixel = NULL;
        CHECK(dgx_di_keyboard_open(&kb, bus, MM_W, MM_H, dgx_di_keyboard_latin, dgx_di_keyboard_latin_size, &LabelsSoft4, NULL));
        one(mid_x(3), mid_y(3));
        bus->get_pixel = get_pixel;
        const uint16_t mid4 = pixel(bus, kb.keys[3].x + 3, mid_y(3));
        CHECK(kb.drawn[3] && mid4 == pressed);
        int edges = 0, edges3 = 0;
        for (int k = 3; k < 5; ++k)
            for (int y = kb.keys[k].y + kb.radius; y < kb.keys[k].y + kb.keys[k].h - kb.radius; ++y)
                for (int x = kb.keys[k].x; x < kb.keys[k].x + kb.keys[k].w; ++x) {
                    const unsigned c = pixel(bus, x, y);
                    if (c != label && c != (k == 3 ? pressed : plain)) ++edges, edges3 += k == 3;
                }
        CHECK(edges3 > 10 && edges > edges3 + 10);
        CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, dgx_di_keyboard_latin, dgx_di_keyboard_latin_size, &LabelsSoft4, NULL));
        none(), one(mid_x(3), mid_y(3));
        int differ = 0;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) differ += pixel(display, x, y) != pixel(bus, x, y);
        CHECK(differ == 0);
        CHECK(mirror_differs(display, 333, 7) == 0);
        none();
        dgx_screen_destroy(&bus);
    }

    /* a font with no H, the digits alone: they stand in the middle of their keys all the same; with H as they stood */
    {
        int first, last;
        fill(display, 0);
        CHECK(!strcmp(told(display, dgx_di_keyboard_digits, dgx_di_keyboard_digits_size, &DigitsSoft2), "")); /* it has every letter */
        for (int k = 0; k < 9; ++k) {
            ink_rows(display, k, &first, &last);
            CHECK(first > 0 && abs(first + last - (2 * kb.keys[k].y + kb.keys[k].h - 1)) <= 3);
        }
        fill(display, 0);
        CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, dgx_di_keyboard_digits, dgx_di_keyboard_digits_size, &DejaVuSansBook32, NULL));
        ink_rows(display, 0, &first, &last);
        CHECK(first == 300 && last == 322); /* H of 23 rows above the baseline, key_h / 2 - top - 23 / 2 from the key's top */
    }

    /* the letters of the labels a font has not: told once at the opening, each once, of every page and with shift */
    {
        const char *said = told(display, dgx_di_keyboard_latin, dgx_di_keyboard_latin_size, &DigitsSoft2);
        CHECK(strstr(said, "W ") && strstr(said, "qQwW") && strstr(said, "'") && !strchr(said, '5'));
        const char *q = strchr(said, 'q');
        CHECK(q && !strchr(q + 1, 'q'));
        CHECK(!strcmp(told(display, dgx_di_keyboard_latin, dgx_di_keyboard_latin_size, &DejaVuSansBook32), ""));
        CHECK(!strcmp(told(display, dgx_di_keyboard_latin, dgx_di_keyboard_latin_size, NULL), "")); /* no font: the signs only, as asked */
    }

    /* blobs not of the format: refused, nothing open */
    {
        static uint8_t b[1024];
        const size_t   size = dgx_di_keyboard_latin_size;
        memcpy(b, dgx_di_keyboard_latin, size);
        CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size, NULL, NULL));
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, 31, NULL, NULL) && !kb.open); /* short of its header */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, 32 + 12 + 12 * 66, NULL, NULL)); /* short of its keys */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, 32 + 12 + 12 * 67, NULL, NULL)); /* of its strings */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size - 1, NULL, NULL));          /* its name not ended */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, NULL, size, NULL, NULL));
        b[0] = 'X';
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size, NULL, NULL));
        b[0] = 'D', b[4] = 2; /* another version */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size, NULL, NULL));
        b[4] = 1, b[32] = 6; /* six rows */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size, NULL, NULL));
        b[32] = 4, b[37] = 1; /* a row past the last */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size, NULL, NULL));
        b[37] = 0, b[6] = 66; /* not as many keys as the pages have */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size, NULL, NULL));
        b[6] = 67, b[8] = 0, b[9] = 0; /* a key of no height */
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size, NULL, NULL));
        /* the code's four rows told as three, the fourth past them: the keys add up, the rows do not */
        memcpy(b, dgx_di_keyboard_digits, dgx_di_keyboard_digits_size);
        CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, dgx_di_keyboard_digits_size, NULL, NULL));
        b[32] = 3;
        CHECK(!dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, dgx_di_keyboard_digits_size, NULL, NULL));
        memcpy(b, dgx_di_keyboard_latin, size);
        CHECK(dgx_di_keyboard_open(&kb, display, MM_W, MM_H, b, size, NULL, NULL));
        /* not a 16-bit display; no millimetres; too narrow a display for the keys */
        dgx_screen_t *mono = dgx_vscreen_init(64, 32, 8, DgxScreenRGB);
        CHECK(!dgx_di_keyboard_open(&kb, mono, 20, 10, b, size, NULL, NULL));
        CHECK(!dgx_di_keyboard_open(&kb, display, 0, MM_H, b, size, NULL, NULL));
        dgx_screen_t *narrow = dgx_vscreen_init(40, 600, 16, DgxScreenRGB);
        CHECK(!dgx_di_keyboard_open(&kb, narrow, 6, MM_H, b, size, NULL, NULL));
        dgx_screen_destroy(&mono), dgx_screen_destroy(&narrow);
    }
    dgx_screen_destroy(&display);
    CHECK_DONE();
}
