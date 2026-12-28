/* Enemies on foot. One kind walks to and fro, one turns to him, one also climbs. */
#include "inside.h"

#define VY_MAX 0x800
#define GRAVITY 0x80
#define WAIT 20                     /* passes that the stick stops an enemy for */

/* The picture of a step: 0, 1, 0, 2. */
#define STEP(n) ((n) & 1 ? ((n) & 2 ? 2 : 1) : 0)

static uint8_t rnd(uint8_t a)
{
    uint32_t sum = (uint32_t)(uint16_t)(st.seed + st.clock_low) + 13;
    uint16_t hl = (uint16_t)sum + st.clock_high + (uint16_t)(sum >> 16);

    a ^= (uint8_t)hl ^ (uint8_t)(st.clock_high >> 8) ^ (uint8_t)st.clock_high ^ (uint8_t)(hl >> 8);
    st.seed = (hl & 0xFF00) | a;
    return a;
}

static void killed(thing_t *t)
{
    static const uint8_t worth[5] = { 0, 0, 0, 5, 0 };

    sound(11);
    t->n = N_FALLING;
    t->vy = 0xFC00;
    score_add(worth);
    if (t->flags & 1)
        mark_use(t->mark);
    t->a = t->x < 0x80 ? 3 : (uint8_t)-3;
}

static uint8_t trap_hits(thing_t *t)
{
    thing_t *o = &st.t[SMALL];
    uint8_t i;

    if (st.t[BLOCK].n && touches(&st.t[BLOCK], t->x, t->y))
        return 1;
    for (i = 5; i; --i, ++o)
        if (o->n & N_LIVE && touches(o, t->x, t->y))
            return 1;
    return 0;
}

static uint8_t bullet_hits(thing_t *t)
{
    thing_t *b = &st.t[BULLET];

    if (!b->n || !has_point(t, st.bullet_dx & 0x80 ? b->x : b->x + 24, b->y))
        return 0;
    b->n = 0;
    return 1;
}

static void accelerate(thing_t *t)
{
    t->vy += GRAVITY;
    if (t->vy >= VY_MAX)
        t->vy = VY_MAX;
}

/* One step of `by` to the side. Returns 0 at the edge of the screen. */
static uint8_t beside(const thing_t *t, uint8_t by, uint8_t *x)
{
    *x = t->x + by;
    if (by & 0x80)
        return *x < t->x;
    return *x >= t->x && *x < 0xE8;
}

static void walk_a_pass(thing_t *t, uint8_t hunts)
{
    uint8_t f, x;

    if (fall(t) && (uint8_t)new_y >= 0x2D) {
        t->n = 0;
        return;
    }
    f = env(t->x, new_y);
    if (!(f & (F_VERT | F_SOLID | F_SPRING | F_WAYUP))) {
        if (f & F_LETHAL) {
            killed(t);
            return;
        }
        t->y = new_y;
        t->y_low = new_low;
        accelerate(t);
        if (touches_rick(t))
            rick_dies();
        else
            t->pic = t->base + 1;
        return;
    }
    t->face = t->a >> 7;
    t->pic = t->base + STEP(t->x >> 2);
    t->vy = 0x80;
    t->y = (t->y & 0xFFF8) | 3;
    if (t->wait) {
        --t->wait;
        if (touches_rick(t))
            rick_dies();
        return;
    }
    if (!t->a)
        t->a = 2;
    if (beside(t, t->a, &x)) {
        f = env(x, t->y);
        if (!(f & (F_VERT | F_SOLID | F_SPRING | F_WAYUP))) {
            if (f & F_LETHAL) {
                killed(t);
                return;
            }
            t->x = x;
            if (touches_rick(t))
                rick_dies();
            if (hunts) {
                if ((x & 0x1E) == 0x10)
                    t->a = st.t[RICK].x < x ? (uint8_t)-2 : 2;
                return;
            }
            if (++t->b < t->trig_x >> 1)
                return;
        }
    }
    t->b = 0;
    t->a = -t->a;
}

void walker_pass(thing_t *t, uint8_t hunts)
{
    walk_a_pass(t, hunts);
    if (trap_hits(t) || bullet_hits(t) || (st.blast && in_blast(t))) {
        killed(t);
        return;
    }
    if (st.stick && has_point(t, st.stick_x, st.stick_y))
        t->wait = WAIT;
}

