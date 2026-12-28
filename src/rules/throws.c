/* Shot, javelin and discus. */
#include "rules.h"

static uint8_t ground_every, ground_left, at_edge;

static uint8_t demo_at, holds;          /* the demonstration throws at this pass. 0 for a player */

static uint8_t jump_key(void)
{
    if (demo)
        return holds && angle < 0x22;
    return keys() & K_JUMP;
}

/* The angle grows while jump is down. */
static void angle_hold(uint8_t *height, void (*each)(uint8_t *))
{
    irq = IRQ_ROM;
    angle = 20;
    holds = 1;
    do {
        each(height);
        angle_show();
        halts(1);
        if (!jump_key())
            break;
    } while (++angle != 0x50);
    holds = 0;
}

/* The angle counts for the distance from the start: full at 45 degrees. */
static void angle_digits(void)
{
    uint8_t n, off = angle < 0x2D ? 0x2D - angle - 1 : angle - 0x2D;

    n = 50 - off;
    digits[4] = n % 10;
    digits[3] = n / 10 + 1;
}

/* The picture of the throw. He goes out at the left. */
static void throw_pose(void)
{
    mover[0].pic = 0xE548;
    mover[1].pic = 0xF110;
    mover[0].flags = mover[1].flags = ONLY_LEFT;
    size(0, 5, 3);
    size(1, 5, 3);
    if (limit == most[E_JAVELIN] && day == 1)
        return;                         /* a fault of the demonstration on this side of the tape */
    turn(0, LEFT, 0);
    turn(1, LEFT, 0);
}

static uint8_t left_edge(void)
{
    return mover[0].x == 0x1C && mover[0].phase == 3;
}

static void thrower_out(void)
{
    uint8_t n;

    if (ground_left != 1 || at_edge)
        return;
    for (n = 0; n < 3; ++n) {
        if (left_edge()) {
            move(0, LEFT | HALF);
            move(1, LEFT | HALF);
            half = 0;
            at_edge = 1;
            return;
        }
        move(0, LEFT);
        move(1, LEFT);
        if (!n)
            halts(1);
    }
}

/* The ground goes on under what he threw, and the distance grows. */
static void ground_goes(void)
{
    if (--ground_left)
        return;
    ground_left = ground_every;
    crowd_step();
    marks_step();
    boards_step();
    if (good)
        digits_add(0x1B + (speed < 0x2D ? 0 : speed - 0x2D));
}

static void throw_foul(uint8_t x)
{
    foul = 1;
    foul_step(x);
}

/* ---- shot ---- */

static uint8_t shot_height, shot_up, shot_left, shot_turns, shot_waits, shot_hover;

static void shot_angle(uint8_t *height)
{
    uint8_t n = angle / 5 - 1;

    ground_every = 1;
    if (n < 9)
        *height = 2 * n + 5;
    else {
        *height = 2 * (16 - n) + 5;
        ground_every = (uint8_t)(angle - 0x2D) / 15 + 1;
    }
    ground_left = ground_every;
}

static void shot_draw(void)
{
    move(15, DRAW);
    move(14, DRAW);
}

static void shot_flight(void)
{
    if (!shot_turns) {
        --shot_left;
        if (shot_left != 1) {
            place(14, mover[14].y - 2, mover[14].x);
            shot_draw();
            return;
        }
        shot_turns = 1;
        shot_left = shot_up + 14;
        shot_draw();
        shot_waits = shot_hover;
        return;
    }
    if (shot_waits != 1) {
        --shot_waits;
        shot_draw();
        return;
    }
    --shot_left;
    place(14, mover[14].y + 2, mover[14].x);
    shot_draw();
}

