/* The races: 100 m, 110 m hurdles, 400 m and 1500 m. A pass is one stride's part
 * and one step of the ground. */
#include "rules.h"

enum { HUNDRED, HURDLES, FOUR, FIFTEEN };

#define T_MARKS   0xAC39
#define T_SET     0xAC66
#define T_GO      0xAC70
#define T_FLASH   0xAC25
#define T_CLOCK   0xAC9A

static uint8_t race;
static uint16_t race_name;
static uint16_t post_at, end_at;        /* the passes of the finish posts and of the end */
static uint8_t gunner_gone, tape_broken;

/* ---- the clock ---- */

static void clock_show(void)
{
    uint8_t n = hundredths;

    if (n) {
        hundredths = 0;
        digits_add(n);
    }
}

static void clock_text(void)
{
    uint8_t i;

    text(T_CLOCK, F_ROM);
    for (i = 0; i < 5; ++i)
        p(T_CLOCK + 2 + i + (i > 2), digits[i] + '0');
    text(T_CLOCK, F_ROM);
}

/* ---- the finish ---- */

/* Two posts and the tape between them, at x. */
static void finish(uint8_t x)
{
    toggle(T_UP, 0x8F, x, 0, 30, 0, 7);
    if (!tape_broken)
        toggle(T_TAPE, 0x71, x + 1, 0, 16, 0, 7);
    work(17000);
    if (x >= 0xF8)
        return;
    toggle(T_UP, 0x9F, x + 8, 0, 32, 0, 7);
    if (passes >= end_at)
        tape_broken = 0xFF;
}

static void track_marks(void)
{
    work(5000);
    mark_step(0);
    mark_step(1);
    if (passes < post_at)
        return;
    if (line_x != 0xFC)
        finish(line_x);
    line_x -= 8;
    finish(line_x);
}

/* ---- the man with the gun: mover 14 ---- */

static void gunner_step(void)
{
    if (gunner_gone)
        return;
    if (mover[14].x == 0x1D && mover[14].phase == 3) {
        gunner_gone = 1;
        move(14, LEFT | HALF);
        half = 0;
        return;
    }
    move(14, LEFT);
}

/* ---- 1500 m: the energy ---- */

static uint8_t pace, pace_hundred, tired;

/* Runs faster than the pace use energy, and slower ones give it back. At no
 * energy he slows down, and at the end he falls. Returns 1 then. */
static uint8_t energy_step(void)
{
    uint8_t v;

    speed_bar(energy, 1);
    work(18000);
    if (pace_hundred != metres[1]) {
        pace_hundred = metres[1];
        if (pace)
            --pace;
    }
    v = speed;
    if (pace) {
        if (pace == v)
            return 0;
        if (pace > v) {
            if (energy == 0x3F || --tired)
                return 0;
            tired = v + 1;
            ++energy;
            return 0;
        }
    }
    if (energy <= 8) {
        if (v)
            --speed;
        if ((passes & 1) && pace)
            --pace;
    }
    if (energy) {
        if (--tired)
            return 0;
        tired = 0x40 - pace - (uint8_t)(v - pace) + 1;
        --energy;
        return 0;
    }
    if (pace) {
        speed >>= 1;
        return 0;
    }
    return 1;
}

/* He gives up. The original has no picture for it on this side of the tape. When he
 * stands still at that moment, his legs stay beside those of the standing athlete. */
static void retired(void)
{
    text(0xACE6, F_WIDE | CELLS);
    foul_poses(10);
    irq = IRQ_ROM;
}

/* ---- the hurdles: movers 10 and 11 are one, 12 and 13 the other. The second
 * of a pair is the hurdle after it fell. ---- */

typedef struct {
    uint8_t first, from, last;          /* its movers, its first pass, no new one from here */
    uint8_t now, wait, gone, over;
    uint16_t in, out;                   /* its pictures at the edge and in full */
} hurdle_t;

static hurdle_t hurdle[2];
static uint8_t hit, jump_hit, jump_step, jump_free;

