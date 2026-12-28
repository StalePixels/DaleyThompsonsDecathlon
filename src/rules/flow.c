/* A day: title, controls, the player's letters, five events, and round again. */
#include "rules.h"

/* What differs between the two days: where each side of the tape has it. */
static uint16_t at(uint16_t one)
{
    return day == 1 ? one : one + 0x16;
}

#define LOGO     at(0x6373)
#define T_NAME_1 at(0x6399)
#define T_NAME_2 at(0x63A1)
#define T_NAME_3 at(0x63AC)
#define T_NAME_4 at(0x63B0)
#define T_BY     at(0x6417)
#define T_WHO    at(0x6424)

uint8_t name_now, name_at;

static void logo(void)
{
    mover_get(9, LOGO);
    text(T_NAME_1, F_WIDE);
    text(T_NAME_2, F_WIDE);
    text(T_NAME_3, F_WIDE);
    text(T_NAME_4, F_ROM);
    move(9, DRAW);
    bands(at(0x6383));
}

static void menu_texts(void)
{
    static const uint16_t line[10] = { 0x63B4, 0x63B8, 0x63BC, 0x63C0, 0x63C4, 0x63C8, 0x63D3, 0x63E8, 0x63FB, 0x6410 };
    uint8_t i;

    for (i = 0; i < 10; ++i)
        text(at(line[i]), i < 5 ? F_HEAVY : F_THIN);
}

/* ---- the title: he runs in, and on the spot when he is in the middle ---- */

/* Returns the control that the player chose, or 0 for the demonstration. */
static uint8_t title(void)
{
    uint8_t n = 100, i, k;
    uint16_t left = 400;

    nothing_shown();
    marks_on = 0;
    scene(S_TITLE);
    title_x = 0;
    irq = IRQ_ROM;
    runner_set(0x7627, 0x7627, 1);
    logo();
    menu_texts();
    text(T_BY, F_THIN);
    text(T_WHO, F_THIN);
    athlete_stand();
    while (left) {
        if (mover[0].x >= 4) {
            k = menu_key();
            if (k)
                return k == 5 ? 0 : k;
        }
        halts(1);
        if (n > 3) {
            --n;
            continue;
        }
        if (n == 3) {
            n = 2;
            move(0, DRAW);
            move(8, DRAW);
            athlete_run();
            run_in_step();
            halts(3);
            continue;
        }
        hold_pose = RIGHT;
        halts(2);
        if (mover[0].x == 12) {
            hold_pose = 0;
            for (i = 0; i < 4; ++i)
                ++title_x;
            work_long(65000UL);
        }
        work_long(66000UL);
        run_step();
        halts(1);
        --left;
    }
    return 0;
}

/* ---- the controls ---- */

#define KEY_Y    (day == 1 ? 0xAF3E : 0xAF2E)
#define KEY_1    (day == 1 ? 0xAF12 : 0xAF02)
#define FOOT_1   (day == 1 ? 0xAF1E : 0xAF0E)
#define FOOT_2   (day == 1 ? 0xAF2A : 0xAF1A)
#define JUMP_1   (day == 1 ? 0xAF37 : 0xAF27)

/* Codes from 0xC8 are the names of the shift keys and the like. */
static void key_text(uint8_t n)
{
    uint16_t a = KEY_1 + 4 * n;

    uint8_t c = g(a + 2);

    text(a, c >= 0xC8 && (day == 2 || c < 0xD2) ? F_HEAVY : F_THIN);
}

static uint8_t key_ask(uint8_t n)
{
    uint8_t k;

    light(n, 1);
    while (key_code() != 0xFF)
        halts(1);
    while ((k = key_code()) == 0xFF)
        halts(1);
    key_text(n);
    p(KEY_1 + 4 * n + 2, k);
    key_text(n);
    light(n, 0);
    return k;
}