static void shot_attempt(void)
{
    qualify_digits(most[E_SHOT]);
    mover_get(14, 0x9DF7);
    mover_get(15, 0x9E07);
    panel_on = 1;
    event_panel();
    irq = run_irq();
    bands(0x85F6);
    countdown = 50;
    shot_turns = at_edge = 0;
    field_start(WITH_ANGLE);
    if (!wait_for_run(0)) {
        text(0x8350, F_WIDE);
        throw_foul(1);
        return;
    }
    text(0x8350, F_WIDE);
    boards_start();
    move(0, DRAW);
    move(8, DRAW);
    mover_get(0, 0x9E17);
    mover_get(3, 0x83C9);
    mover_get(4, 0x83D9);
    steps_top = 0x9DE5;
    steps_legs = 0x760D;
    athlete_toggle();
    boards_start();
    for (;;) {
        if (mover[0].x == 10 && jump_key())
            goto throw_it;
        if (speed) {
            run_in_step();
            ++passes;
        }
        wait_pass();
        if (mover[0].x == 10)
            break;
    }
    hold_pose = 0;
    while (!jump_key()) {
        if (speed) {
            run_step();
            crowd_step();
            marks_step();
            if (++passes == demo_at)
                break;
            if (passes == 0x42) {
                throw_foul(10);
                return;
            }
            boards_step();
        }
        wait_pass();
    }
throw_it:
    hold_pose = 0;
    angle_hold(&shot_height, shot_angle);
    shot_hover = (speed >> 2) + 5;
    shot_left = shot_up = shot_height;
    athlete_toggle();
    place(0, mover[0].y, mover[0].x - 1);
    throw_pose();
    move(0, DRAW);
    move(0, LEFT);
    move(1, DRAW);
    angle_digits();
    place(14, mover[0].y, mover[0].x + 3);
    shot_draw();
    for (;;) {
        thrower_out();
        LOG(0x9CAF);
        if (line_x <= 0x78)
            good = 1;
        shot_draw();
        ground_goes();
        shot_flight();
        if (!shot_left)
            break;
        work_long(104000UL);
        halts(1);
    }
    mover[15].ink = 7;
    move(15, DRAW);
    event_end();
}

void shot(void)
{
    if (most[E_SHOT] <= 0x866) {
        most[E_SHOT] += 150;
        limit = most[E_SHOT];
    }
    event_clear();
    attempts_clear();
    qualified = 0;
    line_early = 1;
    top_first = 0x9DE5;
    demo_at = demo ? 0x3C : 0;
    for (attempt = demo ? 1 : 3; attempt; --attempt)
        shot_attempt();
    line_early = 0;
    top_first = 0x7627;
    irq = IRQ_ROM;
}

/* ---- javelin ---- */

static uint8_t arc, spear_y, spear_on, spear_left, spear_every;
static uint16_t part_at;

/* The javelin in his hand goes with him. */
static void spear_carried(void)
{
    toggle(T_SHAPE, 0x7E, mover[0].x * 8 + mover[0].phase * 2 - 20, 0x8431, 0x2D, 1, 7);
    work(24000);
}

/* The javelin beside him before he starts: two lines, one under the other. */
static void spear_stands(void)
{
    toggle(T_UP, 0x97, 0x1D, 0, 0x23, 0, 7);
    toggle(T_UP, 0x74, 0x1D, 0, 6, 0, 7);
    work(24000);
}

static void javelin_angle(uint8_t *a)
{
    ground_every = 1;
    if (angle < 0x2D)
        *a = angle / 5;
    else {
        *a = 8;
        ground_every = (uint8_t)(angle - 0x2D) / 15 + 1;
    }
    ground_left = ground_every;
}

/* Draws it, or takes it away and goes on in its table: the length of a step, the
 * pixels, and how much it goes up or down. */
static void spear_step(void)
{
    uint8_t dy = g(part_at + 2);

    if (!spear_on) {
        if (spear_y == 0x7D && dy == 0xFF)
            --spear_y;
        spear_y -= dy;
        toggle(T_SHAPE, spear_y, 0x50, part_at, g(part_at + 1), dy, 7);
        spear_on = 1;
    } else {
        toggle(T_SHAPE, spear_y, 0x50, part_at, g(part_at + 1), dy, 7);
        spear_on = 0;
        if (!--spear_left) {
            part_at += 3;
            spear_left = spear_every;
        }
    }
    work(24000);
}

