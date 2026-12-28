/* What the events share: panel, attempts, records, score, and the athlete's ends. */
#include "rules.h"

static uint8_t panel_drawn;
uint8_t crowd_there, crowd_scores;  /* who cheers, and if they do it for a score */
static uint16_t arms[2];   /* the two pictures of despair */

#define T_START   0x8350
#define T_FOUL    0x8591


void rules_first(void)
{
    arms[0] = 0xF550;
    arms[1] = 0xF598;
    crowd_there = 1;
    crowd_scores = crowd_up = less_is_better = line_early = demo = 0;
    clock_rate = 2;
    pit_x = mat_x = 32;
    marks_on = 0;
}

uint8_t run_irq(void)
{
    return demo ? IRQ_DEMO : IRQ_RUN;
}

/* ---- the fields ---- */

void event_clear(void)
{
    time_start();
    nothing_shown();
    scene(S_BLACK);
    marks_on = 0;
    panel_drawn = 0;
    pit_x = mat_x = 32;
    work_long(230000UL);
}

/* The lower part of the screen goes black at the end of an attempt. */
void clear_field(void)
{
    nothing_shown();
    scene(S_FIELD);
    marks_on = 0;
    pit_x = mat_x = 32;
    work_long(180000UL);
}

void qualify_digits(uint16_t v)
{
    static const uint8_t at[5] = { 0, 1, 2, 4, 5 };
    static const uint16_t unit[5] = { 10000, 1000, 100, 10, 1 };
    uint8_t i, d;

    for (i = 0; i < 5; ++i) {
        for (d = '0'; v >= unit[i]; ++d)
            v -= unit[i];
        p(0x8635 + at[i], d);
    }
    work(3500);
}

/* The digits in the small font start at code 0x15. */
static void small_digits(uint16_t a)
{
    uint8_t i;

    for (i = 0; i < 5; ++i) {
        p(a, digits[i] + 0x15);
        a += i == 2 ? 2 : 1;
    }
}

static void records_toggle(void)
{
    text(0x8656, F_SMALL);
    text(0x865F, F_SMALL);
    text(0x8668, F_SMALL);
    text(0x8671, F_THIN);
    text(0x8677, F_THIN);
    text(0x867D, F_THIN);
}

void records_draw(void)
{
    records_toggle();
}

/* The panel at the top, once for each event. */
void event_panel(void)
{
    if (!panel_drawn) {
        panel_drawn = 1;
        scene(S_EVENT);
        text(0x8622, F_ROM);
        text(0x8633, F_ROM);
        text(0x863D, F_WIDE);
        text(0x8645, F_WIDE);
        text(0x864F, F_SMALL);
        records_toggle();
        if (panel_on) {
            text(0x8683, F_SMALL);
            text(0x868C, F_SMALL);
            text(0x8695, F_SMALL);
            text(0x869E, F_SMALL);
            text(0x86A7, F_SMALL);
            text(0x86B0, F_SMALL);
        }
        work_long(150000UL);
    }
}

void attempts_clear(void)
{
    static const uint16_t at[3] = { 0x86A0, 0x86A9, 0x86B2 };
    uint8_t i;

    for (i = 0; i < 5; ++i)
        digits[i] = 0;
    for (i = 0; i < 3; ++i)
        small_digits(at[i]);
}

/* ---- the start of an attempt ---- */

/* Each event has its own pictures of the runner's top half: where their table
 * starts, where it goes on after its end, and if he has something in his hands. */
static uint16_t top_start;
static uint8_t free_hands;

void runner_set(uint16_t start, uint16_t first, uint8_t free)
{
    top_start = start;
    top_first = first;
    free_hands = free;
}

static void movers_get(void)
{
    uint8_t i;

    for (i = 0; i < 9; ++i)
        mover_get(i, 0x8399 + 16 * i);
    steps_top = top_start;
    steps_legs = 0x760D;
    work(6000);
}

void athlete_stand(void)
{
    movers_get();
    mover_get(0, 0x85A8);
    move(0, DRAW);
    move(8, DRAW);
}