static void controls(uint8_t control)
{
    uint8_t i, k[3], y;

    menu_texts();
    athlete_toggle();
    keys_choose(control);
    strides_table = control == KEYS_SELF || day == 2 ? 0x7707 : 0xB09C;
    if (control != KEYS_SELF)
        return;
    text(KEY_Y, F_THIN);
    for (i = 0; i < 3; ++i)
        key_text(i);
    text(FOOT_1, F_THIN);
    text(FOOT_2, F_THIN);
    text(JUMP_1, F_THIN);
    while (!(y = yes_key()))
        halts(1);
    if (y == 2)
        return;
    k[0] = key_ask(0);
    do
        k[1] = key_ask(1);
    while (k[1] == k[0]);
    do
        k[2] = key_ask(2);
    while (k[2] == k[0] || k[2] == k[1]);
    for (i = 0; i < 3; ++i)
        key_set(i, k[i]);
    halts(50);
}

/* ---- the player's three letters ---- */

#define LETTERS  at(0x6244)
#define NAME_ROW at(0x631F)
#define SPOTS    at(0x632B)
#define FRAMES   at(0x630D)

static void frame_toggle(void)
{
    uint8_t i, x, y;
    uint16_t a = SPOTS + 2 * (name_now - 1);

    y = g(a);
    x = g(a + 1);
    for (i = 0; i < 3; ++i) {
        p(FRAMES + 6 * i, y + 8 * i);
        p(FRAMES + 6 * i + 1, x);
        text(FRAMES + 6 * i, F_DIAL);
    }
}

static void name_letter(uint16_t row)
{
    text(row, g(row + 2) == 9 ? F_DIAL : F_WIDE);
}

static void names(void)
{
    uint8_t i, k, lit = 0;
    uint16_t a, row = NAME_ROW;

    scene(S_NAMES);
    logo();
    for (a = LETTERS; g(a) != 0xFF; a += 4)
        text(a, F_WIDE | CELLS);
    text(at(0x62AD), F_DIAL | CELLS);
    text(at(0x62B1), F_DIAL | CELLS);
    name_now = 1;
    name_at = 0;
    frame_toggle();
    text(at(0x6323), F_DIAL);
    for (;;) {
        p(row + 1, 13 + 2 * name_at);
        p(row + 2, name_now >= 0x1B ? 9 : name_now);
        name_letter(row);
        lit ^= 1;
        halts(5);
        k = keys();
        if (!k)
            continue;
        if (lit) {
            name_letter(row);
            lit = 0;
        }
        if (k & (K_LEFT | K_RIGHT)) {
            beep(0);
            frame_toggle();
            if (k & K_LEFT)
                name_now = name_now == 0x1C ? 1 : name_now + 1;
            else
                name_now = name_now == 1 ? 0x1C : name_now - 1;
            frame_toggle();
            continue;
        }
        beep(1);
        i = name_at;
        if (name_now == 0x1C) {
            if (name_at) {
                --name_at;
                p(row + 1, 13 + 2 * name_at);
                p(row + 2, g(0x86D2 + name_at));
                name_letter(row);
            }
        } else {
            p(0x86D2 + i, name_now);
            name_letter(row);
            ++name_at;
        }
        while (keys() & K_JUMP)
            halts(1);
        if (name_at == 3)
            return;
    }
}

/* ---- the board before each event, and the end ---- */

#define ATHLETES (day == 1 ? 0x6737 : 0x67A1)

static void event_board(uint8_t n)
{
    static const uint16_t event[2][5] = {
        { 0x66E7, 0x66F6, 0x6702, 0x670E, 0x671A }, { 0x6749, 0x6762, 0x6770, 0x6779, 0x6783 } };
    uint8_t i;
    uint16_t a = event[day - 1][n];

    qualified = 0;
    event_clear();
    scene(S_BOARD);
    logo();
    text(T_BY, F_THIN);
    text(T_WHO, F_THIN);
    for (i = 0; i < 4; ++i)
        text((day == 1 ? 0x6720 : 0x678A) + (i == 0 ? 0 : i == 1 ? 6 : i == 2 ? 10 : 21), i & 1 ? F_HEAVY : F_THIN);
    /* the races have the distance in the heavy font */
    if (n == 0 || n == 4) {
        text(a, F_HEAVY);
        text(day == 1 ? 0x66ED : n ? 0x6759 : 0x674F, F_THIN);
    } else
        text(a, F_THIN);
    tune(0xB11C);
}

