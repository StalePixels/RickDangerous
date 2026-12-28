/* The rules of the game: a state, and what a pass does to it. No picture, no sound chip.
 *
 * The rules read the original's tables at ORIG(address). They are page data of the player's
 * file, mapped at TABLES while the rules run.
 *
 * A place on the screen: x is 0 to 255. y counts from 64 lines above the screen, so the
 * screen is 64 to 255, and things live from 0 to about 300. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define ORIG_FIRST 0x9E00           /* the first address that is mapped */
#ifdef HOST
extern uint8_t memory[65536];
#define ORIG(a) (memory + (a))
#else
#define TABLES 0x2000
#define ORIG(a) ((const uint8_t *)((a) - (ORIG_FIRST - TABLES)))
#endif

/* The keys, one bit each. */
#define K_RIGHT 1
#define K_LEFT 2
#define K_DOWN 4
#define K_UP 8
#define K_FIRE 16

/* What a cell of the map does. */
#define F_VERT 0x80                 /* the top of a ladder: holds him, and he can climb down */
#define F_SOLID 0x40
#define F_SPRING 0x20
#define F_WAYUP 0x10                /* holds from above, lets through from below */
#define F_FRONT 0x08                /* in front of the things */
#define F_LETHAL 0x04
#define F_CLIMB 0x02
#define F_HIDES 0x78                /* a thing is not seen in a cell with one of these */

/* The slots of the things. */
#define BLOCK 0                     /* a thing that is solid, and kills what it hits */
#define RICK 1
#define BULLET 2
#define BOMB 3
#define SMALL 4                     /* 5: traps and items */
#define BIG 9                       /* 3: enemies on foot */
#define THINGS 12

#define N_RICK 1
#define N_BULLET 2
#define N_BOMB 3
#define N_FALLING 0x47              /* an enemy that was hit */
#define N_LIVE 0x80                 /* a trap that kills, a crate that explodes */

/* Picture 0 is none, 1 to 54 are those at 0x8383, then two at 0x6BA4. */
#define PIC_CRATE 55
#define PIC_JEWEL 56

typedef struct {
    uint8_t n;                      /* what it is, 0 for nothing */
    uint8_t x;
    uint16_t y;
    uint8_t pic, face;              /* face: bit 0 mirrors the picture */
    uint8_t w, h;
    uint16_t mark;                  /* its entry in the list of the submap */
    uint8_t flags;
    uint8_t trig_x;
    uint16_t trig_y;
    uint8_t x0;
    uint16_t y0;
    uint8_t base;                   /* first picture of an enemy or item */
    uint16_t seq;                   /* pictures of a trap */
    uint16_t path0, path;           /* moves of a trap */
    uint8_t a, b;                   /* step or speed, count */
    uint8_t y_low;
    uint16_t vy;                    /* in 1/256 of a line */
    uint8_t wait;
} thing_t;

typedef struct {
    thing_t t[THINGS];
    /* Rick */
    uint8_t y_low;
    uint16_t vy;
    uint8_t dir, climbs, crawls, jumps, step, trigger, crawled, stick_heard;
    uint8_t leaves, leaves_to;      /* he went out at a side, 0 left or 1 right */
    uint8_t stick, stick_x;
    uint16_t stick_y;
    uint8_t shoots, falls, dead, fall_x;
    uint8_t timed;                  /* the bonus counts down */
    /* bullet and bomb */
    uint8_t bullet_dx, bullet_x;
    uint16_t bullet_y;
    uint8_t bomb_time, blast, blast_x;
    uint16_t blast_y;
    /* the game */
    uint8_t lives, bullets, bombs, level, won;
    uint8_t score[6], bonus[5], bonus_time;
    uint16_t seed, clock_low, clock_high;
    /* the place */
    uint16_t submap, blocks, ways, marks;
    uint8_t set, row;
    /* where he starts again */
    uint8_t save_crawls, save_x, save_face, save_row;
    uint16_t save_y;
} state_t;

extern state_t st;

#define ROWS 44
#define COLS 32
extern uint8_t cells[ROWS * COLS];  /* the tiles, from 8 rows above the screen */
extern uint8_t cell_flags[256];     /* what each tile does */
extern uint8_t flag_runs[32];       /* the original's 32 bytes at 0xF6C0. Set by the load */
extern uint8_t done[46];            /* a bit for each mark that is used up */

/* What a pass ends with. */
#define EV_NONE 0
#define EV_DOWN 1                   /* the map moves up, call rules_scroll twice */
#define EV_UP 2
#define EV_SUBMAP 3                 /* he is in another submap */
#define EV_AGAIN 4                  /* he lost a life and starts again */
#define EV_LEVEL 5                  /* the next level: its text, then rules_level */
#define EV_WON 6
#define EV_OVER 7

void rules_new(void);               /* a new game, at the text of level 0 */
void rules_level(void);             /* starts the level st.level */
void rules_begin(void);             /* he comes to life, after rules_new and rules_level */
uint8_t rules_pass(uint8_t keys);
void rules_scroll(uint8_t event);   /* one half of a move of the map by 8 rows */
void rules_scrolled(uint8_t event); /* after both halves */

/* The rules are in a bank: rules_do from outside. rules_event is what a pass ended with. */
enum { DO_NEW, DO_LEVEL, DO_BEGIN, DO_PASS, DO_SCROLL, DO_SCROLLED };
extern uint8_t rules_keys, rules_event;
void *rules_do(uint8_t what);

/* What the rules ask for. */
void sound(uint8_t which);
void tune(uint8_t which);

#endif
