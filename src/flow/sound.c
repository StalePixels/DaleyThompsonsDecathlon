/* The speaker. The original does nothing else while it sounds, and neither does this:
 * the CPU runs at 3.5 MHz with no interrupts, and each loop has the original's time. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "game/game.h"

static uint16_t tone_a, tone_b, tone_n;
static uint8_t wait_n, wait_out;

static void slow(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x00);
}

static void fast(void)
{
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    intrinsic_ei();
}

/* Two counters, tone_a and tone_b long, switch the speaker when they end. It stops
 * when the second has ended tone_n times. One turn is 85 T-states. */
static void tone_play(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld bc,(_tone_a)
    ld de,(_tone_b)
    ld hl,(_tone_n)
    xor a,a
    ex af,af
tone_turn:
    dec bc
    ld a,b
    or a,c
    jr nz,tone_second
    ld bc,(_tone_a)
    ex af,af
    xor a,0x10
    out (0xFE),a
    ex af,af
tone_second:
    dec de
    ld a,d
    or a,e
    jr nz,tone_more
    ld de,(_tone_b)
    ex af,af
    xor a,0x10
    out (0xFE),a
    ex af,af
    dec hl
tone_more:
    ld a,h
    or a,l
    jr z,tone_end
    jr tone_turn
tone_end:
    ret
__endasm;
}
/* The same in C, without its time:
static void tone_play(void)
{
    uint16_t a = tone_a, b = tone_b, n = tone_n;
    uint8_t on = 0;

    do {
        if (!--a) {
            a = tone_a;
            z80_outp(0xFE, on ^= 0x10);
        }
        if (!--b) {
            b = tone_b;
            z80_outp(0xFE, on ^= 0x10);
            --n;
        }
    } while (n);
}
 */

/* Writes wait_out to the speaker, then waits wait_n (0 is 256) times 35 T-states. */
static void step_play(void) __naked __preserves_regs(d,h,l,iyl,iyh)
{
__asm
    ld a,(_wait_out)
    out (0xFE),a
    ld a,(_wait_n)
    ld b,a
step_wait:
    ld e,1
step_inner:
    nop
    dec e
    jr nz,step_inner
    djnz step_wait
    ret
__endasm;
}
/* The same in C, without its time:
static void step_play(void)
{
    uint8_t n = wait_n;

    z80_outp(0xFE, wait_out);
    do
        ;
    while (--n);
}
 */

/* Pairs of a pitch and a length, to a pitch of 0. The second counter is one less. */
void *sound_tune(void)
{
    uint16_t pitch, a = vw;

    for (; (pitch = g2(a)) != 0; a += 4) {
        tone_a = pitch;
        tone_b = pitch - 1;
        tone_n = g2(a + 2) >> 1;
        slow();
        tone_play();
        fast();
        if (left())
            leave();
    }
    return 0;
}

static uint8_t chance(void)
{
    /* WORKAROUND(z88dk bank-static-local-init): the plain form gives seed its first
     * value here. In a bank that value is lost. */
    static uint16_t seed;

    if (!seed)
        seed = 0x5AA5;
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return (uint8_t)seed;
}

static void pulse(uint8_t n, uint8_t on)
{
    wait_n = n;
    wait_out = on ? 0x10 : 0;
    step_play();
}

/* The crowd: 80 clicks at times by chance. */
void *sound_noise(void)
{
    uint8_t n;

    slow();
    for (n = 80; n; --n) {
        pulse(chance(), 0);
        pulse(1, 1);
    }
    pulse(1, 0);
    fast();
    return 0;
}

/* The shot of the start: three waits by chance, 75 times. A wait there is 16
 * T-states for each count, 1650 in the middle. */
void *sound_gun(void)
{
    uint8_t n;

    slow();
    for (n = 75; n; --n) {
        pulse((chance() >> 2) + 6, 0);
        pulse((chance() >> 2) + 6, 0);
        pulse((chance() >> 2) + 6, 1);
    }
    pulse(1, 0);
    fast();
    return 0;
}

/* The two tones of the letters, 3370 and 1900 Hz for 30 and 105 ms. */
void *sound_beep(void)
{
    uint8_t i = va ? 200 : 100, half_wave = va ? 17 : 5;

    slow();
    for (; i; --i) {
        pulse(half_wave, 1);
        pulse(half_wave, 0);
    }
    fast();
    return 0;
}
