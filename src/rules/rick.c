/* Rick: his controls, his moves and his pictures. */
#include "inside.h"

#define SPEED 2
#define EDGE 0xE8                   /* the first x that is out at the right */
#define GRAVITY 0x80
#define VY_MAX 0x800
#define VY_JUMP 0xFA80
#define VY_SPRING 0xF800
#define VY_OFF_LADDER 0xFD00
#define VY_GROUND 0x100

#define R (&st.t[RICK])

static const uint8_t walk_pics[4] = { 1, 2, 3, 2 };
static const uint8_t crawl_pics[4] = { 7, 7, 6, 6 };

/* The place after his speed. */
static void next_y(void)
{
    uint16_t sum = (uint16_t)st.y_low + (uint8_t)st.vy;

    new_low = (uint8_t)sum;
    new_y = R->y + (st.vy >> 8) + (sum >> 8);
    if (st.vy & 0x8000)
        new_y -= 256;
}

void rick_dies(void)
{
    if (st.falls)
        return;
    sound(11);
    st.falls = 0xFF;
    st.vy = 0xFC00;
    st.fall_x = R->x < 0x80 ? 3 : (uint8_t)-3;
}

static void falling(void)
{
    R->x += st.fall_x;
    next_y();
    if (new_y >> 8) {
        R->n = 0;
        st.dead = 0xFF;
        return;
    }
    R->y = new_y;
    st.y_low = new_low;
    st.vy += GRAVITY;
}

/* A step to the side. Returns 0 when he goes out of the submap. */
static uint8_t side(uint8_t keys, uint8_t *x)
{
    if ((keys & (K_LEFT | K_RIGHT)) == K_LEFT) {
        if (R->x < SPEED) {
            st.leaves = 0xFF;
            st.leaves_to = 0;
            R->x = 0xE4;
            return 0;
        }
        *x = R->x - SPEED;
        return 1;
    }
    *x = R->x + SPEED;
    if (*x >= EDGE) {
        st.leaves = 0xFF;
        st.leaves_to = 1;
        R->x = 2;
        return 0;
    }
    return 1;
}

static void walk(uint8_t keys)
{
    uint8_t x, f;

    if (!(keys & (K_LEFT | K_RIGHT))) {
        st.step = 0xFF;
        return;
    }
    st.dir = (keys & (K_LEFT | K_RIGHT)) == K_LEFT;
    if (!side(keys, &x))
        return;
    f = st.crawls ? env_low(x, R->y) : env(x, R->y);
    if (f & (F_SOLID | F_SPRING | F_WAYUP))
        return;
    R->x = x;
    if (f & F_LETHAL)
        rick_dies();
}

static void shoot(void)
{
    thing_t *b = &st.t[BULLET];

    st.shoots = 0xFF;
    if (st.trigger)
        return;
    st.trigger = 0xFF;
    if (b->n)
        return;
    if (!st.bullets) {
        sound(1);
        return;
    }
    --st.bullets;
    sound(0);
    b->n = N_BULLET;
    b->x = R->x;
    b->y = (uint8_t)(R->y + 6);
    b->pic = 5;
    b->face = st.dir;
    st.bullet_dx = st.dir ? (uint8_t)-8 : 8;
}

static void bomb(void)
{
    thing_t *b = &st.t[BOMB];

    if (b->n || !st.bombs)
        return;
    --st.bombs;
    b->n = N_BOMB;
    b->x = R->x;
    b->y = (uint8_t)R->y;
    st.bomb_time = 50;
}

/* Fire is down and he stands: his stick, his gun or a bomb. */
static void acts(uint8_t keys)
{
    if (keys & (K_LEFT | K_RIGHT)) {
        if (!st.stick_heard) {
            st.stick_heard = 0xFF;
            sound(3);
        }
        st.stick = 0xFF;
        st.stick_y = R->y + 14;
        st.dir = keys & K_RIGHT ? 0 : 1;
        st.stick_x = st.dir ? R->x : R->x + 23;
        return;
    }
    st.stick_heard = 0;
    if ((keys & (K_UP | K_DOWN)) == K_UP) {
        shoot();
        return;
    }
    st.trigger = 0;
    st.step = 0;
    if ((keys & (K_UP | K_DOWN)) == K_DOWN)
        bomb();
}

