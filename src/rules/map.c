/* The map: submaps, the ways between them, and what stands in them. */
#include <string.h>
#include "inside.h"

#define KINDS 0xD31C
#define LEVELS 0xE4AE
#define LEVEL_SIZE 11
#define BLOCKS 0xC31C
#define NOWHERE 0xFFFF

uint16_t orig_word(uint16_t a)
{
    const uint8_t *p = ORIG(a);

    return p[0] | (uint16_t)p[1] << 8;
}

static uint16_t mark_number(uint16_t mark)
{
    uint16_t n = mark - MARKS_FIRST, q = 0, d = 5 << 8;

    /* A division by 5. */
    do {
        q <<= 1;
        if (n >= d) {
            n -= d;
            ++q;
        }
        d >>= 1;
    } while (d >= 5);
    return q;
}

uint8_t mark_used(uint16_t mark)
{
    uint16_t n = mark_number(mark);

    return done[n >> 3] >> (n & 7) & 1;
}

void mark_use(uint16_t mark)
{
    uint16_t n = mark_number(mark);

    done[n >> 3] |= 1 << (n & 7);
}

static void map_build(void)
{
    const uint8_t *id = ORIG(st.blocks + ((uint16_t)(st.row & 0xFC) << 1)), *b;
    uint8_t *to = cells;
    uint8_t row, col;

    for (row = ROWS / 4; row; --row) {
        for (col = COLS / 4; col; --col) {
            b = ORIG(BLOCKS + ((uint16_t)*id++ << 4));
            memcpy(to, b, 4);
            memcpy(to + COLS, b + 4, 4);
            memcpy(to + 2 * COLS, b + 8, 4);
            memcpy(to + 3 * COLS, b + 12, 4);
            to += 4;
        }
        to += 3 * COLS;
    }
}

static uint8_t pic_of(uint16_t a)
{
    uint8_t n = 0;

    if (a < 0x8383)
        return a == 0x7080 ? PIC_JEWEL : a ? PIC_CRATE : 0;
    for (a -= 0x8383; a >= 126; a -= 126)
        ++n;
    return n;
}

/* Where a mark of the submap goes, or 0. */
static thing_t *slot_for(uint16_t mark, uint8_t kind, uint8_t flags)
{
    thing_t *t;
    uint8_t n = 5;

    if (flags & 2) {
        t = &st.t[BLOCK];
        n = 1;
    } else if (kind < 0x10) {
        for (n = 3, t = &st.t[BIG]; n; --n, ++t)
            if (t->n && t->mark == mark)
                return 0;
        n = 3;
        t = &st.t[BIG];
    } else {
        t = &st.t[SMALL];
    }
    do {
        if (!t->n)
            return t;
        ++t;
    } while (--n);
    return 0;
}

/* Makes the thing of mark m, which is at address `mark`. */
static void thing_make(thing_t *t, const uint8_t *m, uint16_t mark, uint8_t kind)
{
    const uint8_t *k = ORIG(KINDS + ((uint16_t)kind << 3));
    uint8_t row = (m[0] & 0xF8) - st.row;
    uint16_t y;

    memset(t, 0, sizeof(*t));
    t->n = kind;
    t->x = t->x0 = m[3] & 0xF8;
    y = (uint16_t)(uint8_t)(row + (m[3] & 7)) << 3;
    if (!(m[2] & 2))
        y += 3;
    t->y = t->y0 = y;
    t->w = k[0];
    t->h = k[1];
    t->seq = k[2] | (uint16_t)k[3] << 8;
    t->path0 = k[4] | (uint16_t)k[5] << 8;
    if (kind < 0x18)
        t->base = t->pic = pic_of(t->seq);
    t->mark = mark;
    t->flags = m[2];
    if (m[2] & 4)
        t->n |= N_LIVE;
    t->trig_x = m[4] & 0xF8;
    t->wait = m[4] << 5;
    t->trig_y = ((uint16_t)(uint8_t)(row + (m[4] & 7)) << 3) + 3;
}

/* The things of the marks in rows from to from + count - 1. */
static void spawn(uint8_t from, uint8_t count)
{
    uint16_t mark = st.marks;
    const uint8_t *m;
    uint8_t to = from + count, kind;
    thing_t *t;

    for (m = ORIG(mark); m[0] != 0xFF && m[0] < from; m += 5)
        mark += 5;
    for (; m[0] != 0xFF && m[0] < to; m += 5, mark += 5) {
        if (mark_used(mark))
            continue;
        kind = m[1] & 0x7F;
        t = slot_for(mark, kind, m[2]);
        if (t)
            thing_make(t, m, mark, kind);
    }
}

static void flags_load(void)
{
    const uint8_t *p = flag_runs + (st.set ? 16 : 0);
    uint8_t *to = cell_flags;
    uint8_t k;

    for (k = 8; k; --k) {
        memset(to, p[1], p[0]);
        to += p[0];
        p += 2;
    }
}

