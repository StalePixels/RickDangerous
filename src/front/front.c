/* The title and the text before each level. They are on the tilemap, in front of the picture,
 * each letter in the cell where the original has it. The tilemap has 40 x 32 cells, and the
 * 32 x 24 of the original start at column 4 of row 4. */
#include <string.h>
#include <arch/zxn.h>
#include "game.h"
#include "tables.h"
#include "bank.h"

#define MAP WIN0                    /* page PAGE_TILEMAP: 2 bytes a cell */
#define DEFS (WIN0 + 0x0C00)        /* 32 bytes a tile */
#define MAP_COLS 40

/* The tiles: nothing, then the 42 letters of the original. */
#define T_LETTERS 1
#define LETTERS 42

/* The original's texts. A line ends with 0xFF, a text with 0xFE. */
#define TITLE 0xE9FB
#define MENU 0xEA1B
#define PRESS 0xEA51
#define LEVELS 0xE4AE
#define LEVEL_SIZE 11

/* Colours: groups of 16 in the palette of the tilemap. */
enum { C_WHITE, C_GOLD, C_SKY, C_GREEN, C_RED };
static const uint8_t level_colour[5] = { C_GREEN, C_GOLD, C_SKY, C_RED, C_GOLD };

static void cell(uint8_t row, uint8_t col, uint8_t tile, uint8_t colour)
{
    uint8_t *p = MAP + (((uint16_t)row * MAP_COLS + col) << 1);

    p[0] = tile;
    p[1] = colour << 4;
}

static void clear(void)
{
    memset(MAP, 0, 32 * MAP_COLS * 2);
}

/* A letter as 4-bit pixels, from the font with its mask, one byte a pixel. */
BANK_ARRAY(uint8_t, glyph, 64);

static void glyph_get(uint8_t n)
{
    pic_t p;

    pic_get(PIC_FONT_LETTERS, &p);
    ZXN_WRITE_MMU0(p.page);
    memcpy(glyph, WIN0 + p.off + ((uint16_t)n << 6), 64);
    ZXN_WRITE_MMU0(PAGE_TILEMAP);
}

static void glyph_put(uint8_t tile)
{
    uint8_t *to = DEFS + ((uint16_t)tile << 5);
    const uint8_t *g = glyph;
    uint8_t n;

    for (n = 32; n; --n, g += 2)
        *to++ = g[0] << 4 | (g[1] & 15);
}

static void start(void)
{
    uint8_t n;

    memset(DEFS, 0, 32);
    for (n = 0; n != LETTERS; ++n) {
        glyph_get(n);
        glyph_put(T_LETTERS + n);
    }
    clear();
    ZXN_NEXTREG(0x43, 0x30);                /* the first palette of the tilemap */
    ZXN_NEXTREG(0x40, 0);
    for (n = 0; n != TEXT_COLOURS; ++n)
        ZXN_NEXTREGA(0x41, text_colours[n]);
    ZXN_NEXTREG(0x4C, 0);                   /* pixel 0 is nothing */
    ZXN_NEXTREG(0x6E, 0x20);                /* the map at 0x6000 of bank 5 */
    ZXN_NEXTREG(0x6F, 0x2C);                /* the tiles at 0x6C00 */
    ZXN_NEXTREG(0x1B, 0);                   /* all 320 x 256 */
    ZXN_NEXTREG(0x1B, 159);
    ZXN_NEXTREG(0x1B, 0);
    ZXN_NEXTREG(0x1B, 255);
    ZXN_NEXTREG(0x6B, 0x81);                /* on, in front */
}

/* A text of the original, from a cell of the 32 x 24. Returns the row after it. */
static uint8_t text(uint16_t at, uint8_t row, uint8_t col, uint8_t colour)
{
    const uint8_t *p = ORIG(at);
    uint8_t x;

    row += 4;
    for (; *p != 0xFE; ++p, ++row)
        for (x = col + 4; *p != 0xFF; ++p, ++x)
            if (*p != ' ')
                cell(row, x, T_LETTERS + *p - 0x37, colour);
    return row - 4;
}

/* The original gives an address of the Spectrum's screen. */
static uint8_t row_of(uint16_t at)
{
    return (uint8_t)(at >> 8) & 0x18 | (uint8_t)at >> 5;
}

/* One line for each way to play. The word of the chosen one has moving colours. */
static void menu(uint8_t beat)
{
    const uint8_t *p = ORIG(MENU);
    uint8_t n, x;

    for (n = 0; n != 4; ++n) {
        for (x = 14; *p != 0xFF; ++p, ++x)
            if (*p != ' ')
                cell(11 + (n << 1), x, T_LETTERS + *p - 0x37,
                     n != control || x < 18 ? C_SKY : x - beat & 4 ? C_WHITE : C_GOLD);
        while (*p == 0xFF)
            ++p;
    }
}

static void title(void)
{
    uint8_t k, beat = 0;
    uint16_t at = 0;

    RULES(DO_NEW);
    RULES(DO_LEVEL);
    memset(st.t, 0, sizeof st.t);
    ZXN_WRITE_MMU0(PAGE_TILEMAP);
    clear();
    text(TITLE, 2, 1, C_GOLD);
    text(PRESS, 18, 7, C_WHITE);
    tune(5);
    VIEW(SEE_DARK);
    show_send();
    while (row_read(0xBF) & 1 || keys_read() & K_FIRE)
        wait_ticks(1);
    do {
        k = row_read(0xF7);
        for (beat = 0; beat != 4; ++beat)
            if (k >> beat & 1)
                control = beat;
        ZXN_WRITE_MMU0(PAGE_TILEMAP);       /* the view used the window */
        menu(++at >> 2);
        wait_ticks(2);
    } while (!(row_read(0xBF) & 1 || keys_read() & K_FIRE));
    while (row_read(0xBF) & 1 || keys_read() & K_FIRE)
        wait_ticks(1);
    memset(st.t, 0, sizeof st.t);
}

/* The story before a level, and the one after the last, over the first place of the level. */
static void story(void)
{
    const uint8_t *l = ORIG(LEVELS + LEVEL_SIZE * st.level);
    uint16_t at = l[2] | (uint16_t)l[3] << 8;

    if (!st.won)
        RULES(DO_LEVEL);
    ZXN_WRITE_MMU0(PAGE_TILEMAP);
    clear();
    VIEW(SEE_STORY);
    ZXN_WRITE_MMU0(PAGE_TILEMAP);
    text(l[0] | (uint16_t)l[1] << 8, row_of(at), at & 31, level_colour[st.level]);
    show_send();
    tune(st.level);
}

void *front_do(uint8_t what)
{
    ZXN_WRITE_MMU0(PAGE_TILEMAP);
    switch (what) {
    case FRONT_START:
        start();
        break;
    case FRONT_TITLE:
        title();
        break;
    case FRONT_LEVEL:
        story();
        break;
    case FRONT_CLEAR:
        clear();
        break;
    }
    return 0;
}