/* The pixel at x, y, as the things that are drawn there make it. */
static uint8_t pixel(uint8_t x, uint8_t y)
{
    thing_t *t = shown;
    uint8_t i, v = 0, c, r;

    for (i = 0; i < SHOWN; ++i, ++t) {
        if (t->kind != T_PICTURE)
            continue;
        r = y - t->y;
        if (y < t->y || r >= t->b * 8 || (int16_t)x < t->x || (int16_t)x >= t->x + t->a * 8)
            continue;
        c = (uint8_t)(x - t->x);
        v ^= g(t->pic + (uint16_t)(t->a - 1 - (c >> 3)) * (t->b * 8) + r) >> (7 - (c & 7)) & 1;
    }
    return v;
}

/* He touches the hurdle where its own pixels are not as they were drawn. */
static void hurdle_test(uint8_t n)
{
    mover_t *m = &mover[n];

    work(600);
    if (!pixel((m->x << 3) + 5, m->y + 3) || pixel(m->x << 3, m->y + 3))
        hit = 1;
}

static void hurdle_draw(hurdle_t *h)
{
    uint8_t n = h->now;
    mover_t *m = &mover[n];

    if (m->x + m->w < 32) {
        turn(n, LEFT, 0);
        m->flags = ONLY_LEFT;
        m->pic = h->out;
        move(n, DRAW);
        return;
    }
    if (n != h->first) {
        m->pic = h->in;
        turn(n, LEFT, 0);
        move(n, LEFT | HALF);
        half = 0;
    }
    h->wait = n & 1 ? 6 : 8;
}

static void hurdle_new(hurdle_t *h)
{
    mover_get(h->first, 0xABB4);
    mover_get(h->first + 1, 0xABC4);
    h->now = h->first;
    h->in = h->first == 10 ? 0xB640 : 0xB680;
    h->out = 0xB680;
    hurdle_draw(h);
}

static void hurdle_falls(hurdle_t *h)
{
    uint8_t n = h->first;

    hit = 0;
    place(n + 1, mover[n].y + 16, mover[n].x);
    speed >>= 2;
    h->now = n + 1;
    h->in = 0xB600;
    h->out = 0xB640;
    jump_hit = 1;
}

static void hurdle_step(hurdle_t *h)
{
    mover_t *m;

    if (h->over)
        return;
    work(22000);
    if (!h->gone) {
        if (passes < h->from)
            return;
        if (passes == h->from) {
            hurdle_new(h);
            return;
        }
        m = &mover[h->now];
        if (h->now == h->first && m->x >= 8 && m->x < 14)
            hurdle_test(h->now);
        hurdle_draw(h);
        if (hit)
            hurdle_falls(h);
        m = &mover[h->now];
        place(h->now, m->y, (m->x - 1) & 31);
        if (m->flags != ONLY_LEFT || m->x + m->w != 32) {
            hurdle_draw(h);
            return;
        }
        h->gone = 1;
    }
    if (--h->wait)
        return;
    h->gone = 0;
    if (passes >= h->last)
        h->over = 1;
    else
        hurdle_new(h);
}

/* ---- his jump over a hurdle: up for five steps, over it, down for five ---- */

static void both_move(int8_t dy)
{
    athlete_toggle();
    place(0, mover[0].y + dy, mover[0].x);
    place(1, mover[1].y + dy, mover[1].x);
    athlete_toggle();
}

static void jump_over(void)
{
    athlete_toggle();
    place(9, mover[0].y, mover[0].x);
}

static void jump_down(void)
{
    mover_get(0, 0xAB84);
    mover_get(1, 0xAB94);
    place(0, mover[9].y, mover[9].x);
    place(1, mover[9].y + 24, mover[9].x);
    athlete_toggle();
}

static void jump_move(void)
{
    if (jump_hit) {
        jump_hit = 0;
        if (jump_step < 6) {
            jump_over();
            jump_down();
            jump_step = 14 - jump_step;
        } else if (jump_step < 8) {
            move(9, DRAW);
            jump_down();
            jump_step = 9;
        }
        return;
    }
    ++jump_step;
    if (jump_step < 6)
        both_move(-3);
    else if (jump_step == 6) {
        jump_over();
        move(9, DRAW);
    } else if (jump_step == 8) {
        move(9, DRAW);
        jump_down();
    } else if (jump_step > 8)
        both_move(3);
}

/* ---- the race ---- */

