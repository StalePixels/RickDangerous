/* Shared by the files of the rules only. */
#ifndef RULES_INSIDE_H
#define RULES_INSIDE_H

#include "rules.h"

#define MARKS_FIRST 0xD7FC

uint16_t orig_word(uint16_t a);

/* hits.c */
extern uint8_t env_top;             /* env_low: what is where his head would be */
uint8_t env(uint8_t x, uint16_t y);
uint8_t env_low(uint8_t x, uint16_t y);
uint8_t bullet_stops(void);
uint8_t touches(const thing_t *t, uint8_t x, uint16_t y);
uint8_t touches_rick(const thing_t *t);
uint8_t has_point(const thing_t *t, uint8_t x, uint16_t y);
uint8_t in_blast(const thing_t *t);
uint8_t in_trigger(const thing_t *t, uint8_t x, uint16_t y);

/* map.c */
uint8_t mark_used(uint16_t mark);
void mark_use(uint16_t mark);
void submap_enter(uint16_t submap, uint8_t row);

/* rick.c */
void rick_pass(uint8_t keys);
void rick_dies(void);

/* things.c */
void things_pass(uint8_t keys);
uint8_t fall(thing_t *t);
extern uint16_t new_y;
extern uint8_t new_low;
void score_add(const uint8_t *digits);

/* walkers.c */
void walker_pass(thing_t *t, uint8_t hunts);
void climber_pass(thing_t *t);
void faller_pass(thing_t *t);

/* traps.c */
void trap_pass(thing_t *t);

#endif
