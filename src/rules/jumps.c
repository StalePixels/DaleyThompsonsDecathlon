/* Long jump, high jump and pole vault. */
#include "rules.h"

/* ---- shared by the three ---- */

static uint8_t marks_end;

/* The marks go on until the board or the bar is near, and then no new one comes. */
static void old_marks(void)
{
    uint8_t i;

    for (i = 0; i < 2; ++i) {
        if (mark_off[i])
            continue;
        if (mark_step(i)) {
            ++laps;
            if (marks_end) {
                mark_off[i] = 1;
                mark[i] = 1;
            }
        }
    }
}

static void marks_first(void)
{
    mark_off[0] = mark_off[1] = marks_end = 0;
}

/* A pixel of an athlete, 0 or 1. */
static uint8_t pixel(uint8_t x, uint8_t y)
{
    thing_t *t = shown;
    uint8_t i, v = 0, c, r;

    for (i = 0; i < SHOWN; ++i, ++t) {
        if (t->kind != T_PICTURE || t->y > y || (int16_t)x < t->x)
            continue;
        r = y - t->y;
        c = (uint8_t)(x - t->x);
        if (r >= t->b * 8 || c >= t->a * 8)
            continue;
        v ^= g(t->pic + (uint16_t)(t->a - 1 - (c >> 3)) * (t->b * 8) + r) >> (7 - (c & 7)) & 1;
    }
    return v;
}

static uint8_t jump_key(void)
{
    if (demo)                           /* the vaulter of the demonstration */
        return passes >= 0x41;
    return keys() & K_JUMP;
}

/* ---- long jump ---- */

static uint16_t jumped;
static uint8_t can_jump, tucked, climb, up_way, count_a, count_b, count_c, count_d, pit_on;
static uint8_t jump_passes, flight_halts, turn_on;
static uint8_t judge_steps;

static void board_line(uint8_t x, uint8_t n)
{
    toggle(T_DOWN, 0x90, x, 0, n, 0, 7);
    work(n * 250);
}

static void long_marks(void)
{
    old_marks();
    if (!line_on) {
        if (laps != 4)
            return;
        marks_end = 1;
        if (mark[0] == 2)
            board_line(0xF8, 8);
        else if (mark[0] == 1) {
            board_line(0xF8, 8);
            board_line(0xF0, 16);
            line_on = 1;
            line_x = 0xF0;
        }
        return;
    }
    if (line_gone)
        return;
    board_line(line_x, 16);
    if (!line_x)
        line_gone = 1;
    else {
        line_x -= 8;
        board_line(line_x, 16);
        if (!pit_on) {
            if (passes < 0x63)
                return;
            pit_on = 1;
        }
    }
    --pit_x;                            /* the sand comes in from the right */
}

/* He goes up or down by a pixel. */
static void climb_step(void)
{
    if (tucked) {
        move(9, DRAW);
        place(9, mover[9].y + 1, mover[9].x);
        move(9, DRAW);
        return;
    }
    move(0, DRAW);
    place(0, mover[0].y + climb, mover[0].x);
    move(0, DRAW);
    move(1, DRAW);
    place(1, mover[1].y + climb, mover[1].x);
    move(1, DRAW);
}

static void ground_moves(void)
{
    long_marks();
    crowd_step();
    boards_step();
}

static void up_and_on(void)
{
    if (tucked) {
        move(9, up_way);
        return;
    }
    if (passes == 0x7A) {
        move(0, up_way);
        move(1, up_way);
        return;
    }
    ground_moves();
    climb_step();
    ++passes;
}

static void straight_on(void)
{
    if (passes == 0x7A) {
        if (tucked)
            move(9, RIGHT);
        else {
            move(0, RIGHT);
            move(1, RIGHT);
        }
        return;
    }
    ground_moves();
    ++passes;
}

static void new_pose(uint16_t pic)
{
    tucked = 1;
    new_picture = pic;
    move(9, DOWN_RIGHT | NEW_PICTURE);
    turn_on = 1;
}

/* He leaves the running pose for one picture. */
static void tuck(void)
{
    athlete_toggle();
    tucked = 1;
    place(9, mover[0].y, mover[0].x);
    move(9, DRAW);
    turn_on = 1;
}

