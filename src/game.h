/* The plan of the program: its pages, and what the banks and main memory call. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* --- banks and pages -------------------------------------------------------- */
#define BANK_RULES  12
#define BANK_VIEW   13
#define BANK_AUDIO  22
#define BANK_FRONT  23
#define BANK_CAST   39              /* the masks of the cast */

#define BANK_LAYER_A  9             /* the two Layer 2 pictures, 6 pages each */
#define BANK_LAYER_B  16
#define PAGE_ORIG     DATA_ALL      /* 0x5E00 to 0xFDFF of the original, 5 pages */
#define PAGE_TILES_0  54            /* 256 tiles of 64 bytes, for levels 0 and 1 */
#define PAGE_TILES_1  56            /* the same for levels 2 and 3 */
#define PAGE_FONT     58            /* 42 letters of 64 bytes */
#define PAGE_CAST     60            /* 4 pages: 512 bytes for each picture of the cast */
#define PAGE_TILEMAP  11

/* While the game runs, MMU1 to MMU3 hold the original from 0x9E00 on: ORIG in rules.h.
 * MMU0 is a window for everybody. The interrupt uses it and puts it back. There is no ROM and
 * there are no system variables then, so every load from the card is before that. */
#define WIN0 ((uint8_t *)0x0000)
#define WIN1 ((uint8_t *)0x2000)

/* --- main memory ------------------------------------------------------------ */
#define PICTURES 57                 /* of the cast, with 0 for none */
#define SPRITES 48                  /* 4 for each thing */
#define SLOTS 32                    /* pictures in pattern memory */
#define UPLOADS 12

typedef struct {
    uint8_t x, y, flags, pattern, high;     /* the five bytes of the hardware */
} sprite_t;

/* What the next picture shows. The interrupt takes it when `ready` is set, puts the sprites
 * half way, and a frame later at their places. */
typedef struct {
    sprite_t half[SPRITES], full[SPRITES];
    uint8_t upload_slot[UPLOADS], upload_pic[UPLOADS];
    uint8_t uploads;
    uint8_t layer;                  /* the 16K bank of Layer 2 */
    uint8_t scroll;                 /* its first line */
    uint8_t once;                   /* one frame only: `full` is not shown */
} show_t;
extern show_t shows[2];
extern show_t *show;                /* the one that is made now */
extern volatile uint8_t ready;
extern volatile uint8_t late;       /* frames that had to wait for a picture */
extern volatile uint8_t ticks;      /* 50 a second, at 60 Hz too */

extern uint8_t control;             /* 0 keyboard, 1 Kempston, 2 cursor, 3 Sinclair */

void machine_start(void);
void clock_give(void);              /* the time for the random numbers, once a pass */
void show_send(void);               /* gives `show` to the interrupt, waits until it has it */
void wait_ticks(uint8_t n);
uint8_t row_read(uint8_t row);      /* a half row of the keyboard, 1 for a key that is down */
uint8_t keys_read(void);            /* K_ bits */
void fire_wait(void);               /* until fire is up, down and up again */

/* --- bank rules ------------------------------------------------------------- */
#define RULES(what) sp_far16_u8(rules_do, what, SP_BANK16(BANK_RULES))

/* --- bank view -------------------------------------------------------------- */
enum {
    SEE_START,          /* once: the cast, the tiles and the palettes */
    SEE_PASS,           /* the things after a pass */
    SEE_SUBMAP,         /* the whole map, then the things */
    SEE_SCROLL,         /* the map moves by 8 rows, as rules_event says */
    SEE_DARK,           /* the whole map in dark colours, with no things and no panel */
    SEE_STORY,          /* the same with the panel */
    SEE_OVER            /* the words at the end of a game, on the map */
};
void *view_do(uint8_t what);
#define VIEW(what) sp_far16_u8(view_do, what, SP_BANK16(BANK_VIEW))

/* --- bank front ------------------------------------------------------------- */
enum { FRONT_START, FRONT_TITLE, FRONT_LEVEL, FRONT_CLEAR };
void *front_do(uint8_t what);
#define FRONT(what) sp_far16_u8(front_do, what, SP_BANK16(BANK_FRONT))

/* --- bank audio ------------------------------------------------------------- */
void *audio_do(uint8_t what);       /* a tune with bit 7, or an effect. AUDIO_ below */
#define AUDIO_FRAME 0x40
#define AUDIO_START 0x41
#define AUDIO_OFF 0x42

#endif
