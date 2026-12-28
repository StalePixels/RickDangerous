/* What is at a place: cells of the map, and things that touch. */
#include "inside.h"

uint8_t env_top;

static uint8_t hit_block(uint8_t f, uint8_t x, uint16_t y)
{
    if (!(f & F_SOLID) && st.t[BLOCK].n && touches(&st.t[BLOCK], x, y))
        f |= F_SOLID;
    return f;
}

/* The flags of the cells under a body. Sides count for less than the middle, and what
 * holds him up counts in the lowest row only. */
static uint8_t body(const uint8_t *c, uint8_t x, uint8_t rows)
{
    uint8_t f = 0;

    if (x & 7) {
        do {
            f |= (cell_flags[c[0]] | cell_flags[c[2]]) & 0x6D;
            f |= cell_flags[c[1]] & 0x6F;
            c += COLS;
        } while (--rows);
        return f | ((cell_flags[c[0]] | cell_flags[c[2]]) & 0x7D) | cell_flags[c[1]];
    }
    do {
        f |= (cell_flags[c[0]] | cell_flags[c[1]]) & 0x6F;
        c += COLS;
    } while (--rows);
    return f | cell_flags[c[0]] | cell_flags[c[1]];
}

static const uint8_t *cell(uint8_t x, uint16_t y)
{
    return cells + (((y & 0xFFF8) << 2) | (x >> 3));
}

uint8_t env(uint8_t x, uint16_t y)
{
    uint8_t x4 = x + 4;

    return hit_block(body(cell(x4, y), x4, y & 4 ? 3 : 2), x, y);
}

uint8_t env_low(uint8_t x, uint16_t y)
{
    uint8_t x4 = x + 4;
    const uint8_t *c = cell(x4, y);

    env_top = cell_flags[c[0]] | cell_flags[c[1]];
    if (x4 & 7)
        env_top |= cell_flags[c[2]];
    env_top &= 0xF0;
    return hit_block(body(c + COLS, x4, y & 4 ? 2 : 1), x, y);
}

uint8_t bullet_stops(void)
{
    if (cell_flags[*cell(st.bullet_x, st.bullet_y & 0xFF)] & F_SOLID)
        return 1;
    return st.t[BLOCK].n && has_point(&st.t[BLOCK], st.bullet_x, st.bullet_y);
}

/* A body at x, y and a thing. */
uint8_t touches(const thing_t *t, uint8_t x, uint16_t y)
{
    uint8_t right = t->x + t->w;

    if ((uint8_t)(x + 17) < t->x || right < (uint8_t)(x + 5))
        return 0;
    return (uint16_t)(y + 20) >= t->y && (uint16_t)(t->y + t->h - 1) >= y;
}

uint8_t touches_rick(const thing_t *t)
{
    const thing_t *r = &st.t[RICK];
    uint8_t right = t->x + t->w;
    uint16_t top = r->y;

    if (st.falls)
        return 0;
    if ((uint8_t)(r->x + 17) < t->x || right < (uint8_t)(r->x + 5))
        return 0;
    if ((uint16_t)(top + 20) < t->y)
        return 0;
    if (r->n == N_RICK && st.crawls)
        top += 8;
    return (uint16_t)(t->y + t->h - 1) >= top;
}

uint8_t has_point(const thing_t *t, uint8_t x, uint16_t y)
{
    uint8_t right = t->x + t->w;

    return t->x < x && right >= x && y >= t->y && (uint16_t)(t->y + t->h) >= y;
}

uint8_t in_blast(const thing_t *t)
{
    uint8_t left = st.t[BOMB].x, right = t->x + t->w, to;
    uint16_t top = st.t[BOMB].y;

    left = left < 4 ? 0 : left - 4;
    to = left > 0xDF ? 0xFF : left + 0x20;
    if (to < t->x || right < left)
        return 0;
    top -= 4;
    if (top & 0x8000)
        top = 0;
    return (uint16_t)(top + 0x1D) >= t->y && (uint16_t)(t->y + t->h) >= top;
}

uint8_t in_trigger(const thing_t *t, uint8_t x, uint16_t y)
{
    const uint8_t *k;
    uint8_t w;
    uint16_t right;

    if (t->trig_x >= x)
        return 0;
    k = ORIG(0xD322 + ((uint16_t)(t->n & 0x7F) << 3));
    w = k[0] << 3;
    right = (uint16_t)t->trig_x + w;
    if (right < 256 && (uint8_t)right < x)
        return 0;
    return y >= t->trig_y && (uint16_t)(t->trig_y + ((uint16_t)k[1] << 3)) >= y;
}