/* The steps of a flight. The original names them by the addresses of its code. */
static void flight_step(uint16_t step)
{
    uint8_t down = 0;

    switch (step) {
    case 0x8D30: case 0x8D3A: case 0x8D44: case 0x8D6A:
        down = 1;
        up_way = DOWN_RIGHT;
        climb = 1;
        step = step == 0x8D30 ? 0x8D74 : step == 0x8D3A ? 0x8C9A : step == 0x8D44 ? 0x8D96 : 0x8DA7;
        break;
    }
    switch (step) {
    case 0x8D74:
        if ((++count_a & 3) == 3)
            up_and_on();
        else
            climb_step();
        break;
    case 0x8D85:
        if (++count_b & 1)
            up_and_on();
        else
            climb_step();
        break;
    case 0x8D96:
        if (++count_c & 1)
            up_and_on();
        else
            straight_on();
        break;
    case 0x8DA7:
        if ((++count_d & 3) == 3)
            up_and_on();
        else
            straight_on();
        break;
    case 0x8C9A:
        up_and_on();
        break;
    case 0x8C4C:
        climb_step();
        break;
    case 0x8CDC:
        straight_on();
        break;
    case 0x8DB8:
        tuck();
        break;
    case 0x8DED:
        new_pose(0xE960);
        break;
    case 0x8E05:
        new_pose(0xEB60);
        break;
    }
    if (down) {
        up_way = 9;
        climb = (uint8_t)-1;
    }
}

/* He pushes off for as long as jump is down: the angle grows. */
static void long_take_off(void)
{
    uint8_t n;

    for (;;) {
        LOG(0x88D1);
        jump_passes = passes;
        good = 1;
        flight_step(g2(0x9097 + ((tens - 1) & 7) * 2));
        flight_halts = pass_halts();
        for (n = flight_halts; n; --n) {
            halts(1);
            angle_show();
            if (!jump_key())
                return;
            if (angle >= 0x3B) {
                if (!tucked) {
                    tuck();
                    n = 1;
                }
                if (angle == 0x50)
                    return;
                tucked = 1;
            }
            ++angle;
        }
    }
}

static void long_flight(void)
{
    uint8_t n, repeat;
    uint16_t step, at = 0x9051;

    if (!tucked) {
        athlete_toggle();
        place(0, mover[0].y - 8, mover[0].x - 1);
        size(0, 3, 3);
        mover[0].pic = 0xE638;
        size(1, 3, 3);
        mover[1].pic = 0xE758;
        athlete_toggle();
        move(0, RIGHT);
    }
    repeat = ((speed < 16 ? 0 : speed - 16) >> 3) + 1;
    if (tens >= 4)
        at += (tens - 4) * 4;
    for (;;) {
        step = g2(at);
        at += 2;
        if (step == 0xFFFF)
            return;
        turn_on = 0;
        for (n = repeat; n; --n) {
            LOG(0x8963);
            flight_step(step);
            halts(flight_halts);
            work_long(42000UL);
            if (mover[9].y >= 0x80) {
                halts(10);
                return;
            }
            if (turn_on)
                break;
        }
    }
}

static void metres_count(uint8_t n)
{
    jumped += n;
    digits_add(n);
}

