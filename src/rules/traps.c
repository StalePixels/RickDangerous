/* Traps: they wait for a thing to come to a place, then go along a path of moves. A block is
 * one too. The pictures of a trap are a list, with 0 for none and 0xFF at its end. */
#include "inside.h"

#define PATH_ENDS 0xFF

static void wake(thing_t *t)
{
    t->n &= 0x7F;
    if (t->flags & 8)
        t->n |= N_LIVE;
    t->a = 1;
    t->b = 0;
    t->path = t->path0;
    sound(3);
}

/* It waits. What wakes it is in its flags. */
static void waits(thing_t *t)
{
    const thing_t *r = &st.t[RICK];

    if (st.falls)
        return;
    if (t->flags & 0x80 && in_trigger(t, r->x + 12, (uint8_t)(r->y + 10))) {
        wake(t);
    } else if (t->flags & 0x40 && st.stick && in_trigger(t, st.stick_x, st.stick_y)) {
        wake(t);
    } else if (t->flags & 0x20 && st.t[BULLET].n && in_trigger(t, st.bullet_x, st.bullet_y)) {
        st.t[BULLET].n = 0;
        wake(t);
    } else if (t->flags & 0x10 && st.blast && in_trigger(t, st.blast_x, st.blast_y)) {
        wake(t);
    }
}

/* A move along the path. Returns 0 at its end, or at the edge of the screen. */
static uint8_t goes(thing_t *t)
{
    const uint8_t *p = ORIG(t->path);
    uint8_t x;
    uint16_t y;

    while (t->b >= p[0]) {
        p += 3;
        if (p[0] == PATH_ENDS)
            return 0;
        t->path += 3;
        t->b = 0;
    }
    ++t->b;
    x = t->x + p[1];
    if (p[1] & 0x80 ? x >= t->x : (x < t->x || x >= 0xE8))
        return 0;
    t->x = x;
    y = t->y + p[2];
    if (p[2] & 0x80)
        y -= 256;
    if (y >= 0x200 || (y >= 0x100 && (uint8_t)y >= 0x2A))
        return 0;
    t->y = y;
    return 1;
}

static void trap_goes(thing_t *t)
{
    const uint8_t *seq = ORIG(t->seq);
    uint8_t v;

    for (;;) {
        v = seq[t->a];
        if (v == 0xFF)
            v = seq[0];
        t->pic = v & 0x7F;
        if (v)
            t->face = v >> 7;
        if (!t->a) {
            waits(t);
            return;
        }
        if (seq[t->a] == 0xFF || seq[++t->a] == 0xFF)
            t->a = 1;
        if (goes(t))
            return;
        /* It is over, or it goes back to its place and waits again. */
        if (!st.falls && t->flags & 1) {
            t->n = 0;
            return;
        }
        t->n &= 0x7F;
        if (t->flags & 4)
            t->n |= N_LIVE;
        t->a = 0;
        t->x = t->x0;
        t->y = t->y0;
    }
}

void trap_pass(thing_t *t)
{
    trap_goes(t);
    if (t->n & N_LIVE && touches_rick(t))
        rick_dies();
}