static void climb(uint8_t keys)
{
    uint8_t f, x, down = (keys & (K_UP | K_DOWN)) != K_UP;
    uint16_t y;

    if (!(keys & 15)) {
        st.step = 0;
        return;
    }
    if (keys & (K_UP | K_DOWN)) {
        y = down ? R->y + SPEED : R->y - SPEED;
        f = env(R->x, y);
        if (down && f & (F_SOLID | F_SPRING | F_WAYUP)) {
            st.climbs = 0;
            return;
        }
        if (!(f & (F_SOLID | F_SPRING | F_WAYUP)) || f & F_WAYUP) {
            R->y = y;
            if (f & F_LETHAL) {
                rick_dies();
                return;
            }
            if (!(f & (F_VERT | F_CLIMB))) {
                st.vy = down ? VY_GROUND : VY_OFF_LADDER;
                st.climbs = 0;
                return;
            }
        }
    }
    if (!(keys & (K_LEFT | K_RIGHT)) || !side(keys, &x))
        return;
    f = env(x, R->y);
    if (f & (F_SOLID | F_SPRING))
        return;
    R->x = x;
    if (f & F_LETHAL) {
        rick_dies();
        return;
    }
    if (f & (F_VERT | F_CLIMB))
        return;
    st.climbs = 0;
    if (keys & K_UP)
        st.vy = VY_OFF_LADDER;
}

static void move(uint8_t keys)
{
    uint8_t f, rises = st.vy >> 15, high;

    st.stick = 0;
    st.shoots = 0;
    if (st.falls) {
        falling();
        return;
    }
    if (st.climbs) {
        climb(keys);
        return;
    }
    st.jumps = 0;
    next_y();
    if (st.crawls) {
        f = env_low(R->x, new_y);
        if (!env_top)
            st.crawls = 0;
    } else {
        f = env(R->x, new_y);
    }

    if (!(f & (rises ? F_VERT | F_SOLID | F_SPRING : F_VERT | F_SOLID | F_SPRING | F_WAYUP))) {
        st.jumps = 0xFF;
        if (f & F_LETHAL) {
            rick_dies();
            return;
        }
        R->y = new_y;
        st.y_low = new_low;
        if (f & F_CLIMB && keys & (K_UP | K_DOWN)) {
            st.climbs = 0xFF;
            return;
        }
        st.vy += GRAVITY;
        if (!(st.vy & 0x8000) && st.vy >= VY_MAX)
            st.vy = VY_MAX;
        walk(keys);
        return;
    }
    st.y_low = 0;
    if (rises) {
        st.jumps = 0xFF;
        R->y &= 0xFFF8;
        st.vy = 0;
        sound(6);
        walk(keys);
        return;
    }
    R->y = (R->y & 0xFFF8) | 3;
    high = st.vy >> 8;
    if (f & F_SPRING && high >= 2) {
        st.vy = keys & K_UP ? VY_SPRING : 0xFE - st.vy;
        walk(keys);
        return;
    }
    st.vy = VY_GROUND;
    if (!st.crawled && keys & K_FIRE) {
        acts(keys);
        return;
    }
    if (keys & K_UP) {
        if (f & F_CLIMB) {
            st.climbs = 0xFF;
            return;
        }
        st.vy = VY_JUMP;
        sound(6);
    } else if (keys & K_DOWN) {
        if (f & F_VERT && !(keys & (K_LEFT | K_RIGHT)) && (R->x & 0x1F) < 10) {
            R->x = (R->x & 0xF0) | 4;
            st.climbs = 0xFF;
            return;
        }
        st.crawls = 0xFF;
    }
    walk(keys);
}

static void picture(void)
{
    R->face = st.dir;
    if (st.falls) {
        st.step = (st.step + 1) & 3;
        R->face = st.step ? st.step : st.dir ^ 1;
        R->pic = 4;
    } else if (st.stick) {
        R->pic = 9;
    } else if (st.crawls) {
        if (st.step == 1 || st.step == 4)
            sound(4);
        if (++st.step >= 8)
            st.step = 0;
        R->pic = crawl_pics[st.step >> 1];
    } else if (st.climbs) {
        R->pic = 10;
        R->face = 0;
        if ((R->x ^ (uint8_t)R->y) & 4) {
            R->face = 1;
            if (++st.step >= 2) {
                st.step = 0;
                sound(4);
            }
        }
    } else if (st.jumps) {
        R->pic = 3;
    } else if (st.shoots) {
        R->pic = 8;
    } else {
        ++st.step;
        if (st.step == 6 || st.step == 2)
            sound(4);
        if (st.step >= 8)
            st.step = 0;
        R->pic = walk_pics[st.step >> 1];
    }
}

void rick_pass(uint8_t keys)
{
    move(keys);
    st.crawled = st.crawls;
    picture();
}
