/* The machine: time, memory of the original, keys, sprites and scrolling. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "copper/copper.h"
#include "sprite/sprite.h"
#include "input/input.h"
#include "dma/dma.h"
#include "game/game.h"

volatile uint8_t frames;
uint8_t hz60;
uint8_t sprite_bytes[SPRITES_MAX * 5];

/* Room for the table of 32 bytes, which starts at a multiple of 32. */
static uint8_t vectors[63];

/* ---- the original's bytes ---- */

uint8_t g(uint16_t a)
{
    a -= ORIG_FIRST;
    ZXN_WRITE_MMU3(PAGE_DAY + (uint8_t)(a >> 13));
    return *SP_PTR(WIN_FROM + (a & 0x1FFF));
}

uint16_t g2(uint16_t a)
{
    uint8_t low = g(a);

    return low | (uint16_t)g(a + 1) << 8;
}

void p(uint16_t a, uint8_t v)
{
    a -= ORIG_FIRST;
    ZXN_WRITE_MMU3(PAGE_DAY + (uint8_t)(a >> 13));
    *SP_PTR(WIN_FROM + (a & 0x1FFF)) = v;
}

void p2(uint16_t a, uint16_t v)
{
    p(a, (uint8_t)v);
    p(a + 1, v >> 8);
}

void day_choose(void)
{
    uint8_t n, from = day == 1 ? DATA_DAY1 : DATA_DAY2;

    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU2(from + n);
        ZXN_WRITE_MMU3(PAGE_DAY + n);
        sp_dma_copy(SP_PTR(WIN_TO), SP_PTR(WIN_FROM), 8192);
    }
}

/* ---- time ---- */

static void frame(void) { ++frames; }

static uint8_t due;                     /* the frame that the next picture is for */
uint16_t pictures;

void frame_wait(void)
{
    while ((int8_t)(frames - due) < 0)
        intrinsic_halt();
}

/* A picture for the next frame. When the rules are late it is left out, but not
 * more than three in a row. */
static void picture(void)
{
    static uint8_t left_out;
    uint8_t late = frames - due;

    ++due;
    if (late < 0x80 && late > 8) {      /* a sound, or a new scene: time starts again */
        due = frames + 1;
        late = 0xFF;
    }
    if (late < 0x80 && late && left_out < 3) {
        ++left_out;
        return;
    }
    left_out = 0;
    ++pictures;
    sp_far16(view_frame, SP_BANK16(BANK_VIEW));
}

/* One tick of the rules is 1/50 s: at 60 Hz every fifth has two frames. */
void tick(void)
{
    static uint8_t fifth;

    picture();
    if (hz60 && ++fifth == 5) {
        fifth = 0;
        picture();
    }
    if (left())
        leave();
}

/* ---- keys ---- */

uint8_t control, key_row[3], key_bit[3];

uint8_t row_read(uint8_t high) { return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F; }

uint8_t keys(void)
{
    uint8_t k = 0, j;

    if (control == 2) {
        j = sp_joy1_read();
        return (j & 2 ? K_LEFT : 0) | (j & 1 ? K_RIGHT : 0) | (j & 16 ? K_JUMP : 0);
    }
    if (row_read(key_row[0]) & key_bit[0])
        k |= K_LEFT;
    if (row_read(key_row[1]) & key_bit[1])
        k |= K_RIGHT;
    if (row_read(key_row[2]) & key_bit[2])
        k |= K_JUMP;
    return k;
}

/* CAPS SHIFT and SPACE for half a second leave the day. */
uint8_t left(void)
{
    static uint8_t held;

    if (!(row_read(0xFE) & 1) || !(row_read(0x7F) & 1)) {
        held = 0;
        return 0;
    }
    if (++held != 25)
        return 0;
    held = 0;
    return 1;
}

/* ---- sprites ---- */

static uint8_t *send_from;
static uint8_t send_n;

static void send(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,0x303B
    xor a,a
    out (c),a
    ld hl,(_send_from)
    ld a,(_send_n)
    or a,a
    ret z
    ld c,0x57
send_one:
    outinb
    outinb
    outinb
    outinb
    outinb
    dec a
    jr nz,send_one
    ret
__endasm;
}
/* The same in C:
static void send(void)
{
    const uint8_t *p = send_from;
    uint8_t n, b;

    IO_SPRITE_SLOT = 0;
    for (n = send_n; n; --n)
        for (b = 5; b; --b)
            IO_SPRITE_ATTRIBUTE = *p++;
}
 */

/* n sprites of sprite_bytes. Those of the last call that are more than n go. */
void sprites_send(uint8_t n)
{
    static uint8_t last;
    uint8_t *p = sprite_bytes + n * 5;
    uint8_t all = n;

    for (; all < last; ++all) {
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x40;                    /* bit 6 keeps five bytes for each sprite */
        *p++ = 0;
    }
    last = n;
    send_from = sprite_bytes;
    send_n = all;
    send();
}

/* ---- two parts of Layer 2 that scroll ---- */

void scroll_set(uint8_t crowd, uint8_t title)
{
    static uint8_t was_crowd, was_title;
    static uint16_t list[9] = {
        SP_COPPER_WAIT(40, 0), 0, SP_COPPER_WAIT(72, 0), SP_COPPER_MOVE(REG_LAYER_2_OFFSET_X, 0),
        SP_COPPER_WAIT(152, 0), 0, SP_COPPER_WAIT(160, 0), SP_COPPER_MOVE(REG_LAYER_2_OFFSET_X, 0), SP_COPPER_HALT };

    if (list[1] && crowd == was_crowd && title == was_title)
        return;
    was_crowd = crowd;
    was_title = title;
    list[1] = SP_COPPER_MOVE(REG_LAYER_2_OFFSET_X, crowd);
    list[5] = SP_COPPER_MOVE(REG_LAYER_2_OFFSET_X, title);
    sp_copper_load(0, list, 9);
    sp_copper_mode(SP_COPPER_FRAME);
}

/* ---- the start ---- */

void machine_start(void)
{
    hz60 = sp_video_is_60hz();
    sp_copper_mode(SP_COPPER_STOP);
    scroll_set(0, 0);
    sp_spr_transparency_set(3);
    sp_spr_clip_set(0, 255, 0, 191);
    /* The sprite with the lowest number is on top. */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
    sp_irq_im2_on(vectors + (0x20 - ((uint8_t)(uint16_t)vectors & 0x1F)), frame);
}
