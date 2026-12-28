/* Once, at the start: the cast, the tiles and the colours in the form that the hardware takes. */
#include <string.h>
#include <arch/zxn.h>
#include "view.h"
#include "bank.h"
#include "palette/palette.h"
#include "sprite/sprite.h"

#define SPR_FIRST 0x8383
#define SPR_SIZE 126
#define SPR_CRATE 0x6BA4
#define LINES 21
#define PLAIN 252                   /* 21 lines of 12 bytes, 4 bits a pixel */
#define COLOURS 128
#define WORDS_FIRST 104             /* the panel, and the words of map_over */
#define LETTERS 42

extern const uint16_t cast_colours[256];        /* tables.c */

/* `count` colours of two bytes, 0 for 256. The framework's function is in page disk. */
static void colours_put(uint8_t palette, uint8_t first, const uint8_t *from, uint8_t count)
{
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, palette);
    ZXN_NEXTREGA(REG_PALETTE_INDEX, first);
    do {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, from[0]);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, from[1]);
        from += 2;
    } while (--count);
}

#define PATTERNS 512

BANK_ARRAY(uint8_t, sprite, SPR_SIZE);
BANK_ARRAY(uint8_t, plain, PLAIN);
BANK_ARRAY(uint8_t, patterns, PATTERNS);
BANK_ARRAY(uint16_t, colours, 4 * COLOURS);     /* of the four levels */
BANK_ARRAY(uint16_t, shown, COLOURS);

static void copy_in(uint8_t *to, uint8_t page, uint16_t at, uint16_t n)
{
    page += (uint8_t)(at >> 13);
    at &= 0x1FFF;
    ZXN_WRITE_MMU0(page);
    while (n--) {
        *to++ = WIN0[at];
        if (++at == 0x2000) {
            at = 0;
            ZXN_WRITE_MMU0(++page);
        }
    }
}

/* The original has 6 bytes for a line: pixels right, middle and left, then the mask left,
 * right and middle. A clear bit of the mask is dark. The plain form is 15 for a pixel, 1 for
 * dark and 0 for nothing. The mask of the player's own colours goes over that. */
static void cast(void)
{
    uint8_t n, line, col, bit, bits, mask, v, *p;
    const uint8_t *s;
    uint16_t at;

    for (n = 1; n != PICTURES; ++n) {
        at = n >= PIC_CRATE ? SPR_CRATE + (uint16_t)(n - PIC_CRATE) * SPR_SIZE : SPR_FIRST + (uint16_t)n * SPR_SIZE;
        copy_in(sprite, PAGE_ORIG, at - 0x5E00, SPR_SIZE);
        copy_in(plain, BANK_CAST * 2, (uint16_t)(n - 1) * PLAIN, PLAIN);
        for (s = sprite, p = plain, line = LINES; line; --line, s += 6)
            for (col = 0; col != 3; ++col) {
                bits = s[2 - col];
                mask = s[col == 0 ? 3 : col == 1 ? 5 : 4];
                for (bit = 4; bit; --bit) {
                    v = bits & 0x80 ? 0xF0 : mask & 0x80 ? 0 : 0x10;
                    v |= bits & 0x40 ? 0x0F : mask & 0x40 ? 0 : 0x01;
                    *p++ ^= v;
                    bits <<= 2;
                    mask <<= 2;
                }
            }
        memset(patterns, 0, PATTERNS);
        for (p = plain, line = 0; line != LINES; ++line, p += 12) {
            uint8_t *to = patterns + (line >= 16 ? 256 - 128 : 0) + ((uint16_t)line << 3);

            memcpy(to, p, 8);
            memcpy(to + 128, p + 8, 4);
        }
        ZXN_WRITE_MMU0(PAGE_CAST + (n >> 4));
        memcpy(WIN0 + ((uint16_t)(n & 15) << 9), patterns, PATTERNS);
    }
}