void athlete_run(void)
{
    movers_get();
    mover_get(0, 0x8598);
    if (free_hands) {
        size(0, 3, 3);
        place(0, 0x70, 2);
        mover[0].pic = 0xD6E8;
    }
    move(0, DRAW);
    move(1, DRAW);
}

void athlete_toggle(void)
{
    move(0, DRAW);
    move(1, DRAW);
}

void event_start(void)
{
    uint8_t i;

    for (i = 0; i < 5; ++i)
        digits[i] = 0;
    marks_on = 1;
    mark_off[0] = mark_off[1] = 0;
    crowd_x = 0;
    foul = good = line_gone = speed = laps = line_on = 0;
    passes = 0;
    mark[0] = 1;
    mark[1] = 17;
    line_x = 0xF0;
    work(30000U);
}

/* The field for a throw or a jump, with the athlete ready to run. */
void field_start(uint8_t how)
{
    uint8_t i, keep[5];

    for (i = 0; i < 5; ++i)
        keep[i] = digits[i];
    event_start();
    athlete_stand();
    boards_start();
    marks_step();
    if (how & WITH_ANGLE) {
        angle_none();
        text(0x861A, F_COMMA | CELLS);
    }
    if (how & KEEP_DIGITS)
        for (i = 0; i < 5; ++i)
            digits[i] = keep[i];
    digits_show();
    text(0x861E, F_ROM | CELLS);
    text(0x8612, F_COMMA | CELLS);
    text(0x8616, F_COMMA | CELLS);
    text(T_START, F_WIDE);
    halts(50);
}

/* He starts to run: the text and the standing athlete go. */
void field_run(void)
{
    uint8_t i;

    text(T_START, F_WIDE);
    boards_start();
    move(0, DRAW);
    move(8, DRAW);
    for (i = 3; i < 5; ++i)
        mover_get(i, 0x8399 + 16 * i);
    athlete_run();
    boards_start();
}

void blink_start(void)
{
    text(T_START, F_WIDE);
    halts(10);
    text(T_START, F_WIDE);
}

/* ---- the end of an attempt ---- */

void result_attempt(void)
{
    static const uint16_t at[3] = { 0x86B0, 0x86A7, 0x869E };
    static const uint8_t row[3] = { 0x1F, 0x17, 0x0F };
    uint16_t a = at[attempt - 1];

    if (demo)
        return;
    text(a, F_SMALL);
    if (good) {
        small_digits(a + 2);
        text(a, F_SMALL);
        return;
    }
    attempts_clear();
    p(0x86B9, row[attempt - 1]);
    text(0x86B9, F_SMALL);
    text(T_FOUL, F_WIDE);
}

uint8_t less_is_better;

/* A result that is as good as one of the three records goes in before it. */
void records_test(void)
{
    static const uint16_t line[3] = { 0x8658, 0x8661, 0x866A };
    static const uint16_t name[3] = { 0x8673, 0x8679, 0x867F };
    uint16_t v = 0, u = 1;
    uint8_t i, n;

    if (demo == 1)
        return;
    for (n = 5; n; --n, u *= 10) {
        i = digits[n - 1];
        if (i) {
            for (; i; --i)
                v += u;
            result = v;
        }
    }
    for (n = 0; n < 3; ++n) {
        u = g2(0x831F + 2 * n);
        if (less_is_better ? v < u : v >= u)
            break;
    }
    work(3000);
    if (n == 3)
        return;
    for (i = 2; i > n; --i) {
        for (u = 0; u < 6; ++u)
            if (u != 3)
                p(line[i] + u, g(line[i - 1] + u));
        for (u = 0; u < 3; ++u)
            p(name[i] + u, g(name[i - 1] + u));
        p2(0x831F + 2 * i, g2(0x831D + 2 * i));
    }
    p2(0x831F + 2 * n, v);
    small_digits(line[n]);
    for (u = 0; u < 3; ++u)
        p(name[n] + u, g(0x86D2 + u));
}

