/* What the rules ask the view for, from any bank. */
#include "game/game.h"

#define VIEW SP_BANK16(BANK_SCENE)

uint8_t va, vb, vc;
uint16_t vw;
uint8_t scene_now, crowd_is_up, all_there;
uint8_t own_buffer[128];

/* What the digits and the bars show, so that only a change is drawn. */
static uint8_t big_shown[32], bar_shown[2];

static void nothing_known(void)
{
    uint8_t i;

    for (i = 0; i != 32; ++i)
        big_shown[i] = 0xFF;
    bar_shown[0] = bar_shown[1] = 0xFF;
}

void text(uint16_t a, uint8_t font)
{
    vw = a;
    vb = font;
    sp_far16(view_text, VIEW);
    work(font == F_SMALL ? 9000 : 7000);
}

void bands(uint16_t a)
{
    vw = a;
    sp_far16(view_bands, VIEW);
    nothing_known();
    va = vb = 0;
    sp_far16(view_bar, VIEW);
    work(20000);
}

void big(uint8_t n, uint8_t row, uint8_t col)
{
    if (big_shown[col] == n)
        return;
    big_shown[col] = n;
    va = n;
    vb = row;
    vc = col;
    sp_far16(view_big, VIEW);
}

void scene(uint8_t s)
{
    va = s;
    sp_far16(view_scene, VIEW);
    nothing_known();
    steady = 1;                         /* what was in the last scene goes at once */
    sp_far16(view_frame, SP_BANK16(BANK_VIEW));
}

void speed_bar(uint8_t v, uint8_t row)
{
    work(10000);
    if (bar_shown[row] == v)
        return;
    bar_shown[row] = v;
    va = v;
    vb = row;
    sp_far16(view_bar, VIEW);
}

void strip_show(uint8_t x, uint8_t to)
{
    va = x;
    vb = to;
    sp_far16(view_strip, VIEW);
}

void crowd_show(uint8_t up)
{
    va = up;
    sp_far16(view_crowd, VIEW);
}

void light(uint8_t n, uint8_t on)
{
    va = n;
    vb = on;
    sp_far16(view_light, VIEW);
}

#define FLOW SP_BANK16(BANK_FLOW)

void tune(uint16_t a)
{
    vw = a;
    sp_far16(sound_tune, FLOW);
}

/* No frame goes by in a sound, so nothing can be on its way. */
static void all_stop(void)
{
    all_there = 1;
    sp_far16(view_frame, SP_BANK16(BANK_VIEW));
}

void noise(void)
{
    all_stop();
    sp_far16(sound_noise, FLOW);
}

void gun(void)
{
    all_stop();
    sp_far16(sound_gun, FLOW);
}

void beep(uint8_t n)
{
    va = n;
    sp_far16(sound_beep, FLOW);
}

void event_run(uint8_t event)
{
    switch (event) {
    case E_HUNDRED: sp_far16((sp_far16_fn_t)hundred_run, SP_BANK16(BANK_TRACK)); break;
    case E_LONG:    sp_far16((sp_far16_fn_t)long_jump, SP_BANK16(BANK_FIELD)); break;
    case E_SHOT:    sp_far16((sp_far16_fn_t)shot, SP_BANK16(BANK_TRACK)); break;
    case E_HIGH:    sp_far16((sp_far16_fn_t)high_jump, SP_BANK16(BANK_FIELD)); break;
    case E_FOUR:    sp_far16((sp_far16_fn_t)four_run, SP_BANK16(BANK_TRACK)); break;
    case E_HURDLES: sp_far16((sp_far16_fn_t)hurdles_run, SP_BANK16(BANK_TRACK)); break;
    case E_VAULT:   sp_far16((sp_far16_fn_t)pole_vault, SP_BANK16(BANK_FIELD)); break;
    case E_DISCUS:  sp_far16((sp_far16_fn_t)discus, SP_BANK16(BANK_TRACK)); break;
    case E_JAVELIN: sp_far16((sp_far16_fn_t)javelin, SP_BANK16(BANK_TRACK)); break;
    default:        sp_far16((sp_far16_fn_t)fifteen_run, SP_BANK16(BANK_TRACK));
    }
}