/* He lands. The judge comes in and the tape measures the jump. */
static void long_landing(void)
{
    uint8_t x9, n, off, across, units, end, at;
    uint16_t height, share;

    move(9, DRAW);
    x9 = mover[9].x;
    n = mover[9].y;
    place(9, n + 12, x9 + 1);
    if ((uint8_t)((line_x >> 3) + 9) < (uint8_t)(x9 + 1)) {
        size(9, 2, 2);
        mover[9].pic = 0xF2C8;
        move(9, DRAW);
    }
    mover_get(0, 0x90B7);
    mover_get(1, 0x90C7);
    place(1, 0x88, x9 + 3);
    place(0, 0x70, x9 + 2);
    athlete_toggle();
    halts(10);
    athlete_toggle();
    mover[1].pic = 0xF5F8;
    mover[0].pic = 0xF578;
    size(0, 2, 3);
    turn(0, 2, 4);
    place(0, mover[0].y, mover[0].x + 1);
    athlete_toggle();
    end = mover[9].x * 8 + mover[9].way * 2;
    if (line_x >= end) {
        good = 0;
        return;
    }
    mover_get(10, 0x9041);
    move(10, RIGHT | HALF);
    half = 0;
    for (n = (line_x >> 1) + 11; n; --n) {
        move(10, RIGHT);
        halts(2);
    }
    height = 0x75 + 14 * (speed ? speed : 1);
    off = angle < 0x2D ? 0x2D - angle : angle - 0x2D;
    share = (height >> 1) / 36;
    height = (height >> 1) + share * (uint8_t)(36 - off);
    across = (mover[9].phase - 4) * 2 + mover[9].x * 8 - line_x;
    units = height / across;
    metres_count(height % across);
    n = across - (0x6E - jump_passes);
    at = line_x;
    for (; n; --n) {
        metres_count(units);
        ++at;
        if (end >= at) {
            toggle(T_RIGHT, 0xA8, line_x + 1, 0, at - line_x, 0, 7);
            if (at != (uint8_t)(line_x + 1))
                toggle(T_RIGHT, 0xA8, line_x + 1, 0, at - line_x - 1, 0, 7);
            if (++judge_steps & 1)
                move(10, RIGHT);
        }
        halts(1);
    }
}

static void long_attempt(void)
{
    jumped = 0;
    qualify_digits(most[E_LONG]);
    countdown = 50;
    can_jump = tucked = pit_on = 0;
    pit_x = 32;
    marks_first();
    up_way = UP_RIGHT;
    climb = (uint8_t)-1;
    mover_get(9, 0x90A7);
    panel_on = 1;
    event_panel();
    irq = IRQ_RUN;
    bands(0x90D7);
    field_start(WITH_ANGLE);
    mover_get(9, 0x90A7);
    if (!wait_for_run(0)) {
        too_late();
        return;
    }
    field_run();
    do {
        if (speed) {
            run_in_step();
            ++passes;
        }
        wait_pass();
    } while (mover[0].x != 10);
    hold_pose = 0;
    for (;;) {
        if (jump_key() && can_jump)
            break;
        if (speed) {
            if (!can_jump)
                run_step();
            crowd_step();
            long_marks();
            ++passes;
            if (passes == 0x6F) {
                foul = 1;
                foul_step(9);
                return;
            }
            if (passes == 0x60)
                can_jump = 1;
            boards_step();
        }
        wait_pass();
    }
    angle = 20;
    move(1, DRAW);
    mover[1].pic = 0xC2D8;
    move(1, DRAW);
    long_take_off();
    long_flight();
    long_landing();
}

void long_jump(void)
{
    uint8_t x;

    most[E_LONG] += 50;
    limit = most[E_LONG] * 10;
    event_clear();
    attempts_clear();
    qualified = 0;
    runner_set(0x7627, 0x7627, 1);
    for (attempt = 3; attempt; --attempt) {
        speed = 0;
        long_attempt();
        if (foul)
            continue;
        result_show();
        result *= 10;
        score_add();
        x = mover[0].x;
        athlete_toggle();
        if (jumped < most[E_LONG])
            despair(x);
        else
            cheer(x);
        halts(150);
        clear_field();
    }
    mark_off[0] = mark_off[1] = 0;
    runner_set(0x86C0, 0x7627, 0);
    irq = IRQ_ROM;
}

/* ---- the bar of the high jump and of the pole vault ---- */

static uint8_t bar_y, bar_start, bar_falls, bar_turned, bar_down, small_steps, fouls;

static void bar(void)
{
    toggle(T_RIGHT, bar_y - 1, line_x - 8, 0, 8, 1, 7);
    work(3000);
}

static void posts(void)
{
    toggle(T_DOWN, bar_y, line_x, 0, 0x98 - bar_y, 1, 7);
    toggle(T_DOWN, bar_y, line_x - 8, 0, 0x98 - bar_y, 1, 7);
    bar();
    work_long((uint32_t)(0x98 - bar_y) * 1100);
}

