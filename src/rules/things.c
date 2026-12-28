/* Everything but Rick: one pass of each, and what a bullet, a bomb and an item do. */
#include <string.h>
#include "inside.h"

uint16_t new_y;
uint8_t new_low;

static const uint8_t blast_pics[5] = { 13, 14, 15, 14, 13 };

void score_add(const uint8_t *digits)
{
    uint8_t i, d, more = 0;

    for (i = 5; i; --i) {
        d = st.score[i] + digits[i - 1] + more;
        more = d >= 10;
        st.score[i] = more ? d - 10 : d;
    }
    if (more && ++st.score[0] == 10)
        st.score[0] = 0;
}

/* The place of a thing after its speed, in new_y and new_low. */
uint8_t fall(thing_t *t)
{
    uint16_t sum = (uint16_t)t->y_low + (uint8_t)t->vy;

    new_low = (uint8_t)sum;
    new_y = t->y + (t->vy >> 8) + (sum >> 8);
    if (t->vy & 0x8000)
        new_y -= 256;
    return new_y >> 8;
}

static void bullet_pass(thing_t *b)
{
    uint8_t x = b->x + st.bullet_dx;

    if (st.bullet_dx & 0x80) {
        if (b->x < (uint8_t)-st.bullet_dx) {
            b->n = 0;
            return;
        }
        b->x = st.bullet_x = x;
    } else {
        if (x < b->x || x >= 0xE8) {
            b->n = 0;
            return;
        }
        b->x = x;
        st.bullet_x = x + 23;
    }
    st.bullet_y = b->y + 5;
    if (bullet_stops())
        b->n = 0;
}

static void bomb_pass(thing_t *b)
{
    uint8_t t = --st.bomb_time;

    if (!t) {
        b->n = 0;
        st.blast = 0;
        return;
    }
    if (t == 20)
        sound(2);
    if (t >= 20) {
        b->face = t & 1;
        b->pic = 11;
    } else {
        st.blast_x = b->x + 12;
        st.blast_y = b->y + 10;
        st.blast = 0xFF;
        b->pic = blast_pics[t >> 2];
    }
    if (st.blast && t >= 4 && in_blast(&st.t[RICK]))
        rick_dies();
}

/* A crate of bullets or of bombs. A shot, the stick or a bomb blows it up. */
static void crate_pass(thing_t *t)
{
    if (t->n & N_LIVE) {
        if (++t->a >= 10)
            t->n = 0;
        else
            t->pic = blast_pics[t->a >> 1];
        return;
    }
    if (touches_rick(t)) {
        sound(8);
        if (t->n == 0x10)
            st.bombs = 6;
        else
            st.bullets = 6;
        t->n = 0;
        mark_use(t->mark);
        return;
    }
    if (st.stick && has_point(t, st.stick_x, (uint8_t)st.stick_y)) {
        ;
    } else if (st.t[BULLET].n && has_point(t, st.bullet_x, st.bullet_y)) {
        st.t[BULLET].n = 0;
    } else if (!st.blast || !in_blast(t)) {
        return;
    }
    t->n |= N_LIVE;
    t->a = 0;
    mark_use(t->mark);
}

static void item_pass(thing_t *t)
{
    static const uint8_t worth[5] = { 0, 0, 5, 0, 0 };

    if (!touches_rick(t))
        return;
    sound(9);
    t->n = 0;
    score_add(worth);
    mark_use(t->mark);
}

/* The two ends of a stretch with a bonus for speed. */
static void clock_pass(thing_t *t)
{
    static const uint8_t start[5] = { 0, 2, 0, 0, 0 };

    t->pic = 0;
    if (t->n == 0x17 && !st.timed)
        return;
    if (!in_trigger(t, st.t[RICK].x + 12, (uint8_t)(st.t[RICK].y + 10)))
        return;
    if (t->n == 0x16) {
        st.timed = 0xFF;
        memcpy(st.bonus, start, 5);
        sound(10);
    } else {
        st.timed = 0;
        score_add(st.bonus);
        tune(7);
    }
    t->n = 0;
}

void things_pass(uint8_t keys)
{
    thing_t *t = st.t;
    uint8_t i, n;

    for (i = 0; i != THINGS; ++i, ++t) {
        if (!t->n)
            continue;
        n = t->n & 0x7F;
        if (n == N_FALLING)
            faller_pass(t);
        else if (n >= 0x18)
            trap_pass(t);
        else if (n == N_RICK)
            rick_pass(keys);
        else if (n == N_BULLET)
            bullet_pass(t);
        else if (n == N_BOMB)
            bomb_pass(t);
        else if (n < 0x10) {
            n = (n - 4) % 3;
            if (n == 2)
                climber_pass(t);
            else
                walker_pass(t, n);
        } else if (n < 0x12)
            crate_pass(t);
        else if (n < 0x16)
            item_pass(t);
        else
            clock_pass(t);
    }
}