/* The original adds the points one at a time, and takes that long. */
void score_points(uint16_t n)
{
    uint8_t i, d, carry = 0;

    text(0x8622, F_ROM);
    work_long(n * 90UL);
    for (i = 7; i; --i) {
        d = g(0x8623 + i) - '0' + (uint8_t)(n % 10) + carry;
        n /= 10;
        carry = d > 9;
        p(0x8623 + i, (carry ? d - 10 : d) + '0');
    }
    text(0x8622, F_ROM);
}

/* The result of an attempt counts as points when it is good. At the limit or
 * beyond it he goes on to the next event. */
void score_add(void)
{
    if (!good || demo == 1)
        return;
    if (result > limit) {
        qualified = 1;
        if (crowd_scores)
            crowd_cheer();
    }
    score_points(result);
}

/* Three records at a: two pictures of the top half in turn, and the legs. */
static void poses(uint16_t a, uint8_t y, uint8_t x, uint8_t first_x)
{
    uint8_t n;

    mover_get(0, a + 16);
    place(0, y, x);
    mover_get(1, a + 32);
    place(1, y + 0x18, x);
    athlete_toggle();
    for (n = 0; n < 20; ++n) {
        move(0, DRAW);
        mover_get(0, n & 1 ? a + 16 : a);
        place(0, y, n & 1 ? x : first_x);
        move(0, DRAW);
        halts(6);
    }
}

/* He holds his head. */
void despair(uint8_t x)
{
    poses(day == 1 ? 0x8FE1 : 0x9DCD, 0x70, x, x);
}

/* His arms go up, and so do those of the crowd. */
void cheer(uint8_t x)
{
    poses(day == 1 ? 0x9011 : 0x9DFD, 0x70, x, x - 1);
    if (crowd_there)
        crowd_cheer();
}

void podium_cheer(uint8_t x)
{
    poses(day == 1 ? 0x9011 : 0x9DFD, 0x58, x, x - 1);
}

/* The foul: he shakes his head at x. */
void head_shakes(uint8_t x)
{
    uint8_t n;
    uint16_t t;

    mover_get(0, 0x85B8);
    mover_get(1, 0x85C8);
    place(0, 0x70, x);
    place(1, 0x88, x);
    move(1, DRAW);
    move(0, DRAW);
    for (n = 20; n; --n) {
        move(0, DRAW);
        t = arms[0];
        arms[0] = arms[1];
        arms[1] = t;
        mover[0].pic = arms[0];
        move(0, DRAW);
        halts(6);
    }
}

/* The same in place of the runner, or of the athlete who stands. */
void foul_poses(uint8_t x)
{
    move(speed ? 1 : 8, DRAW);
    move(0, DRAW);
    head_shakes(x);
}

void foul_step(uint8_t x)
{
    irq = IRQ_ROM;
    result_attempt();
    if (foul)
        foul_poses(x);
    halts(150);
    speed = 0;
    clear_field();
}

/* Nobody runs: the text START goes, and the attempt is a foul. */
void too_late(void)
{
    text(T_START, F_WIDE);
    foul = 1;
    foul_step(1);
}

/* The result of a throw or a jump that counts. */
void result_show(void)
{
    settle();
    result_attempt();
    records_draw();
    records_test();
    records_draw();
}

void event_end(void)
{
    result_show();
    score_add();
    speed = 0;
    halts(150);
    clear_field();
}

/* The first part of an attempt: waits until he runs. Returns 0 when he does not. */
uint8_t wait_for_run(uint8_t by_key)
{
    for (;;) {
        wait_pass();
        if (by_key ? keys() & (K_LEFT | K_RIGHT) : speed)
            return 1;
        --countdown;
        if (countdown < 15)
            blink_start();
        if (!countdown)
            return 0;
    }
}

uint8_t crowd_up;

/* The crowd jumps up and down ten times. */
void crowd_cheer(void)
{
    uint8_t n;

    for (n = 20; n; --n) {
        crowd_up = !(n & 1);
        work(25000);
        noise();
    }
}
