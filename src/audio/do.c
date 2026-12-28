/* What the rest of the program calls. */
#include <arch/zxn.h>
#include <z80.h>
#include "game.h"
#include "play.h"

#define AY_SELECT 0xFFFD
#define AY_WRITE 0xBFFD

/* The chips are 3, 2 and 1 for 0xFD, 0xFE and 0xFF: both sides on. */
void ay_write(uint8_t which)
{
    const uint8_t *p = ay;
    uint8_t i;

    z80_outp(AY_SELECT, 0xFF - which);
    for (i = 0; i != 11; ++i) {
        z80_outp(AY_SELECT, i);
        z80_outp(AY_WRITE, *p++);
    }
}

static void start(void)
{
    uint8_t *to = sound_data;
    const uint8_t *from = WIN0;
    uint16_t n = SOUND_SIZE;
    uint8_t old = ZXN_READ_MMU0();

    ZXN_WRITE_MMU0(PAGE_ORIG);
    do
        *to++ = *from++;
    while (--n);
    ZXN_WRITE_MMU0(old);
    play_start();
}

void *audio_do(uint8_t what)
{
    if (what & 0x80)
        play_tune(what & 7);
    else if (what < AUDIO_FRAME)
        play_effect(what);
    else if (what == AUDIO_FRAME)
        play_frame();
    else if (what == AUDIO_START)
        start();
    else
        play_off();
    return 0;
}