static void ticks_wait(uint8_t n)
{
    LOG(0xA742);
    for (; n; --n) {
        halts(1);
        clock_show();
        if (race != FIFTEEN) {
            strides();
            slower();
        }
    }
}

static void runner_get(void)
{
    mover_get(0, 0xABD4);
    mover_get(1, 0xABE4);
    athlete_toggle();
}

/* What moves in a pass, but for the runner. */
static void ground_step(void)
{
    ++passes;
    if (race != HURDLES || (passes & 1))
        metres_add();
    if (race != HURDLES)
        crowd_step();
}

static void hurdles_ground(void)
{
    crowd_step();
    track_marks();
    boards_step();
    hurdle_step(&hurdle[0]);
    hurdle_step(&hurdle[1]);
}

/* From "On your marks" to his first step. Returns 0 for a false start. */
static uint8_t race_start(void)
{
    uint8_t i;

    for (i = 0; i < 4; ++i)
        metres[i] = 0;
    stroke = since = gunner_gone = tape_broken = hundredths = 0;
    hit = jump_hit = jump_free = 0;
    hold_pose = 0;
    pace = 0x37;
    pace_hundred = 0;
    tired = 1;
    energy = 0x3F;
    for (i = 0; i < 2; ++i) {
        hurdle[i].first = 10 + 2 * i;
        hurdle[i].from = i ? 20 : 40;
        hurdle[i].last = i ? 210 : 200;
        hurdle[i].gone = hurdle[i].over = hurdle[i].wait = 0;
    }
    for (i = 0; i < 10; ++i)
        p(T_CLOCK + i, g(0xACA4 + i));
    qualify_digits(limit);
    p(0x863B, 's');
    attempts_clear();
    passes = 0;
    panel_on = 0;
    irq = run_irq();
    event_panel();
    text(race_name, F_ROM | CELLS);
    bands(0xABF4);
    for (i = 0; i < 8; ++i)
        mover_get(i, 0x8399 + 16 * i);
    mover_get(0, 0xAC0D);
    mover_get(14, 0xAC29);
    steps_top = 0x7627;
    steps_legs = 0x760D;
    move(0, DRAW);
    move(14, DRAW);
    text(0xACD4, F_ROM | CELLS);
    text(T_CLOCK, F_ROM);
    if (race == FIFTEEN) {
        text(0xACB5, F_ROM | CELLS);
        speed_bar(energy, 1);
    }
    metres_show();
    p(0x8620, 's');
    event_start();
    boards_start();
    mark_step(0);
    mark_step(1);
    digits_show();
    text(0x861E, F_ROM | CELLS);
    text(0x8612, F_COMMA | CELLS);
    text(0x8616, F_COMMA | CELLS);
    text(T_MARKS, F_WIDE);
    speed_bar(0, 0);
    halts(50);
    p(0x8620, 'm');
    p(0x863B, 'm');
    irq = IRQ_ROM;
    line_x = 0xFC;
    halts(100);
    text(T_MARKS, F_WIDE);
    text(T_SET, F_WIDE);
    for (i = 50; i; --i) {
        halts(1);
        if (keys() & (K_LEFT | K_RIGHT) && !demo)
            return 0;
    }
    text(T_SET, F_WIDE);
    text(T_GO, F_WIDE);
    text(T_FLASH, F_DOT);
    gun();
    text(T_FLASH, F_DOT);
    speed = 0;
    if (race == FIFTEEN)
        irq = IRQ_LONG;
    else {
        foot[0] = 1;
        foot[1] = 0;
        irq = demo ? IRQ_DEMO : IRQ_RUN;
    }
    do {
        strides();
        halts(1);
        clock_show();
    } while (!speed);
    text(T_GO, F_WIDE);
    move(0, DRAW);
    runner_get();
    mover_get(9, 0xABA4);
    return 1;
}

static void false_start(uint8_t n)
{
    speed = 1;
    text(T_SET, F_WIDE);
    text(n == 2 ? 0xAC49 : 0xAC58, F_WIDE);
    move(1, DRAW);
    foul_poses(10);
    if (n != 2)
        halts(100);
}

