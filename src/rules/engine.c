/* What all events share: movers, things that are shown, time, boards, marks and
 * the speed. docs/map.md has the numbers. */
#include "rules.h"

thing_t shown[SHOWN];
mover_t mover[16];
uint16_t new_picture;
uint8_t half;
uint16_t ticks, most[10];
uint8_t steady;
static uint8_t settled;
uint8_t irq, auto_gap, auto_count, auto_every;
uint8_t day, demo, speed, since, stroke, foot[2], hundredths, clock_part, clock_rate, line_early;
uint16_t passes;
uint8_t mark[2], laps, line_on, line_gone, line_x, angle, digits[5], metres[4];
uint8_t good, foul, attempt, qualified, countdown;
uint16_t result, limit;
uint8_t hold_pose;
uint16_t steps_top, steps_legs, top_first;
uint8_t panel_on, crowd_x, title_x, pit_x, mat_x, energy, lives;
uint16_t strides_table;

uint8_t marks_on, mark_off[2];
static uint8_t drawer;                  /* the mover that draws, and 1 */
static uint32_t clock;
static uint8_t board_new[2];            /* a new board comes in: movers 3 and 4 */

void tick(void);                        /* the machine: waits for 1/50 s and shows a picture */

/* ---- time ---- */

static void interrupt(void)
{
    uint8_t k;

    ++ticks;
    if (irq == IRQ_ROM) {
        clock += 1050;
        return;
    }
    clock += 330;
    if (irq == IRQ_AUTO) {
        if (!--auto_count) {
            auto_count = auto_every;
            if (auto_gap != 1)
                --auto_gap;
            stroke = auto_gap;
        }
        return;
    }
    hundredths += irq == IRQ_LONG ? 4 : irq == IRQ_DEMO ? 2 : clock_rate;
    if (irq == IRQ_DEMO) {
        if (!--auto_count) {
            auto_count = 8;
            if (auto_gap != 3)
                --auto_gap;
            stroke = auto_gap;
        }
        return;
    }
    if (irq == IRQ_LONG) {
        if (++clock_part != 2)
            return;
        clock_part = 0;
        k = keys();
        if (k & (K_LEFT | K_RIGHT)) {
            if (speed != 0x3F)
                ++speed;
        } else if (k & K_JUMP) {
            if (speed)
                --speed;
        }
        return;
    }
    /* A stride counts when one foot is down and the other is not. Until then the
     * time since the last one grows. */
    k = keys() & (K_LEFT | K_RIGHT);
    if (k == (foot[0] ? K_RIGHT : K_LEFT))
        stroke = since;
    else if (since != 0x1E)
        ++since;
}

#ifdef HOST
uint8_t no_work;                        /* test/rules takes the time from the original */
#endif

void work_long(uint32_t t)
{
#ifdef HOST
    if (no_work)
        return;
#endif
    clock += t;
    while (clock >= FRAME_T) {
        clock -= FRAME_T;
        steady = settled;
        settled = 0;
        tick();
        interrupt();
    }
}

void time_start(void) { clock = 0; }

void settle(void) { settled = 1; }

void work(uint16_t t)
{
    work_long(t);
}

void halts(uint8_t n)
{
    for (; n; --n) {
        clock = 0;
        steady = 1;
        tick();
        interrupt();
    }
}

/* ---- things and movers ---- */

void nothing_shown(void)
{
    uint8_t i;

    for (i = 0; i < SHOWN; ++i)
        shown[i].kind = T_NONE;
}

void toggle(uint8_t kind, uint8_t y, int16_t x, uint16_t pic, uint8_t a, uint8_t b, uint8_t ink)
{
    thing_t *t = shown, *room = 0;
    uint8_t i;

    for (i = 0; i < SHOWN; ++i, ++t) {
        if (!t->kind) {
            if (!room)
                room = t;
        } else if (t->pic == pic && t->x == x && t->y == y && t->kind == kind && t->a == a && t->b == b) {
            t->kind = T_NONE;
            return;
        }
    }
    if (!room)
        return;
    room->y = y;
    room->x = x;
    room->pic = pic;
    room->a = a;
    room->b = b;
    room->ink = ink;
    room->who = kind == T_PICTURE ? drawer : 0;
    room->kind = kind;
}

static uint16_t draw_time(mover_t *m, uint8_t y)
{
    return (uint16_t)m->w * (330 * (m->h + ((y & 7) != 0)) + 270 * m->h);
}

/* The mover at one of its two places. past: it goes over the right edge, and part
 * of it comes round at the left. */