static void bar_marks(void)
{
    old_marks();
    if (!line_on) {
        if (laps != 4)
            return;
        marks_end = 1;
        if (mark[0] != 1)
            return;
        line_on = 1;
        line_x = 0xF8;
        posts();
        return;
    }
    if (line_gone)
        return;
    posts();
    if (!line_x) {
        line_gone = 1;
        return;
    }
    line_x -= 8;
    posts();
    mat_x = mat_x == 32 ? 31 : mat_x - 1;
}

/* He knocks the bar when he is at the three pixels in its middle. */
static void bar_test(void)
{
    uint8_t i;

    for (i = 2; i < 5; ++i)
        if (pixel(line_x - 8 + i, bar_y - 1))
            bar_falls = 1;
    work(400);
}

static void bar_step(void)
{
    if (!bar_falls)
        return;
    if (bar_turned) {
        if (bar_y == 0x88 || bar_y == 0x89)
            return;
        bar_down = 1;
    } else if (bar_y == 0x88 || bar_y == 0x89) {
        bar();
        bar_y -= 2;
        ++line_x;
        bar();
        bar_turned = 1;
        return;
    }
    bar();
    bar_y += 2;
    ++line_x;
    bar();
}

/* The two events have the same course: each good height makes the bar go up,
 * and three fouls end it. */
static void bar_attempts(void (*attempt_run)(void), uint16_t dot, uint8_t dot_font, uint8_t step, uint16_t height, uint16_t fine)
{
    fouls = small_steps = 0;
    bar_falls = 0;
    for (;;) {
        if (!bar_falls)
            digits_add(small_steps ? 1 : step);
        bar_start = bar_y;
        countdown = 50;
        bar_turned = bar_down = 0;
        auto_gap = 0x27;
        auto_count = auto_every = 8;
        marks_first();
        mat_x = 32;
        mover_get(9, 0x90A7);
        attempt_run();
        irq = IRQ_ROM;
        bar_y = bar_start;
        if (!bar_falls) {
            records_draw();
            records_test();
            records_draw();
            good = 1;
            result *= 10;
            score_add();
        }
        good = 0;
        clear_field();
        if (bar_falls) {
            p(dot + 1, 8 + fouls);
            text(dot, dot_font);
            if (++fouls == 3 || demo)
                break;
            continue;
        }
        --bar_y;
        height += small_steps ? 1 : step;
        if (height == fine)
            small_steps = 1;
    }
    p(dot + 1, 8);
    mark_off[0] = mark_off[1] = 0;
    irq = IRQ_ROM;
}

/* Waits for a key of the run. Returns 0 when there is none in time. */
static uint8_t auto_start(void)
{
    speed = 0;
    bar_falls = 0;
    irq = IRQ_ROM;
    if (demo) {
        wait_pass();
        return 1;
    }
    if (wait_for_run(1))
        return 1;
    speed = 0;
    bar_falls = 1;
    text(0x8350, F_WIDE);
    foul = 1;
    foul_poses(1);
    halts(150);
    speed = 0;
    return 0;
}

/* ---- high jump ---- */

static uint8_t part, held, repeat, risen, rise_left, roll_left;

/* The angle turns him to the right: the smaller it is, the more often. */
static void high_steer(void)
{
    uint8_t every;

    if (part == 1)
        return;
    risen = 0;
    every = g(0x9948 + 18 - 2 * (angle / 10) + 1);
    if (held && repeat) {
        --repeat;
        held = 1;
        return;
    }
    repeat = every;
    held = risen = 1;
    if (part == 2) {
        move(9, DOWN_RIGHT);
        return;
    }
    move(0, UP_RIGHT);
    move(1, UP_RIGHT);
    if (!--rise_left)
        rise_left = 1;
}

static void high_wait(void)
{
    halts(5);
    if (line_on)
        bar_test();
    bar_step();
}

static void high_end(void)
{
    uint8_t n, x;

    for (n = 0; n < 4; ++n) {
        move(9, n < 2 ? UP_RIGHT : DOWN_RIGHT);
        bar_step();
        halts(6);
    }
    if (bar_falls)
        do {
            halts(3);
            bar_step();
        } while (!bar_turned || !bar_down);
    halts(20);
    move(9, DRAW);
    x = mover[9].x;
    if (!line_on || (mat_x == 32 ? 31 : mat_x - 1) >= x)
        bar_falls = 1;
    if (bar_falls)
        despair(x + 2);
    else
        cheer(x + 2);
}

