/* The map and the panel on Layer 2. A picture is a ring of 24 rows: to scroll, the first row
 * moves on and one row is drawn anew. There are two pictures. A scroll changes the one that
 * does not show, then shows it. The panel is in the second row, over the map. */
#include <string.h>
#include <arch/zxn.h>
#include "view.h"
#include "bank.h"

#define FIRST_ROW 8                 /* the rows of `cells` above the screen */
#define SCREEN_ROWS 24
#define FILL 4                      /* rows of the second picture in a pass */

typedef struct {
    uint8_t bank;
    uint8_t ring;                   /* the row of the ring at the top of the screen */
    uint8_t top;                    /* the row of the submap there */
    uint8_t rows;                   /* how many rows are drawn, SCREEN_ROWS for all */
} layer_t;

static layer_t layer_a = { BANK_LAYER_A, 0, 0, 0 }, layer_b = { BANK_LAYER_B, 0, 0, 0 };
static layer_t *seen = &layer_a, *next = &layer_b;

static uint8_t tiles_page;

/* `count` tiles from the pages `page` on to row `at` of the ring, from column col. */
static void run(const layer_t *l, const uint8_t *tiles, uint8_t count, uint8_t page, uint8_t at, uint8_t col)
{
    uint8_t old = ZXN_READ_MMU1();

    ZXN_WRITE_MMU1((l->bank << 1) + (at >> 2));
    row_from = tiles;
    row_page = page;
    row_count = count;
    row_to = WIN1 + ((uint16_t)(at & 3) << 11) + (col << 3);
    row_draw();
    ZXN_WRITE_MMU1(old);
}

/* Row n of the submap. */
static const uint8_t *map_row(uint8_t n)
{
    return cells + ((uint16_t)(uint8_t)(n - st.row) << 5);
}

static void row(const layer_t *l, uint8_t n, uint8_t at)
{
    run(l, map_row(n), COLS, tiles_page, at, 0);
}

/* --- the panel -------------------------------------------------------------- */

#define PANEL_ROW 1
#define PARTS 4
#define SIGNS 6
#define SIGN_BULLET 0x24            /* letters of the original's font */
#define SIGN_BOMB 0x25
#define SIGN_LIFE 0x26

BANK_ARRAY(uint8_t, was, PARTS);    /* the signs of each part that show */
BANK_ARRAY(uint8_t, digits, SIGNS);
BANK_ARRAY(uint8_t, signs, SIGNS);
static uint8_t panel_on;

static uint8_t panel_at(const layer_t *l)
{
    return l->ring == SCREEN_ROWS - PANEL_ROW ? 0 : l->ring + PANEL_ROW;
}

/* A part: `count` signs, and the map in the rest of its six cells. */
static void part(uint8_t n, uint8_t count, uint8_t sign, uint8_t col, uint8_t fresh)
{
    if (!fresh && was[n] == count)
        return;
    was[n] = count;
    memset(signs, sign, SIGNS);
    if (count)
        run(seen, signs, count, PAGE_FONT, panel_at(seen), col);
    if (!fresh && count < SIGNS)
        run(seen, map_row(seen->top + PANEL_ROW) + col + count, SIGNS - count, tiles_page, panel_at(seen), col + count);
}

/* fresh: its row has only the map. */
static void panel(uint8_t fresh)
{
    if (!panel_on)
        return;
    if (fresh || memcmp(digits, st.score, SIGNS)) {
        memcpy(digits, st.score, SIGNS);
        run(seen, digits, SIGNS, PAGE_FONT, panel_at(seen), 1);
    }
    part(1, st.bullets, SIGN_BULLET, 9, fresh);
    part(2, st.bombs, SIGN_BOMB, 17, fresh);
    part(3, st.lives, SIGN_LIFE, 25, fresh);
}

/* --- the whole map ----------------------------------------------------------- */

static void fill(layer_t *l, uint8_t rows)
{
    while (rows && l->rows != SCREEN_ROWS) {
        row(l, l->top + l->rows, l->rows);
        ++l->rows;
        --rows;
    }
}

static void swap(void)
{
    layer_t *l = seen;

    seen = next;
    next = l;
}

static void renew(layer_t *l)
{
    l->ring = l->rows = 0;
    l->top = st.row + FIRST_ROW;
}

void show_map(void)
{
    show->layer = seen->bank;
    show->scroll = seen->ring << 3;
}

void map_all(uint8_t dark, uint8_t with_panel)
{
    tiles_page = st.set ? PAGE_TILES_1 : PAGE_TILES_0;
    renew(next);
    fill(next, SCREEN_ROWS);
    palette_set(dark);
    swap();
    renew(next);
    panel_on = with_panel;
    panel(1);
}

/* In each pass: the panel, and some rows of the picture that does not show. */
void map_pass(void)
{
    panel(0);
    fill(next, FILL);
}

/* --- the scroll -------------------------------------------------------------- */

/* Moves a picture until row `top` of the submap is its first. */
static void move(layer_t *l, uint8_t top)
{
    row(l, l->top + PANEL_ROW, panel_at(l));    /* the map where the panel was */
    while (l->top != top) {
        if (l->top < top) {
            row(l, l->top + SCREEN_ROWS, l->ring);
            l->ring = l->ring == SCREEN_ROWS - 1 ? 0 : l->ring + 1;
            ++l->top;
        } else {
            l->ring = l->ring ? l->ring - 1 : SCREEN_ROWS - 1;
            --l->top;
            row(l, l->top, l->ring);
        }
    }
}

void map_scroll(void)
{
    uint8_t n, down = rules_event == EV_DOWN, top = seen->top;

    fill(next, SCREEN_ROWS);
    for (n = 0; n != 8; ++n) {
        top += down ? 1 : -1;
        move(next, top);
        swap();
        panel(1);
        things_slide(down);
        show_map();
        show_send();
    }
}

/* --- the words at the end of a game ----------------------------------------- */

#define WORDS 0xE397                /* 11 spaces, a line with the words, each with 0xFF */
#define WORDS_ROW 10
#define WORDS_COL 11
#define FONT 0x9E95
#define PAPER 0x7E                  /* two indexes at the end of the palette of each level */
#define INK 0x7F

static void letter(uint8_t code, uint8_t at, uint8_t col)
{
    const uint8_t *g = code == ' ' ? 0 : ORIG(FONT + ((uint16_t)(uint8_t)(code - 0x37) << 3));
    uint8_t line, bit, bits, *to = WIN0 + ((uint16_t)(at & 3) << 11) + (col << 3);

    ZXN_WRITE_MMU0((seen->bank << 1) + (at >> 2));
    for (line = 8; line; --line) {
        bits = g ? *g++ : 0;
        for (bit = 8; bit; --bit) {
            /* Bit 7 of the index: in front of the things. */
            *to++ = (bits & 0x80 ? INK : PAPER) | 0x80;
            bits <<= 1;
        }
        to += 248;
    }
}

void map_over(void)
{
    const uint8_t *p = ORIG(WORDS), *words = p + 12;
    uint8_t n, i, at;

    for (n = 0; n != 3; ++n) {
        at = seen->ring + WORDS_ROW + n;
        if (at >= SCREEN_ROWS)
            at -= SCREEN_ROWS;
        for (i = 0; i != 11; ++i)
            letter(n == 1 ? words[i] : ' ', at, WORDS_COL + i);
    }
}
