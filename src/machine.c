/* What is always there: the interrupt, the clock and the keys. */
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "game.h"

#define ASKS 8

show_t shows[2];
show_t *show = shows;
uint8_t control;
volatile uint8_t ready, late, ticks;
static uint32_t clock;

static const show_t *now;           /* what the interrupt shows */
static uint8_t slow, part;          /* at 60 Hz, 5 frames in 6 count */
static uint8_t half;                /* the sprites are half way */
static uint8_t vectors[63];
static uint8_t asks[ASKS];          /* sounds that are to start */
static volatile uint8_t asked;

static const uint8_t *send_from;
static uint8_t send_slot;

/* All sprites, from the first. */
static void sprites_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld bc,0x303b
    xor a
    out (c),a
    ld hl,(_send_from)
    ld bc,48 * 5 * 256 + 0x57
    otir
    ret
__endasm;
}

/* The four patterns of a picture: 512 bytes. */
static void pattern_send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_send_slot)
    ld bc,0x303b
    out (c),a
    ld hl,(_send_from)
    ld bc,0x005b
    otir
    otir
    ret
__endasm;
}

static void picture_take(void)
{
    const show_t *s = now;
    uint8_t n, p, old = ZXN_READ_MMU0();

    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_Y, s->scroll);
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, s->layer);
    for (n = 0; n != s->uploads; ++n) {
        p = s->upload_pic[n];
        ZXN_WRITE_MMU0(PAGE_CAST + (p >> 4));
        send_from = WIN0 + ((uint16_t)(p & 15) << 9);
        send_slot = s->upload_slot[n] << 1;
        pattern_send();
    }
    ZXN_WRITE_MMU0(old);
    send_from = (const uint8_t *)s->half;
    sprites_send();
}

static void frame(void)
{
    uint8_t old6, old7, i;

    if (slow) {
        part += 5;
        if (part < 6)
            return;
        part -= 6;
    }
    ++ticks;
    ++clock;
    if (half) {
        half = 0;
        send_from = (const uint8_t *)now->full;
        sprites_send();
    } else if (ready) {
        now = show;
        picture_take();
        half = !now->once;
        ready = 0;
    } else if (late != 255) {
        ++late;
    }
    old6 = ZXN_READ_MMU6();
    old7 = ZXN_READ_MMU7();
    ZXN_WRITE_MMU6(BANK_AUDIO * 2);
    ZXN_WRITE_MMU7(BANK_AUDIO * 2 + 1);
    for (i = 0; i != asked; ++i)
        audio_do(asks[i]);
    asked = 0;
    audio_do(AUDIO_FRAME);
    ZXN_WRITE_MMU6(old6);
    ZXN_WRITE_MMU7(old7);
}

void sound(uint8_t which)
{
    intrinsic_di();
    if (asked != ASKS)
        asks[asked++] = which;
    intrinsic_ei();
}

void tune(uint8_t which)
{
    sound(which | 0x80);
}

void machine_start(void)
{
    slow = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame);
}

void clock_give(void)
{
    intrinsic_di();
    st.clock_low = (uint16_t)clock;
    st.clock_high = (uint16_t)(clock >> 16);
    intrinsic_ei();
}

void show_send(void)
{
    ready = 1;
    while (ready)
        intrinsic_halt();
    show = show == shows ? shows + 1 : shows;
}

void wait_ticks(uint8_t n)
{
    uint8_t from = ticks;

    while ((uint8_t)(ticks - from) < n)
        intrinsic_halt();
}

/* --- keys ------------------------------------------------------------------- */

uint8_t row_read(uint8_t row)
{
    return ~z80_inp((uint16_t)row << 8 | 0xFE) & 0x1F;
}

/* Of two keys that go against each other, one counts. */
uint8_t keys_read(void)
{
    uint8_t k = 0, a;

    switch (control) {
    case 1:
        return z80_inp(0x001F) & 0x1F;
    case 2:                             /* 5 6 7 8 0 */
        a = row_read(0xEF);
        if (a & 0x04) k |= K_RIGHT;
        else if (row_read(0xF7) & 0x10) k |= K_LEFT;
        if (a & 0x08) k |= K_UP;
        else if (a & 0x10) k |= K_DOWN;
        if (a & 0x01) k |= K_FIRE;
        return k;
    case 3:                             /* 6 7 8 9 0 */
        a = row_read(0xEF);
        if (a & 0x10) k |= K_LEFT;
        else if (a & 0x08) k |= K_RIGHT;
        if (a & 0x02) k |= K_UP;
        else if (a & 0x04) k |= K_DOWN;
        if (a & 0x01) k |= K_FIRE;
        return k;
    }
    a = row_read(0xFE);                 /* Z X O K ENTER */
    if (a & 0x02) k |= K_LEFT;
    else if (a & 0x04) k |= K_RIGHT;
    a = row_read(0xBF);
    if (row_read(0xDF) & 0x02) k |= K_UP;
    else if (a & 0x04) k |= K_DOWN;
    if (a & 0x01) k |= K_FIRE;
    return k;
}

/* ENTER is always fire here, as in the original. */
static uint8_t fire(void)
{
    return row_read(0xBF) & 1 || keys_read() & K_FIRE;
}

void fire_wait(void)
{
    while (fire())
        intrinsic_halt();
    while (!fire())
        intrinsic_halt();
    while (fire())
        intrinsic_halt();
}
