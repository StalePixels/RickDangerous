/* The things as hardware sprites. A picture of the cast is 24 x 21 pixels, in 4 patterns of
 * 16 x 16 with 4 bits a pixel. The lowest sprite is in front: the last thing of the rules. */
#include <string.h>
#include "view.h"
#include "bank.h"

#define HIDDEN 0x40                 /* a sprite of five bytes that does not show */
#define NOBODY 0xFF

extern const uint8_t cast_group[PICTURES];      /* tables.c */

BANK_ARRAY(uint8_t, slot_pic, SLOTS);       /* the picture in each slot of pattern memory */
BANK_ARRAY(uint8_t, slot_age, SLOTS);       /* passes since it was in use */
BANK_ARRAY(uint8_t, was_n, THINGS);
BANK_ARRAY(uint8_t, was_x, THINGS);
BANK_ARRAY(uint16_t, was_y, THINGS);

void things_new(void)
{
    memset(was_n, 0, THINGS);
}

/* The slot of a picture. A new one takes the slot that is not in use for the longest. */
static uint8_t slot(uint8_t pic)
{
    uint8_t n, best = 0, age = 0;

    for (n = 0; n != SLOTS; ++n) {
        if (slot_pic[n] == pic) {
            slot_age[n] = 0;
            return n;
        }
        if (slot_age[n] > age) {
            age = slot_age[n];
            best = n;
        }
    }
    if (show->uploads == UPLOADS)
        return NOBODY;
    slot_pic[best] = pic;
    slot_age[best] = 0;
    show->upload_slot[show->uploads] = best;
    show->upload_pic[show->uploads++] = pic;
    return best;
}

/* Four sprites at x, y of the display. y can be out of it. */
static void place(sprite_t *s, uint8_t x, uint16_t y, uint8_t first, uint8_t flags)
{
    uint16_t left = (uint16_t)x + 32, right = left + 16, swap;
    uint8_t n, p = first << 1;

    if (flags & 8) {
        /* The mirror is around the middle of 24 pixels, and the patterns have 32. */
        swap = left - 8;
        left += 8;
        right = swap;
    }
    for (n = 0; n != 4; ++n, ++s) {
        s->x = n & 1 ? right : left;
        s->y = (uint8_t)y;
        s->flags = flags | (uint8_t)((n & 1 ? right : left) >> 8 & 1);
        s->pattern = 0xC0 | (p + (n >> 1));
        s->high = 0x80 | (n & 1 ? 0x40 : 0) | (uint8_t)(y >> 8 & 1);
        if (n == 1)
            y += 16;
    }
}

static void hide(sprite_t *s)
{
    s[0].pattern = s[1].pattern = s[2].pattern = s[3].pattern = HIDDEN;
}

static void begin(void)
{
    uint8_t n;

    show->uploads = 0;
    show->once = 0;
    for (n = 0; n != SLOTS; ++n)
        if (slot_age[n] != 255)
            ++slot_age[n];
}

void things_none(void)
{
    uint8_t n;

    begin();
    for (n = 0; n != SPRITES; n += 4) {
        hide(show->half + n);
        hide(show->full + n);
    }
}

void things_show(void)
{
    const thing_t *t = st.t;
    uint8_t n, s, k, flags, x, d;
    uint16_t y, dy;

    begin();
    for (n = 0; n != THINGS; ++n, ++t) {
        s = (THINGS - 1 - n) << 2;
        k = t->n && t->pic && t->y < 320 ? slot(t->pic) : NOBODY;
        if (k == NOBODY) {
            hide(show->half + s);
            hide(show->full + s);
            was_n[n] = 0;
            continue;
        }
        flags = cast_group[t->pic] | (t->face & 1 ? 8 : 0);
        x = t->x;
        y = t->y;
        /* Half way, when it is the same thing and did not jump. */
        if (was_n[n]) {
            d = x - was_x[n];
            if (d < 24 || d > 232)
                x = was_x[n] + (uint8_t)((int8_t)d >> 1);
            dy = y - was_y[n];
            if (dy < 24 || dy > (uint16_t)-24)
                y = was_y[n] + (uint16_t)((int16_t)dy >> 1);
        }
        place(show->half + s, x, y - 32, k, flags);
        place(show->full + s, t->x, t->y - 32, k, flags);
        was_n[n] = 1;
        was_x[n] = t->x;
        was_y[n] = t->y;
    }
}

/* The things as they are, 8 lines on. */
void things_slide(uint8_t down)
{
    const show_t *old = show == shows ? shows + 1 : shows;
    uint16_t by = down ? (uint16_t)-8 : 8, y;
    sprite_t *s;
    uint8_t n;

    show->uploads = 0;
    show->once = 1;
    memcpy(show->full, old->full, sizeof show->full);
    for (n = SPRITES, s = show->full; n; --n, ++s) {
        y = (s->y | (uint16_t)(s->high & 1) << 8) + by;
        s->y = (uint8_t)y;
        s->high = (s->high & 0xFE) | (uint8_t)(y >> 8 & 1);
    }
    memcpy(show->half, show->full, sizeof show->half);
    for (n = 0; n != THINGS; ++n)
        was_y[n] += by;
}