static void high_attempt(void)
{
    uint8_t can = 0, x;

    qualify_digits(most[E_HIGH]);
    event_panel();
    bands(0x9958);
    field_start(WITH_ANGLE | KEEP_DIGITS);
    if (!auto_start())
        return;
    irq = IRQ_AUTO;
    field_run();
    do {
        if (speed) {
            run_in_step();
            ++passes;
        }
        wait_pass();
    } while (mover[0].x != 14);
    hold_pose = 0;
    for (;;) {
        if (jump_key() && can)
            break;
        if (speed) {
            run_step();
            crowd_step();
            bar_marks();
            if (line_on && mat_x == 16) {
                athlete_toggle();
                bar_falls = 1;
                despair(mover[1].x + 2);
                return;
            }
            ++passes;
            if (passes == 0x60)
                can = 1;
            boards_step();
        }
        wait_pass();
    }
    athlete_toggle();
    place(1, mover[1].y + 8, mover[1].x + 1);
    mover[0].pic = 0xC0C8;
    mover[1].pic = 0xBFA8;
    size(0, 3, 3);
    size(1, 3, 3);
    turn(0, 2, 5);
    athlete_toggle();
    angle = 90;
    held = 1;
    repeat = part = 0;
    rise_left = 20;
    roll_left = 8;
    halts(2);
    for (;;) {
        LOG(0x946C);
        angle_show();
        if (jump_key()) {
            angle -= 5;
            if (angle == 15)
                angle = 20;
            held = 0;
        }
        high_steer();
        if (part == 1) {
            if (!held)
                move(9, RIGHT);
            if (--roll_left)
                held = 0;
            else {
                move(9, DRAW);
                mover[9].pic = 0xBA18;
                size(9, 6, 3);
                move(9, DRAW);
                part = 2;
            }
        } else if (part == 2) {
            x = mover[9].x;
            if (mover[9].y >= ((uint8_t)((mat_x == 32 ? 31 : mat_x - 1) - 2) >= x ? 0x81 : 0x73)) {
                high_end();
                return;
            }
            move(9, DRAW);
            place(9, mover[9].y + 2, x);
            move(9, DRAW);
        } else {
            if (!risen) {
                move(0, DRAW);
                place(0, mover[0].y - 2, mover[0].x);
                move(0, DRAW);
                move(1, DRAW);
                place(1, mover[1].y - 2, mover[1].x);
                move(1, DRAW);
            }
            if (rise_left == 1) {
                athlete_toggle();
                part = 1;
                place(9, mover[0].y, mover[0].x);
                mover[9].pic = 0xBCF8;
                mover[9].ink = 7;
                size(9, 7, 2);
                move(9, DRAW);
            } else
                --rise_left;
        }
        high_wait();
    }
}

void high_jump(void)
{
    if ((uint8_t)most[E_HIGH] != 0xF5)
        most[E_HIGH] += 5;
    limit = most[E_HIGH] * 10 - 1;
    event_clear();
    attempts_clear();
    qualified = panel_on = 0;
    digits[2] = 2;
    digits[3] = 1;
    bar_y = 0x70;
    runner_set(0x7627, 0x7627, 1);
    qualify_digits(most[E_HIGH]);
    event_panel();
    text(0x9930, F_THIN);
    text(0x993C, F_THIN);
    bar_attempts(high_attempt, 0x9944, F_TOP, 5, 215, 240);
    panel_on = 1;
    runner_set(0x86C0, 0x7627, 0);
}

/* ---- pole vault ---- */

static uint16_t pole, bend;             /* where the tables of the pole are */
static uint8_t pole_x, pole_y, pole_steep;
static uint8_t one_part, straight, pole_gone, let_go, turned_over, on_mat, too_near;
static uint8_t swing, step_up, step_down, up_every, up_count;

static void pole_draw(uint16_t table)
{
    toggle(T_POLE, pole_y, pole_x, table, pole_steep, 0, 7);
    work(12000);
}

static void bend_draw(void)
{
    toggle(T_BEND, pole_y, pole_x, bend, 0, 0, 7);
    work(16000);
}