static void javelin_attempt(void)
{
    panel_on = 1;
    event_panel();
    irq = run_irq();
    bands(0x85F6);
    spear_stands();
    countdown = 50;
    at_edge = 0;
    field_start(WITH_ANGLE);
    if (!wait_for_run(0)) {
        text(0x8350, F_WIDE);
        spear_stands();
        throw_foul(1);
        return;
    }
    field_run();
    spear_stands();
    spear_carried();
    do {
        spear_carried();
        if (speed) {
            run_in_step();
            ++passes;
        }
        spear_carried();
        wait_pass();
    } while (mover[0].x != 10);
    hold_pose = 0;
    while (!jump_key()) {
        if (speed) {
            run_step();
            crowd_step();
            marks_step();
            if (++passes == demo_at)
                break;
            if (passes == 0x73) {
                foul = 1;
                spear_carried();
                foul_step(10);
                return;
            }
            boards_step();
        }
        wait_pass();
    }
    angle_hold(&arc, javelin_angle);
    spear_carried();
    angle_show();
    part_at = g2(0x8435 + 2 * arc);
    spear_left = (speed >> 2) & 0xFE;
    if (!spear_left)
        spear_left = 2;
    spear_left += ground_every - 1;
    spear_every = spear_left;
    spear_y = 0x7D;
    spear_on = 0;
    spear_step();
    athlete_toggle();
    throw_pose();
    athlete_toggle();
    angle_digits();
    for (;;) {
        thrower_out();
        LOG(0x7BDF);
        if (line_x <= 0x68)
            good = 1;
        else
            passes = line_x;
        spear_step();
        ground_goes();
        spear_step();
        if (g(part_at + 5) == 0x7B && (angle < 0x28 ? spear_every == 1 || spear_every - 1 == spear_left : spear_left == 1))
            break;
        settle();
        work_long(46800UL);
    }
    event_end();
}

void javelin(void)
{
    if (day == 1)
        most[E_JAVELIN] = limit;
    if (most[E_JAVELIN] < 11000)
        most[E_JAVELIN] += 1000;
    limit = most[E_JAVELIN];
    qualify_digits(limit);
    event_clear();
    attempts_clear();
    qualified = 0;
    top_first = 0x86C0;
    demo_at = demo ? 0x6E : 0;
    for (attempt = demo ? 1 : 3; attempt; --attempt)
        javelin_attempt();
    top_first = 0x7627;
}

/* ---- discus ---- */


static void discus_foul(uint8_t x)
{
    foul = 1;
    move(0, DRAW);
    result_attempt();
    head_shakes(x);
}

static void discus_stand(void)
{
    uint8_t i;

    for (i = 1; i < 9; ++i)
        mover_get(i, 0x8399 + 16 * i);
    mover_get(0, 0x8D67);
    mover_get(14, 0x8D47);
    mover_get(15, 0x8D57);
    place(0, 0x80, mover[0].x);
    move(0, DRAW);
}

static void turn_wait(void)
{
    uint8_t n;

    for (n = pass_halts(); n; --n) {
        halts(1);
        strides();
    }
    speed_bar(speed, 0);
}

/* Where the discus goes for each of his eight pictures. */
static uint8_t discus_way(void)
{
    static const uint8_t way[2][4] = { { 5, 3, 7, 2 }, { 8, 4, 6, 1 } };

    return way[mover[0].pic != 0xE260][mover[0].phase - 4];
}

/* The discus leaves the ring. Returns 0 when it does not go to the field. */
static uint8_t discus_leaves(uint8_t way)
{
    static const int8_t dx[8] = { -2, 4, 0, 0, -2, -2, 4, 2 }, dy[8] = { 0, 0, 16, -16, 16, -16, 16, -16 };

    place(14, mover[0].y + dy[way - 1], mover[0].x + dx[way - 1]);
    move(14, DRAW);
    for (;;) {
        move(14, way);
        if (mover[14].x == 0x1D || !mover[14].x || mover[14].y < 0x62 || mover[14].y >= 0xA8)
            break;
        halts(1);
    }
    return way == 8 || way == 2 || way == 7;
}

/* How long it flies: from the speed, less three for each degree off 45. */
static uint8_t discus_steps(uint8_t turned)
{
    uint8_t n = speed * 2 - 5, off = angle < 0x2D ? 0x2D - angle : angle - 0x2D;

    if (n >= 0x82)
        n = 1;
    n -= off * 3;
    if (n >= 0x82)
        n = 1;
    return turned ? n : n + 4;
}