/* A tile that hides the things has the upper 128 indexes: the same colours, in front. */
static void tiles(void)
{
    const uint8_t *run = flag_runs;
    uint8_t set, k, n, i, *p;
    uint8_t t;

    for (set = 0; set != 2; ++set) {
        t = 0;
        for (k = 8; k; --k, run += 2) {
            n = run[0];
            do {
                if (run[1] & F_HIDES) {
                    ZXN_WRITE_MMU0((set ? PAGE_TILES_1 : PAGE_TILES_0) + (t >> 7));
                    p = WIN0 + ((uint16_t)(t & 127) << 6);
                    for (i = 64; i; --i)
                        *p++ |= 0x80;
                }
                ++t;
            } while (--n);
        }
    }
}

/* The letters in the colours that every level has for the panel: 1 to 14 are 104 to 117, the
 * paper and the shadow are 118. All of them are in front of the things. */
static void letters(void)
{
    uint8_t *p = WIN0, v;
    uint16_t n;

    ZXN_WRITE_MMU0(PAGE_FONT);
    for (n = LETTERS * 64; n; --n) {
        v = *p;
        *p++ = (v && v != 15 ? 103 + v : 118) | 0x80;
    }
}

/* A third of the light, for a map behind words. RRRGGGBB, then the low bit of blue. */
static uint16_t darker(uint16_t c)
{
    uint8_t v = (uint8_t)c, r = v >> 5, g = v >> 2 & 7, b = v & 3;

    r = r > 5 ? 2 : r > 2;
    g = g > 5 ? 2 : g > 2;
    return (uint8_t)(r << 5 | g << 2 | (b == 3)) | (b == 2 ? 0x100 : 0);
}

void palette_set(uint8_t dark)
{
    const uint16_t *from = colours + (uint16_t)(st.level < 4 ? st.level : 3) * COLOURS;
    uint8_t n;

    for (n = 0; n != COLOURS; ++n)
        shown[n] = dark && n < WORDS_FIRST ? darker(from[n]) : from[n];
    colours_put(RPC_SELECT_LAYER_2_PALETTE_0, 0, (const uint8_t *)shown, COLOURS);
    if (!dark)
        for (n = 0; n != COLOURS; ++n)
            shown[n] |= 0x8000;
    colours_put(RPC_SELECT_LAYER_2_PALETTE_0, COLOURS, (const uint8_t *)shown, COLOURS);
}

void view_start(void)
{
    sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_1, 0, (uint8_t *)colours, COLOURS);
    sp_pal_9bit_save(RPC_SELECT_SPRITES_PALETTE_1, 0, (uint8_t *)(colours + COLOURS), COLOURS);
    sp_pal_9bit_save(RPC_SELECT_TILEMAP_PALETTE_1, 0, (uint8_t *)(colours + 2 * COLOURS), COLOURS);
    sp_pal_9bit_save(RPC_SELECT_ULA_PALETTE_1, 0, (uint8_t *)(colours + 3 * COLOURS), COLOURS);
    colours_put(RPC_SELECT_SPRITES_PALETTE_0, 0, (const uint8_t *)cast_colours, 0);
    cast();
    tiles();
    letters();
    things_none();
    show = shows + 1;
    things_none();
    show = shows;
    ZXN_NEXTREG(0x4B, 0);           /* sprites: pixel 0 is nothing */
    ZXN_NEXTREG(0x43, 0);           /* the first palettes show */
    ZXN_NEXTREG(0x70, 0);           /* Layer 2: 256 x 192, from its left edge */
    ZXN_NEXTREG(0x16, 0);
    ZXN_NEXTREG(0x71, 0);
    ZXN_NEXTREG(0x1C, 1);           /* all of it, */
    ZXN_NEXTREG(0x18, 0);
    ZXN_NEXTREG(0x18, 255);
    ZXN_NEXTREG(0x18, 0);
    ZXN_NEXTREG(0x18, 191);
    ZXN_NEXTREG(0x69, 0x80);        /* and on */
    /* Sprites on, 0 in front. The words, then the sprites, then Layer 2. */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | 0x40 | RSLS_LAYER_PRIORITY_USL);
}