/* Along a ladder, to him. Returns 1 when he is off it. */
static uint8_t climbs(thing_t *t)
{
    uint16_t to = st.t[RICK].y & 0xFFFE, y = t->y & 0xFFFE;
    uint8_t f, x, up;

    if (t->wait)
        return 0;
    t->pic = t->base + 4;
    t->face = ((uint8_t)t->y ^ t->x) & 4 ? 0xFF : 0;
    if (to != y) {
        up = to < y;
        y = up ? y - 2 : y + 2;
        if (y >= 0x200 || (y >= 0x100 && (uint8_t)y >= 0x2A)) {
            /* The original pulls a wrong address from the stack here and crashes. */
            t->n = 0;
            return 0;
        }
        f = env(t->x, y);
        if (!(f & (F_SOLID | F_SPRING | F_WAYUP))) {
            t->y = y;
            if (f & (F_VERT | F_CLIMB))
                return 0;
            t->a = 0;
            return 1;
        }
        if (!up) {
            t->a = 0;
            return 1;
        }
        y = t->y;
    }
    t->b = st.t[RICK].x >= t->x ? 2 : (uint8_t)-2;
    x = t->x + t->b;
    f = env(x, y);
    if (f & (F_SOLID | F_SPRING | F_WAYUP))
        return 0;
    if (f & F_LETHAL) {
        killed(t);
        return 0;
    }
    t->x = x;
    if (f & (F_VERT | F_CLIMB))
        return 0;
    t->a = 0;
    return 1;
}

static void climb_a_pass(thing_t *t)
{
    uint8_t f, x;

    if (st.blast && in_blast(t)) {
        killed(t);
        return;
    }
    if (st.stick && has_point(t, st.stick_x, st.stick_y))
        t->wait = WAIT;
    if (t->wait)
        --t->wait;
    if (t->a && !climbs(t))
        return;

    fall(t);
    f = env(t->x, new_y);
    if (!(f & (F_SOLID | F_SPRING | F_WAYUP))) {
        if (f & F_LETHAL) {
            killed(t);
            return;
        }
        if (new_y >> 8 && (uint8_t)new_y >= 0x2A) {
            t->n = 0;
            return;
        }
        if (!(f & F_VERT)) {
            t->y = new_y;
            t->y_low = new_low;
            accelerate(t);
            t->face = t->b >> 7;
            t->pic = t->base + 1;
            return;
        }
        if ((t->x & 7) == 4 && new_y < st.t[RICK].y) {
            t->a = 1;
            return;
        }
    }
    t->y = (t->y & 0xFFF8) | 3;
    t->vy = 0x100;
    if (t->wait)
        return;
    if (f & F_CLIMB && (t->x & 14) == 4 && st.t[RICK].y < t->y) {
        t->a = 1;
        return;
    }
    t->face = t->b >> 7;
    t->pic = t->base + STEP(t->x >> 1);
    if (beside(t, t->b ? t->b : 2, &x) &&
        !(env(x, t->y) & (F_VERT | F_SOLID | F_SPRING | F_WAYUP))) {
        t->x = x;
        if ((x & 0x1E) == 8)
            t->b = rnd(8) & 1 ? (uint8_t)-2 : 2;
        return;
    }
    t->b = t->b ? -t->b : 2;
}

void climber_pass(thing_t *t)
{
    climb_a_pass(t);
    if (touches_rick(t))
        rick_dies();
    if (trap_hits(t) || bullet_hits(t))
        killed(t);
}

/* Out of the picture, turning over. */
void faller_pass(thing_t *t)
{
    uint8_t x;

    t->b = ~t->b;
    t->face = t->b >> 7;
    t->pic = t->base + 3;
    if (fall(t)) {
        t->n = 0;
        return;
    }
    t->y = new_y;
    t->y_low = new_low;
    t->vy += GRAVITY;
    x = t->x + t->a;
    if (t->a & 0x80)
        t->x = x < t->x ? x : 0;
    else
        t->x = x >= t->x ? x : 0xE8;
}
