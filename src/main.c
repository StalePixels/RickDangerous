/* The start, and the loop of the game. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game.h"

/* The card gave no data after the start-up: nothing can go on. */
static void failed(void)
{
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
    for (;;)
        ;
}

static void load(void)
{
    if (load_group(GROUP_TILES0) != SPO_OK || load_group(GROUP_TILES1) != SPO_OK || load_group(GROUP_FONT) != SPO_OK)
        failed();
    /* view_do(SEE_START) reads the colours of the four levels from the palettes, where they
     * wait: two for Layer 2 that do not show, one of the ULA and one of the tilemap. */
    load_palette(SET_JUNGLE, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_EGYPT, RPC_SELECT_SPRITES_PALETTE_1);
    load_palette(SET_CASTLE, RPC_SELECT_TILEMAP_PALETTE_1);
    load_palette(SET_BASE, RPC_SELECT_ULA_PALETTE_1);
}

static uint8_t key_q(void)
{
    return row_read(0xFB) & 1;
}

static uint8_t key_p(void)
{
    return row_read(0xDF) & 1;
}

static void pause(void)
{
    while (key_p())
        intrinsic_halt();
    while (!key_p())
        intrinsic_halt();
    while (key_p())
        intrinsic_halt();
}

/* The text of a level, then its first place. */
static void level(void)
{
    FRONT(FRONT_LEVEL);
    fire_wait();
    FRONT(FRONT_CLEAR);
    if (!st.won)
        RULES(DO_LEVEL);
}

static void over(void)
{
    VIEW(SEE_OVER);
    tune(6);
    fire_wait();
}

static void game(void)
{
    RULES(DO_NEW);
    level();
    RULES(DO_BEGIN);
    for (;;) {
        VIEW(SEE_SUBMAP);
        do {
            show_send();
            if (key_p())
                pause();
            if (key_q()) {
                over();
                return;
            }
            rules_keys = keys_read();
            clock_give();
            RULES(DO_PASS);
            if (rules_event > EV_UP)
                break;
            VIEW(SEE_PASS);
            if (rules_event) {
                show_send();
                VIEW(SEE_SCROLL);
                RULES(DO_SCROLL);
                RULES(DO_SCROLL);
                RULES(DO_SCROLLED);
                rules_event = EV_NONE;
                VIEW(SEE_PASS);
            }
        } while (1);
        if (rules_event >= EV_LEVEL && rules_event != EV_OVER)
            level();
        if (rules_event >= EV_WON) {
            over();
            return;
        }
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load();
    ZXN_WRITE_MMU1(PAGE_ORIG + 2);
    ZXN_WRITE_MMU2(PAGE_ORIG + 3);
    ZXN_WRITE_MMU3(PAGE_ORIG + 4);
    memcpy(flag_runs, ORIG(0xF6C0), 32);
    FRONT(FRONT_START);
    VIEW(SEE_START);
    sp_far16_u8(audio_do, AUDIO_START, SP_BANK16(BANK_AUDIO));
    machine_start();
    for (;;) {
        FRONT(FRONT_TITLE);
        game();
        FRONT(FRONT_CLEAR);
    }
}