/* The three best of an event are kept beside it, and change places with those of the panel. */
static void swap(uint16_t a, uint16_t b, uint8_t n)
{
    uint8_t t;

    for (; n; --n, ++a, ++b) {
        t = g(a);
        p(a, g(b));
        p(b, t);
    }
}

void records_swap(uint16_t a)
{
    uint8_t i;

    for (i = 0; i < 3; ++i, a += 6)
        swap(0x8658 + 9 * i, a, 6);
    for (i = 0; i < 3; ++i, a += 3)
        swap(0x8673 + 6 * i, a, 3);
    swap(0x831F, a + 2, 6);
}

static void podium(void)
{
    event_clear();
    scene(S_PODIUM);
    logo();
    text(T_BY, F_THIN);
    text(T_WHO, F_THIN);
    podium_cheer(14);
    tune(day == 1 ? 0xB1D0 : 0xC028);
    halts(100);
}

/* Another athlete goes on in the place of one who did not reach the limit.
 * Returns 1 after the last. */
static uint8_t athlete_lost(void)
{
    if (qualified)
        return 0;
    p(ATHLETES, g(ATHLETES) - 1);
    if (g(ATHLETES) != 1)
        return 0;
    p(ATHLETES, 4);
    event_clear();
    scene(S_SCORE);
    logo();
    text(T_BY, F_THIN);
    text(T_WHO, F_THIN);
    text(day == 1 ? 0x66B4 : 0x6716, F_WIDE);
    p(0x8622, 0x0C);
    p(0x8623, 0x0A);
    text(0x8622, F_ROM | CELLS);
    p(0x8622, 2);
    p(0x8623, 7);
    tune(0xB11C);
    halts(150);
    halts(150);
    return 1;
}

/* ---- the demonstration ---- */

static uint8_t demo_next;

static void demo_run(void)
{
    demo = 1;
    auto_gap = 0x27;
    auto_count = 8;
    if (day == 1)
        switch (demo_next) {
        case 0: event_run(E_HUNDRED); break;
        case 1: event_run(E_SHOT); break;
        case 2: event_run(E_JAVELIN); break;
        default: event_run(E_FOUR);
        }
    else
        switch (demo_next) {
        case 0: event_run(E_HUNDRED); break;        /* the tape has no hurdles here either */
        case 1: event_run(E_JAVELIN); break;
        default:
            demo = 2;
            event_run(E_VAULT);
        }
    if (++demo_next == (day == 1 ? 4 : 3))
        demo_next = 0;
    demo = 0;
}

/* ---- a day ---- */

void limits_first(void)
{
    static const uint16_t first[2][5] = {
        { 0x67BC, 0x67DF, 0x6802, 0x6825, 0x6848 }, { 0x6826, 0x6849, 0x686C, 0x688F, 0x68B4 } };
    uint8_t i;

    for (i = 0; i < 5; ++i)
        most[(day == 1 ? 0 : 5) + i] = g2(first[day - 1][i]);
    if (day == 2)
        most[E_HUNDRED] = g2(0xAB47);           /* for the demonstration */
    else
        most[E_JAVELIN] = 0;
    for (i = 0; i < 7; ++i)
        p(0x8624 + i, '0');
}

void day_run(void)
{
    static const uint16_t best[2][5] = {
        { 0x67A1, 0x67C4, 0x67E7, 0x680A, 0x682D }, { 0x680B, 0x682E, 0x6851, 0x6874, 0x6899 } };
    uint8_t n, control;

    rules_first();
    demo_next = 0;
    auto_gap = 0;
    auto_count = 5;
    foot[0] = foot[1] = 1;
    limits_first();
    for (;;) {
        control = title();
        if (!control) {
            demo_run();
            continue;
        }
        controls(control);
        runner_set(0x86C0, 0x7627, 0);
        nothing_shown();
        names();
        limits_first();
        for (n = 0;; ) {
            event_board(n);
            records_swap(best[day - 1][n]);
            crowd_scores = n == 2 || n == 3;
            event_run((day == 1 ? 0 : 5) + n);
            records_swap(best[day - 1][n]);
            if (athlete_lost())
                break;
            if (++n == 5) {
                podium();
                n = 0;
            }
        }
    }
}