static void show(mover_t *m, uint8_t new_place, uint8_t past)
{
    uint8_t y = new_place ? m->ny : m->y, x = new_place ? m->nx : m->x;
    uint8_t phase = new_place ? m->nphase : m->phase, h = m->h;
    uint16_t pic = m->pic + (uint16_t)(m->w * m->h * 8) * (phase + 1);

    if (h == 5)                         /* it has room for five, and only four are drawn */
        h = 4;
    if (!past || !(m->flags & ONLY_LEFT))
        toggle(T_PICTURE, y, x << 3, pic, m->w, h, m->ink);
    if (past && !(m->flags & ONLY_RIGHT) && x + m->w != 32)
        toggle(T_PICTURE, y, (x << 3) - 256, pic, m->w, h, m->ink);
    work(draw_time(m, y));
}

static void next_phase(mover_t *m, uint8_t way)
{
    uint8_t w = m->way;

    if (w == way) {
        if (m->phase == (uint8_t)(way * 4 - 1)) {
            if (way < DOWN)
                m->nx = (m->nx + (way == RIGHT ? 1 : -1)) & 31;
            m->nphase = (w - 1) << 2;
        } else
            ++m->nphase;
        return;
    }
    m->nway = way;
    if (way < DOWN)
        m->nphase = m->phase ^ 7;       /* it turns round */
    else
        m->nphase = (way - 1) * 4 + 1;
}

void move(uint8_t n, uint8_t way)
{
    mover_t *m = &mover[n];
    uint8_t w = way & 15, past;

    drawer = n + 1;
    if (way & HALF)
        half = 0xFF;
    work(1500);
    if (!w) {
        show(m, 0, 0);
        return;
    }
    /* new x and y: 1 left, 2 right, 3 down, 4 up, then down or up to a side */
    if (w > 4) {
        m->ny += w & 1 ? 2 : -2;
        next_phase(m, w > 6 ? RIGHT : LEFT);
    } else {
        if (w > 2)
            m->ny += w == DOWN ? 2 : -2;
        next_phase(m, w);
    }
    past = (m->x + m->w >= 32) | (m->nx + m->w >= 32) << 1;
    work(2000);
    if (!past) {
        show(m, 0, 0);
        if (way & NEW_PICTURE)
            m->pic = new_picture;
        show(m, 1, 0);
    } else {
        if (past == 1) {                /* it leaves the edge */
            show(m, 0, 1);
            if (half != 0xFF)
                show(m, 1, 0);
            half = 0;
        } else if (past == 2) {         /* it gets to the edge */
            if (half != 0xFF)
                show(m, 0, 0);
            show(m, 1, 1);
            half = 0;
        } else {
            show(m, 0, 1);
            show(m, 1, 1);
        }
    }
    m->y = m->ny;
    m->x = m->nx;
    m->phase = m->nphase;
    m->way = m->nway;
}

void mover_get(uint8_t n, uint16_t a)
{
    mover_t *m = &mover[n];

    m->y = g(a);
    m->x = g(a + 1);
    m->phase = g(a + 2);
    m->way = g(a + 3);
    m->ny = g(a + 4);
    m->nx = g(a + 5);
    m->nphase = g(a + 6);
    m->nway = g(a + 7);
    m->ink = g(a + 8);
    m->pic = g2(a + 9);
    m->w = g(a + 11);
    m->h = g(a + 12);
    m->flags = g(a + 13);
}

void place(uint8_t n, uint8_t y, uint8_t x)
{
    mover[n].y = mover[n].ny = y;
    mover[n].x = mover[n].nx = x;
}

void size(uint8_t n, uint8_t w, uint8_t h)
{
    mover[n].w = w;
    mover[n].h = h;
}

void turn(uint8_t n, uint8_t way, uint8_t phase)
{
    mover[n].way = mover[n].nway = way;
    mover[n].phase = mover[n].nphase = phase;
}

/* ---- the boards behind the field: movers 3 and 4 ---- */

#define BOARD_PICTURES 0x85E0

static void board_place(uint8_t n, uint8_t x)
{
    place(n, 0x4C, x);
    mover[n].flags = ONLY_LEFT;
    turn(n, LEFT, 3);
    move(n, DRAW);
}

void boards_start(void)
{
    board_new[0] = board_new[1] = 0;
    board_place(4, 0x18);
    board_place(3, 5);
}

void board_step(uint8_t n)
{
    mover_t *m = &mover[n];

    if (m->x == 32 - m->w) {
        if (m->phase == 3 && !board_new[n - 3]) {
            /* it is gone at the left: another one comes in at the right */
            move(n, LEFT | HALF);
            m->pic = g2(BOARD_PICTURES);
            place(n, 0x4C, 0);
            m->flags = ONLY_RIGHT;
            turn(n, LEFT, 3);
            move(n, LEFT | HALF);
            board_new[n - 3] = 1;
            return;
        }
    } else if (m->x == 10) {
        board_new[n - 3] = 0;
        m->flags = ONLY_LEFT;
    }
    move(n, LEFT);
}