static void discus_flight(uint8_t way)
{
    uint8_t n, up, every = 3, falls = 0, turn_in = way == 2 ? 0xFF : 7;

    n = discus_steps(way != 2);
    clear_field();
    place(14, 0x74, 0);
    place(15, 0x74, 0);
    scene(S_DISCUS_FAR);
    bands(0x8D22);
    angle_show();
    digits_show();
    text(0x861E, F_ROM | CELLS);
    text(0x861A, F_COMMA | CELLS);
    text(0x8612, F_COMMA | CELLS);
    text(0x8616, F_COMMA | CELLS);
    speed_bar(speed, 0);
    mover[14].pic = 0xBE88;
    mover[15].pic = 0xBF08;
    move(14, DRAW);
    move(15, DRAW);
    up = n >> 1;
    do {
        if (!--turn_in && way != 2) {
            move(14, way);
            turn_in = 8;
        } else {
            if (!--up) {
                up = 1;
                falls = 1;
            }
            if (--every)
                move(14, RIGHT);
            else {
                every = 3;
                move(14, falls ? DOWN_RIGHT : UP_RIGHT);
            }
        }
        LOG(0x8B5D);
        move(15, way != 2 && turn_in == 5 ? way : RIGHT);
        halts(3);
        digits_add(66);
    } while (--n);
    if (falls)
        move(15, DRAW);
    good = 1;
    result_show();
    score_add();
    halts(150);
}

static void discus_attempt(void)
{
    uint8_t n, x, way;

    qualify_digits(most[E_DISCUS]);
    angle = 20;
    countdown = 50;
    good = speed = 0;
    panel_on = 1;
    event_panel();
    irq = IRQ_ROM;
    scene(S_DISCUS);
    bands(0x8D77);
    event_start();
    marks_on = 0;
    discus_stand();
    boards_start();
    angle_none();
    text(0x861A, F_COMMA | CELLS);
    digits_show();
    text(0x861E, F_ROM | CELLS);
    text(0x8612, F_COMMA | CELLS);
    text(0x8616, F_COMMA | CELLS);
    text(0x8350, F_WIDE);
    speed_bar(0, 0);
    halts(50);
    for (;;) {
        turn_wait();
        if (keys() & (K_LEFT | K_RIGHT))
            break;
        --countdown;
        if (countdown < 15)
            blink_start();
        if (!countdown) {
            text(0x8350, F_WIDE);
            discus_foul(3);
            return;
        }
    }
    text(0x8350, F_WIDE);
    irq = IRQ_AUTO;
    angle = 20;
    for (;;) {
        LOG(0x888E);
        if (speed >= 3 && jump_key())
            break;
        if (mover[0].phase == 7) {
            new_picture = mover[0].pic == 0xE260 ? 0xEC80 : 0xE260;
            move(0, RIGHT | NEW_PICTURE);
        } else
            move(0, RIGHT);
        x = mover[0].x;
        if (x == 10) {
            discus_foul(7);
            halts(150);
            return;
        }
        if (x < 6) {
            turn_wait();
            turn_wait();
            work_long(13000UL);
        } else
            for (n = 3; n; --n) {
                strides();
                speed_bar(speed, 0);
                halts(1);
            }
    }
    for (;;) {
        LOG(0x8905);
        if (!jump_key())
            break;
        ++angle;
        angle_show();
        if (angle == 0x50)
            break;
        halts(2);
    }
    way = discus_way();
    if (!discus_leaves(way)) {
        discus_foul(7);
        halts(150);
        return;
    }
    discus_flight(way);
}

void discus(void)
{
    if (most[E_DISCUS] <= 0x1D4C) {
        most[E_DISCUS] += 500;
        limit = most[E_DISCUS];
    }
    event_clear();
    attempts_clear();
    qualified = 0;
    p(0x8351, 14);
    p(0x8592, 15);
    auto_every = 4;
    runner_set(0x7627, 0x7627, 1);
    for (attempt = 3; attempt; --attempt) {
        discus_attempt();
        clear_field();
    }
    runner_set(0x86C0, 0x7627, 0);
    p(0x8351, 10);
    p(0x8592, 10);
    irq = IRQ_ROM;
}