void submap_enter(uint16_t submap, uint8_t row)
{
    const uint8_t *s = ORIG(submap);
    thing_t *t;

    st.submap = submap;
    st.row = row;
    st.leaves = 0;
    st.set = s[0] != 0;
    st.blocks = s[1] | (uint16_t)s[2] << 8;
    st.ways = s[3] | (uint16_t)s[4] << 8;
    st.marks = s[5] | (uint16_t)s[6] << 8;
    flags_load();
    map_build();
    for (t = st.t; t != st.t + THINGS; ++t)
        if (t->n != N_RICK)
            t->n = 0;
    st.blast = 0;
    st.stick = 0;
    spawn(row + 8, 24);
    spawn(row, 8);
    spawn(row + 32, 8);
    st.save_crawls = st.crawls;
    st.save_x = st.t[RICK].x;
    st.save_y = st.t[RICK].y;
    st.save_face = st.t[RICK].face;
    st.save_row = row;
}

/* Back to where he came into the submap. */
static void again(void)
{
    st.y_low = 0;
    st.vy = 0;
    st.dir = st.climbs = st.jumps = st.step = st.trigger = st.crawled = st.stick_heard = 0;
    st.leaves = st.leaves_to = st.stick = st.stick_x = 0;
    st.stick_y = 0;
    st.shoots = st.falls = st.dead = st.fall_x = st.timed = 0;
    st.crawls = st.save_crawls;
    st.t[RICK].x = st.save_x;
    st.t[RICK].y = st.save_y;
    st.t[RICK].face = st.save_face;
    submap_enter(st.submap, st.save_row);
}

void rules_begin(void)
{
    st.t[RICK].n = N_RICK;
    st.bullets = st.bombs = 6;
    again();
}

void rules_new(void)
{
    uint16_t seed = st.seed, low = st.clock_low, high = st.clock_high;
    uint8_t time = st.bonus_time;

    memset(&st, 0, sizeof(st));
    memset(done, 0, sizeof(done));
    st.seed = seed;
    st.clock_low = low;
    st.clock_high = high;
    st.bonus_time = time;
    st.lives = st.bullets = st.bombs = 6;
    st.t[RICK].w = 24;
    st.t[RICK].h = 21;
}

void rules_level(void)
{
    const uint8_t *l = ORIG(LEVELS + LEVEL_SIZE * st.level);

    st.t[RICK].x = l[5];
    st.t[RICK].y = l[6] | (uint16_t)l[7] << 8;
    submap_enter(l[8] | (uint16_t)l[9] << 8, l[10]);
}

/* He went out at a side: the submap that is there. */
static uint8_t leave(void)
{
    const uint8_t *w = ORIG(st.ways);
    uint8_t row = st.row + ((uint8_t)st.t[RICK].y >> 3);
    uint8_t bonus[5];
    uint16_t to;

    for (; w[0] != 0xFF; w += 5) {
        if (w[0] != st.leaves_to || (uint8_t)(row - w[1]) >= 3)
            continue;
        to = w[2] | (uint16_t)w[3] << 8;
        if (to != NOWHERE) {
            submap_enter(to, st.row - (uint8_t)(w[1] - w[4]));
            return EV_SUBMAP;
        }
        st.bullets = st.bombs = 6;
        if (++st.level < 4)
            return EV_LEVEL;
        memset(bonus, 0, 5);
        bonus[0] = st.lives + 1;
        score_add(bonus);
        st.won = 1;
        return EV_WON;
    }
    return EV_NONE;
}

static void bonus_pass(void)
{
    uint8_t *p, i;

    if (!st.timed || --st.bonus_time)
        return;
    st.bonus_time = 30;
    for (i = 0, p = st.bonus; !*p; ++p)
        if (++i == 5)
            return;
    /* It goes down by ten. */
    for (p = st.bonus + 3; !*p; --p)
        *p = 9;
    --*p;
}

uint8_t rules_pass(uint8_t keys)
{
    uint8_t y;

    things_pass(keys);
    bonus_pass();
    if (st.dead) {
        if (!--st.lives)
            return EV_OVER;
        rules_begin();
        return EV_AGAIN;
    }
    if (st.leaves)
        return leave();
    if (!st.falls) {
        y = (uint8_t)st.t[RICK].y;
        if (y >= 0xCC)
            return EV_DOWN;
        if (y < 0x60)
            return EV_UP;
    }
    return EV_NONE;
}

void rules_scroll(uint8_t event)
{
    thing_t *t;
    uint16_t by = event == EV_DOWN ? (uint16_t)-32 : 32, y;

    for (t = st.t; t != st.t + THINGS; ++t) {
        if (!t->n)
            continue;
        t->y0 += by;
        t->trig_y += by;
        y = t->y + by;
        if (event == EV_DOWN ? y >> 15 : (y >= 0x100 && (uint8_t)y >= 0x2C))
            t->n = 0;
        else
            t->y = y;
    }
    st.row += event == EV_DOWN ? 4 : -4;
}

void rules_scrolled(uint8_t event)
{
    map_build();
    spawn(event == EV_DOWN ? st.row + 32 : st.row, 8);
}