static void vaulter_toggle(void)
{
    if (!one_part)
        move(1, DRAW);
    move(0, DRAW);
}

static void vaulter_move(uint8_t way)
{
    if (!one_part)
        move(1, way);
    move(0, way);
}

/* The next picture of the bent pole. Returns 1 when there is no more. */
static uint8_t bend_step(void)
{
    if (g(bend) == 0xFF)
        return 1;
    bend_draw();
    bend += 5;
    if (g(bend) == 0xFF)
        return 1;
    pole_y -= 2;
    pole_x += 2;
    bend_draw();
    return 0;
}

static void straight_first(void)
{
    pole = 0x9ABC;
    pole_steep = 1;
    pole_draw(pole);
}

static uint8_t straight_step(void)
{
    pole_draw(pole);
    pole += 2;
    pole_x += 2;
    pole_y -= 2;
    if (g(pole) == 0xFF)
        return 1;
    pole_draw(pole);
    return 0;
}

static void pole_moves(void)
{
    if (pole_gone)
        return;
    if (!straight) {
        if (bend_step()) {
            straight = 1;
            straight_first();
        }
    } else if (straight_step())
        pole_gone = 1;
}

/* Another picture of him, at the same place but for up pixels. */
static void vaulter_pose(uint16_t a, uint8_t up)
{
    uint8_t y = mover[0].y - up, x = mover[0].x, way = mover[0].way, phase = mover[0].phase;

    vaulter_toggle();
    mover_get(0, a);
    turn(0, way, phase);
    place(0, y, x);
    vaulter_toggle();
}

static void release(void)
{
    let_go = 1;
    vaulter_pose(0x9A7C, 0);
}

static void vault_up(void)
{
    if (++up_count == up_every) {
        up_count = 0;
        vaulter_move(UP_RIGHT);
        return;
    }
    vaulter_toggle();
    place(0, mover[0].y - 2, mover[0].x);
    place(1, mover[1].y - 2, mover[1].x);
    vaulter_toggle();
}

static void vault_down(void)
{
    if (++step_down == 4) {
        step_down = 0;
        vaulter_move(DOWN_RIGHT);
        return;
    }
    vaulter_toggle();
    place(0, mover[0].y + 2, mover[0].x);
    place(1, mover[1].y + 2, mover[1].x);
    vaulter_toggle();
}

/* He falls to the mat, or to the ground before it. */
static void vault_fall(void)
{
    uint8_t n, x, y, edge;

    x = mover[0].x;
    edge = (line_x >> 3) - 5;
    on_mat = 0;
    if (edge >= x) {
        too_near = 1;
        if ((uint8_t)(edge - 2) >= x)
            on_mat = 14;
    }
    if (let_go) {
        vaulter_toggle();
        one_part = 0;
        x = mover[0].x + 3;
        y = mover[0].y;
        mover_get(0, 0x9A8C);
        mover_get(1, 0x9A9C);
        place(0, y, x);
        place(1, y + 24, x);
        vaulter_toggle();
    }
    for (;;) {
        LOG(0x9303);
        y = mover[0].y;
        if (let_go) {
            if ((uint8_t)(y - on_mat) >= 0x74)
                break;
        } else if (y >= 0x80) {
            bar_falls = 1;
            if (!pole_gone) {
                if (straight)
                    pole_draw(pole);
                else if (g(bend) != 0xFF)
                    bend_draw();
            }
            halts(40);
            x = mover[0].x;
            move(1, DRAW);
            foul_poses(x);
            return;
        }
        work_long(33800UL);
        bar_test();
        bar_step();
        if (let_go && !turned_over && mover[0].y >= 0x50) {
            turned_over = 1;
            vaulter_toggle();
            y = mover[0].y + 10;
            x = mover[0].x;
            one_part = 1;
            mover_get(0, 0x9AAC);
            place(0, y, x);
            vaulter_toggle();
        }
        vault_down();
        pole_moves();
        halts(2);
    }
    for (n = 0; n < 8; ++n) {
        move(0, n < 4 ? UP_RIGHT : DOWN_RIGHT);
        bar_step();
        pole_moves();
        halts(2);
    }
    halts(40);
    if (too_near)
        bar_falls = 1;
    vaulter_toggle();
    x = mover[0].x;
    if (bar_falls)
        despair(x);
    else
        cheer(x);
}