static void race_foul(void)
{
    text(0xACAE, F_WIDE | CELLS);
    speed = 1;
    foul_poses(10);
    qualified = 0;
    halts(150);
    irq = IRQ_ROM;
}

static void race_end(void)
{
    uint8_t n, y0, x0, y1, x1;

    hold_pose = RIGHT;
    for (n = 40; n; --n) {
        run_step();
        halts(pass_halts() + 2);
    }
    athlete_toggle();
    y0 = mover[0].y;
    x0 = mover[0].x;
    y1 = mover[1].y + 8;
    x1 = mover[1].x + 1;
    mover_get(0, 0xAD00);
    mover_get(1, 0xAD10);
    place(1, y1, x1);
    place(0, y0, x0);
    athlete_toggle();
    clock_text();
    less_is_better = 1;
    records_draw();
    records_test();
    records_draw();
    less_is_better = 0;
    qualified = 0;
    good = 1;
    if (result <= limit) {
        score_points((limit - result) * 10);
        qualified = 1;
    }
    halts(100);
    athlete_toggle();
    if (qualified) {
        cheer(x0);
        halts(150);
    } else
        despair(x0);
    irq = IRQ_ROM;
}

/* 100 m, 400 m and 1500 m */
static void flat_race(void)
{
    for (;;) {
        if (speed) {
            run_step();
            gunner_step();
            ground_step();
            track_marks();
            boards_step();
        }
        ticks_wait(pass_halts());
        if (race == FIFTEEN && energy_step()) {
            retired();
            return;
        }
        speed_bar(speed, 0);
        if (digits[0] == 5) {
            race_foul();
            return;
        }
        if (passes >= end_at) {
            race_end();
            return;
        }
    }
}

static void hurdle_race(void)
{
    uint8_t n, next;

    for (;;) {
        if (speed) {
            run_step();
            gunner_step();
            ground_step();
            jump_free >>= 1;
            hurdles_ground();
        }
        ticks_wait(pass_halts());
        speed_bar(speed, 0);
        if (digits[1] == 4) {
            race_foul();
            return;
        }
        if (passes >= end_at) {
            race_end();
            return;
        }
        if (!(keys() & K_JUMP) || jump_free)
            continue;
        jump_free = 4;
        athlete_toggle();
        runner_get();
        jump_step = jump_hit = 0;
        next = n = (((speed & 0x3F) ^ 0x3F) >> 4) + 1;
        do {
            jump_move();
            if (!--n) {
                n = next;
                ground_step();
                gunner_step();
                hurdles_ground();
            } else
                halts(1);
            ticks_wait(1);
            speed_bar(speed, 0);
        } while (jump_step != 14);
        athlete_toggle();
        runner_get();
    }
}

/* first: the event's own limit, which gets smaller each time, down to a last value. */
static void race_run(uint8_t kind, uint16_t *own, uint16_t less, uint16_t last, uint16_t post, uint16_t end, uint16_t name)
{
    uint8_t n;

    race = kind;
    foot[0] = foot[1] = 1;
    *own -= less;
    limit = *own;
    if (*own == last) {
        *own = last + (kind == FOUR ? 150 : 100);
        limit = kind == HURDLES ? 0x3CA : *own;
    }
    post_at = post;
    end_at = end;
    clock_rate = kind == HURDLES ? 1 : 2;
    race_name = name;
    runner_set(0x7627, 0x7627, 1);
    for (n = 0; n < 3; ++n) {
        event_clear();
        if (race_start()) {
            if (kind == HURDLES)
                hurdle_race();
            else
                flat_race();
            break;
        }
        false_start(n);
    }
    clock_rate = 2;
    irq = IRQ_ROM;
}

void hundred_run(void)
{
    race_run(HUNDRED, &most[E_HUNDRED], 100, 0x352, 80, 100, 0xAC84);
}

void hurdles_run(void)
{
    race_run(HURDLES, &most[E_HURDLES], 100, 0x3B6, 200, 220, 0xAC75);
}

void four_run(void)
{
    race_run(FOUR, &most[E_FOUR], 150, 0xC4E, 380, 400, 0xAC8B);
}

void fifteen_run(void)
{
    race_run(FIFTEEN, &most[E_FIFTEEN], 1000, 0x9C4, 1480, 1500, 0xAC92);
}
