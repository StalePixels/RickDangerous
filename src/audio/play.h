/* The tunes and the effects, from the original's own data. Bank audio. */
#ifndef PLAY_H
#define PLAY_H

#include <stdint.h>

#define SOUND_SIZE 3492             /* the original's bytes at 0x5E00 */
extern uint8_t *sound_data;

typedef struct {
    uint8_t tone, noise, off;       /* bits of the mixer */
    uint16_t period;
    uint8_t volume, gate, wait, count;
    uint16_t bend, slope;
    uint8_t phase;
    const uint8_t *shape;           /* 10 bytes that say how it sounds */
} voice_t;

typedef struct {
    uint8_t mixer, noise;
    voice_t v[3];
} chip_t;

/* chip[0] has the tune, chip[1] the effects. */
extern chip_t *chip;

void play_start(void);
void play_tune(uint8_t n);
void play_effect(uint8_t n);
void play_frame(void);              /* 50 times a second */
void play_off(void);

/* The first 11 registers of a chip, and what writes them. */
extern uint8_t *ay;
void ay_write(uint8_t which);

#endif