/* He lets the pole go while he goes up. */
static void vault_let_go(void)
{
    uint8_t n, rise;

    if (swing < 8)
        return;
    rise = (uint8_t)(~swing - 0xF0) & 15;
    if (rise < 4)
        return;
    rise >>= 1;
    up_every = rise;
    for (n = rise; n; --n) {
        pole_moves();
        vault_up();
        halts(2);
    }
    release();
    for (n = rise; n; --n) {
        work_long(26000UL);
        bar_test();
        bar_step();
        move(0, RIGHT);
        pole_moves();
        halts(2);
    }
}

static void vault_foul(void)
{
    text(0x8591, F_WIDE);
    bar_falls = 1;
    foul_poses(mover[0].x);
}

static void vault_attempt(void)
{
    qualify_digits(most[E_VAULT]);
    one_part = straight = pole_gone = let_go = turned_over = too_near = 0;
    swing = step_up = step_down = up_count = 0;
    pole_steep = 0;
    event_panel();
    bands(0x9A30);
    pole_y = 0x78;
    pole_x = 0x20;
    pole_draw(0x9BCB);
    field_start(KEEP_DIGITS);
    if (!auto_start())
        return;
    irq = IRQ_AUTO;
    pole_draw(0x9BCB);
    pole_x = 0x23;
    pole = 0x9BB3;
    pole_draw(pole);
    field_run();
    move(0, RIGHT);
    move(0, RIGHT);
    do {
        if (speed) {
            run_in_step();
            pole_draw(pole);
            pole_x += 2;
            pole_draw(pole);
            ++passes;
        }
        wait_pass();
    } while (mover[0].x != 3);
    hold_pose = 0;
    while (passes < 0x3C || !jump_key()) {
        if (speed) {
            run_step();
            bar_marks();
            if (++passes == 0x50) {
                vault_foul();
                return;
            }
            boards_step();
        }
        wait_pass();
    }
    /* the pole goes down to the ground */
    for (;;) {
        if (speed) {
            run_step();
            bar_marks();
            ++passes;
            board_step(3);
            if (line_x < (uint8_t)(pole_x * 8 + 0x40)) {
                vault_foul();
                return;
            }
            pole_draw(pole);
            pole += 2;
            if (g(pole) == 0xFF)
                break;
            pole_draw(pole);
            board_step(4);
        }
        wait_pass();
    }
    pole_x = 0x2D;
    bend = 0x9B58;
    bend_draw();
    vaulter_toggle();
    mover_get(0, 0x9A4C);
    one_part = 1;
    vaulter_toggle();
    halts(2);
    while (!bend_step()) {
        bar_test();
        bar_step();
        if (++swing == 9)
            vaulter_pose(0x9A5C, 0);
        if (swing == 16)
            vaulter_pose(0x9A6C, 20);
        halts(2);
        if (!jump_key()) {
            vault_let_go();
            vault_fall();
            return;
        }
        vaulter_move(UP_RIGHT);
    }
    straight_first();
    straight = 1;
    halts(2);
    while (!straight_step()) {
        vaulter_move(UP_RIGHT);
        ++swing;
        halts(2);
        bar_test();
        bar_step();
        if (demo || !jump_key()) {
            vault_let_go();
            vault_fall();
            return;
        }
    }
    release();
    pole_gone = 1;
    vault_fall();
}

void pole_vault(void)
{
    if (most[E_VAULT] > 0x1F3)
        most[E_VAULT] = 0x1F8;
    else
        most[E_VAULT] += 10;
    limit = most[E_VAULT] * 10 - 1;
    event_clear();
    attempts_clear();
    qualified = panel_on = crowd_there = 0;
    digits[2] = 3;
    digits[3] = 9;
    bar_y = 0x49;
    runner_set(0x99F9, 0x99F9, 1);
    qualify_digits(most[E_VAULT]);
    event_panel();
    text(0x9A07, F_THIN);
    text(0x9A14, F_THIN);
    bar_attempts(vault_attempt, 0x9A1C, F_TOP, 10, 400, 510);
    panel_on = crowd_there = 1;
    runner_set(0x86C0, 0x7627, 0);
}