void boards_step(void)
{
    board_step(3);
    board_step(4);
}

void crowd_step(void)
{
    ++crowd_x;
    work(63000U);
}

/* ---- the marks before the track ---- */

/* One mark goes a cell to the left. Returns 1 when it comes in again. */
uint8_t mark_step(uint8_t n)
{
    work(700);
    if (--mark[n])
        return 0;
    mark[n] = 31;
    return 1;
}

static void line(uint8_t x, uint8_t n)
{
    toggle(T_SLANT, 0x90, x, 0, n, 0, 7);
    work(n * 250);
}

/* The marks, and after four of them the line to throw from. */
void marks_step(void)
{
    laps += mark_step(0);
    laps += mark_step(1);
    if (!line_on) {
        if (line_early ? !laps : laps != 4)
            return;
        if (mark[line_early] == 2)
            line(0xF8, 8);
        else if (mark[line_early] == 1) {
            line(0xF8, 8);
            line_x = 0xF0;
            line(0xF0, 16);
            line_on = 1;
        }
        return;
    }
    if (line_gone)
        return;
    line(line_x, 16);
    if (!line_x) {
        line_gone = 1;
        return;
    }
    line_x -= 8;
    line(line_x, 16);
}

/* ---- the runner: mover 0 is the top half, 1 the legs ---- */

#define LEGS_FIRST 0x760D

static void step_picture(uint8_t n, uint16_t pic)
{
    new_picture = pic;
    if (hold_pose) {
        move(n, hold_pose | NEW_PICTURE);
        return;
    }
    move(n, DRAW);
    mover[n].pic = pic;
    move(n, DRAW);
}

void run_step(void)
{
    uint16_t pic;

    steps_legs += 2;
    pic = g2(steps_legs);
    if (pic >> 8 == 0xFF) {
        steps_legs = LEGS_FIRST;
        pic = g2(LEGS_FIRST);
    }
    step_picture(1, pic);
    steps_top += 2;
    pic = g2(steps_top);
    if (pic >> 8 == 0xFF) {
        steps_top = top_first;
        pic = g2(top_first);
    }
    step_picture(0, pic);
}

void run_in_step(void)
{
    hold_pose = RIGHT;
    run_step();
}

/* ---- the speed ---- */

/* A stride changes the speed. A long time between two is a slow stride.
 * Returns 1 when there was one. */
uint8_t strides(void)
{
    uint8_t t;

    work(200);
    if (!stroke)
        return 0;
    if (speed <= 0x1F)
        speed += 2;
    else if (g(strides_table + stroke) >= speed)
        ++speed;
    else
        --speed;
    stroke = since = 0;
    t = foot[0];
    foot[0] = foot[1];
    foot[1] = t;
    return 1;
}

void slower(void)
{
    if (since >= 0x1E && speed)
        --speed;
}

uint8_t pass_halts(void)
{
    return (((speed & 0x3F) ^ 0x3F) >> 3) + 1;
}

void wait_pass(void)
{
    uint8_t n;

    LOG(0x7939);
    for (n = pass_halts(); n; --n) {
        halts(1);
        if (strides())                  /* a stride ends the wait */
            n = 1;
        slower();
    }
    speed_bar(speed, 0);
}

/* ---- numbers ---- */

void digits_show(void)
{
    static const uint8_t col[5] = { 0x18, 0x19, 0x1A, 0x1C, 0x1D };
    uint8_t i;

    for (i = 0; i < 5; ++i)
        big(digits[i], 0x16, col[i]);
    work(9000);
}

void digits_add(uint8_t n)
{
    uint8_t i;

    for (; n; --n) {
        i = 4;
        while (digits[i] == 9 && i)
            digits[i--] = 0;
        ++digits[i];
        work(70);
    }
    digits_show();
}

uint8_t tens;                           /* of the angle, as it shows */

void angle_show(void)
{
    tens = angle / 10;
    big(tens, 0x16, 0x12);
    big(angle % 10, 0x16, 0x13);
    work(4500);
}

/* The field starts with 0 degrees, whatever the last angle was. */
void angle_none(void)
{
    tens = 0;
    big(0, 0x16, 0x12);
    big(0, 0x16, 0x13);
}

void metres_show(void)
{
    uint8_t i;

    for (i = 0; i < 4; ++i)
        big(metres[i], 0x16, 0x0F + i);
    work(7000);
}

void metres_add(void)
{
    uint8_t i = 3;

    while (metres[i] == 9 && i)
        metres[i--] = 0;
    ++metres[i];
    metres_show();
}
