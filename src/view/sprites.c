/* The things of the rules on hardware sprites.
 *
 * At each halt of the rules the view takes a copy of the things. A thing slides from
 * its old place to the new one, in the time that the last step took. Each picture
 * gets its patterns in the half of pattern memory that does not show.
 */
#include <string.h>

#include "file/file.h"
#include "sprite/sprite.h"
#include "view.h"
#include "view/poses.h"

typedef struct { uint8_t day; uint16_t a; uint8_t w, h; uint16_t tile; } pose_t;
typedef struct { uint16_t a; uint8_t pose; int8_t dx; } same_t;
static const pose_t poses_room[POSES] = {
POSE_LIST
};
static const same_t same_1_room[SAME_1] = {
SAME_LIST_1
};
static const same_t same_2_room[SAME_2] = {
SAME_LIST_2
};

BANK_TABLE(pose_t, poses);
BANK_TABLE(same_t, same_1);
BANK_TABLE(same_t, same_2);

BANK_ARRAY(uint8_t, bits_of, 192);
BANK_ARRAY(uint8_t, mask, 128);
BANK_ARRAY(uint8_t, full, POSE_TILES);          /* the tile has a pixel */
BANK_ARRAY(uint8_t, colours, POSES);         /* the group of 16 colours */

/* ---- the poses, once: the original's pixels with the masks over them ---- */

static uint8_t bit_of(const uint8_t *from, uint8_t w, uint8_t h, uint8_t x, uint8_t y)
{
    if (x >= w * 8 || y >= h * 8)
        return 0;
    return from[(uint16_t)(w - 1 - (x >> 3)) * (h * 8) + y] >> (7 - (x & 7)) & 1;
}

/* Reads gfx/poses.msk, which is next in the NEX. */
void poses_read(void)
{
    const pose_t *q = poses;
    uint8_t n, tx, ty, x, y, v, c, any, *m, *to;
    uint16_t tile = 0, a, i, size;

    for (n = 0; n != POSES; ++n, ++q) {
        size = (uint16_t)(q->w * q->h) * 8;
        for (i = 0; i != size; ++i) {
            a = q->a + i - ORIG_FIRST;
            ZXN_WRITE_MMU3((q->day == 1 ? DATA_DAY1 : DATA_DAY2) + (uint8_t)(a >> 13));
            bits_of[i] = *SP_PTR(WIN_FROM + (a & 0x1FFF));
        }
        ZXN_WRITE_MMU2(10);             /* NextZXOS has its variables there */
        sp_nex_data_read(own_buffer, 1);
        colours[n] = own_buffer[0] << 4;
        for (ty = 0; ty < q->h * 8; ty += 16)
            for (tx = 0; tx < q->w * 8; tx += 16) {
                ZXN_WRITE_MMU2(10);
                sp_nex_data_read(own_buffer, 128);
                memcpy(mask, own_buffer, 128);
                ZXN_WRITE_MMU2(PAGE_TILES + (uint8_t)(tile >> 6));
                to = SP_PTR(WIN_TO) + ((tile & 63) << 7);
                m = mask;
                any = 0;
                for (y = 0; y != 16; ++y)
                    for (x = 0; x != 16; x += 2) {
                        v = *m++;
                        c = tx + x;
                        if (bit_of(bits_of, q->w, q->h, c, ty + y))
                            v ^= 0xF0;
                        if (bit_of(bits_of, q->w, q->h, c + 1, ty + y))
                            v ^= 0x0F;
                        if (v != 0x33)
                            any = 1;
                        *to++ = v;
                    }
                full[tile++] = any;
            }
    }
}

/* ---- the things of a picture ---- */

typedef struct {
    uint8_t kind, who, a, b, pose, ink;
    uint16_t pic;
    int16_t x, y, was_x, was_y;
} item_t;

#define ITEMS (SHOWN + 2)
#define T_MARK 16

BANK_ARRAY(item_t, items_a, ITEMS);
BANK_ARRAY(item_t, items_b, ITEMS);
static item_t *now, *next;
static uint8_t now_n, next_n;
static uint8_t since_step, step_time;

static void pose_find(item_t *t)
{
    const same_t *s = day == 1 ? same_1 : same_2;
    uint8_t low = 0, high = (day == 1 ? SAME_1 : SAME_2), mid;

    t->pose = 0xFF;
    while (low < high) {
        mid = (low + high) >> 1;
        if (s[mid].a < t->pic)
            low = mid + 1;
        else
            high = mid;
    }
    s += low;
    if (low < (day == 1 ? SAME_1 : SAME_2) && s->a == t->pic) {
        t->pose = s->pose;
        t->x += s->dx;
    }
}

/* Where a thing is now, between its two places. */
static int16_t between(int16_t from, int16_t to)
{
    if (from == to || since_step >= step_time)
        return to;
    return from + (to - from) * (int16_t)since_step / (int16_t)step_time;
}

static void item_add(const thing_t *t)
{
    item_t *i = &next[next_n], *o = now;
    uint8_t n;
    int16_t d;

    i->kind = t->kind;
    i->who = t->who;
    i->a = t->a;
    i->b = t->b;
    i->pic = t->pic;
    i->ink = t->ink;
    i->x = t->x;
    i->y = t->y;
    i->pose = 0;
    if (t->kind == T_PICTURE)
        pose_find(i);
    i->was_x = i->x;
    i->was_y = i->y;
    ++next_n;
    /* the same thing a moment ago */
    for (n = now_n; n; --n, ++o) {
        if (o->kind != i->kind || o->who != i->who)
            continue;
        if (i->kind != T_PICTURE && i->kind != T_POLE && i->kind != T_BEND && i->kind != T_SHAPE && o->a != i->a)
            continue;
        d = i->x - o->x + 10;
        if (d < 0 || d > 20)
            continue;
        if (i->pose != o->pose && (d < 6 || d > 14))
            continue;                   /* another picture of him, at a place of its own */
        d = i->y - o->y + 10;
        if (d < 0 || d > 20)
            continue;
        i->was_x = between(o->was_x, o->x);
        i->was_y = between(o->was_y, o->y);
        o->kind = T_NONE;               /* it is taken */
        return;
    }
}

BANK_ARRAY(thing_t, was, SHOWN);
BANK_ARRAY(uint8_t, was_marks, 3);

static uint8_t changed(void)
{
    uint8_t c = 0;

    if (memcmp(was, shown, sizeof(thing_t) * SHOWN)) {
        memcpy(was, shown, sizeof(thing_t) * SHOWN);
        c = 1;
    }
    if (was_marks[0] != mark[0] || was_marks[1] != mark[1] || was_marks[2] != marks_on) {
        was_marks[0] = mark[0];
        was_marks[1] = mark[1];
        was_marks[2] = marks_on;
        c = 1;
    }
    return c;
}

static void snapshot(void)
{
    uint8_t n;
    const thing_t *t = shown;
    static thing_t m;
    item_t *swap;

    next_n = 0;
    for (n = 0; n != SHOWN; ++n, ++t)
        if (t->kind && (t->kind != T_PICTURE || t->a))
            item_add(t);
    if (marks_on)
        for (n = 0; n != 2; ++n)
            if (!mark_off[n]) {
                m.kind = T_MARK;
                m.x = (mark[n] << 3) + 1;
                m.y = 0xA0;
                item_add(&m);
            }
    swap = now;
    now = next;
    next = swap;
    now_n = next_n;
    step_time = since_step > 12 ? 1 : since_step;
    since_step = 0;
}

/* ---- patterns and attributes ---- */

static uint8_t bank_half, pattern, sprites;
static uint8_t *attribute;

static void sprite_add(int16_t x, int16_t y, uint8_t group, uint8_t pat)
{
    if (sprites == SPRITES_MAX)
        return;
    ++sprites;
    x += 32;
    *attribute++ = (uint8_t)x;
    *attribute++ = (uint8_t)y + 32;
    *attribute++ = group | (uint8_t)(x >> 8 & 1);
    *attribute++ = 0xC0 | pat >> 1;
    *attribute++ = 0x80 | (pat & 1 ? 0x40 : 0) | (y >= 224 ? 1 : 0);
}

static uint8_t tile_send(const uint8_t *from)
{
    uint8_t n = pattern++ + bank_half;

    sp_spr_4bpp_pattern_upload(n, 1, from);
    return n;
}

static void pose_draw(item_t *t)
{
    static uint8_t done_pose, done_first;
    const pose_t *q;
    uint8_t c, r, n, columns, rows, again;
    int16_t x0 = between(t->was_x, t->x), y = between(t->was_y, t->y), x;
    uint16_t tile;

    if (t->pose == 0xFF)
        return;
    q = &poses[t->pose];
    columns = (q->w + 1) >> 1;
    rows = (q->h + 1) >> 1;
    tile = q->tile;
    /* the two boards have the same patterns */
    again = pattern && done_pose == t->pose;
    if (!again) {
        done_pose = t->pose;
        done_first = pattern;
    }
    n = done_first + bank_half;
    for (r = 0; r != rows; ++r, y += 16)
        for (c = 0, x = x0; c != columns; ++c, ++tile, x += 16) {
            if (!full[tile])
                continue;
            if (!again) {
                if (pattern > 63)
                    return;
                ZXN_WRITE_MMU3(PAGE_TILES + (uint8_t)(tile >> 6));
                n = tile_send(SP_PTR(WIN_FROM) + ((tile & 63) << 7));
            }
            if (x > -16 && x < 256 && y < 192)
                sprite_add(x, y, colours[t->pose], n);
            ++n;
        }
}

/* ---- lines: tiles that are drawn for each picture ---- */

#define LINE_TILES 40
BANK_ARRAY(uint8_t, cell_tile, 16 * 12);
BANK_ARRAY(uint8_t, tile_cell, LINE_TILES);
static uint8_t line_tiles;
static uint8_t pen;
static int16_t px, py;

static uint8_t last_cell;               /* the tile of the last pixel */
static uint8_t *last_to;

/* A pixel at px, py, in the colour of pen. */
static void plot(void)
{
    uint8_t x, y, cell, n, *to;

    if ((px | py) & 0xFF00)
        return;
    x = (uint8_t)px;
    y = (uint8_t)py;
    if (y > 191)
        return;
    cell = (y & 0xF0) | x >> 4;
    if (cell != last_cell) {
        n = cell_tile[cell];
        if (n == 0xFF) {
            if (line_tiles == LINE_TILES)
                return;
            n = line_tiles++;
            cell_tile[cell] = n;
            tile_cell[n] = cell;
            memset(SP_PTR(WIN_TO) + ((uint16_t)n << 7), 0x33, 128);
        }
        last_cell = cell;
        last_to = SP_PTR(WIN_TO) + ((uint16_t)n << 7);
    }
    to = last_to + ((uint8_t)((y & 15) << 3) | (x & 15) >> 1);
    *to = x & 1 ? (*to & 0xF0) | pen : (*to & 0x0F) | pen << 4;
}

#define PEN_WHITE 1
#define PEN_LIGHT 2
#define PEN_GREY  4
#define PEN_BROWN 5
#define PEN_WOOD  6
#define PEN_RED   7

/* n pixels down from px, py. plot() finds the tile, and the rest of the column in it
 * is 8 bytes from row to row. */
static void line_down(uint8_t n)
{
    uint8_t *to, keep, ink, left, x = (uint8_t)px & 15;

    keep = x & 1 ? 0xF0 : 0x0F;
    ink = x & 1 ? pen : pen << 4;
    while (n) {
        last_cell = 0xFF;
        plot();
        if (last_cell == 0xFF)
            return;                     /* it is off the screen, or there is no tile left */
        left = 16 - ((uint8_t)py & 15);
        if (left > n)
            left = n;
        n -= left;
        to = last_to + ((uint8_t)(((uint8_t)py & 15) << 3) | x >> 1);
        py += left;
        for (; left; --left, to += 8)
            *to = (*to & keep) | ink;
    }
}

/* One step of a pole's line: 0x14 and 0x15 are down and up, 0x1C and 0x1D right and left. */
static void walk(uint8_t way)
{
    switch (way) {
    case 0x14: ++py; break;
    case 0x15: --py; break;
    case 0x1C: ++px; break;
    case 0x1D: --px;
    }
}

static void pole_plot(void)
{
    pen = PEN_WOOD;
    plot();
    pen = PEN_BROWN;
    ++py;
    plot();
    --py;
}

/* Runs of the same length, each one step aside from the last. */
static void pole_line(item_t *t)
{
    uint8_t run = g(t->pic), n = g(t->pic + 1), r;

    while (n) {
        for (r = run; r; --r) {
            pole_plot();
            walk(t->a ? 0x14 : 0x1C);
            if (!--n)
                return;
        }
        walk(t->a ? 0x1C : 0x14);
        --n;
    }
}

/* The bent pole: quarters of a curve, each from a table of runs, forwards or back. */
static void pole_bend(item_t *t)
{
    uint8_t n = g(t->pic), r, forward, outer, inner;
    uint16_t ways = g2(t->pic + 1), runs = g2(t->pic + 3);

    for (;;) {
        if (g(ways) == 0xFF)
            ways = 0x9B37;
        forward = g(ways) == 0x23;
        outer = g(ways + 1);
        inner = g(ways + 2);
        walk(g(ways + 3));
        ways += 4;
        runs += forward ? 1 : -1;
        for (;;) {
            r = g(runs);
            if (r == 0xFF)
                break;
            for (; r; --r) {
                pole_plot();
                walk(inner);
                if (!--n)
                    return;
            }
            walk(outer);
            runs += forward ? 1 : -1;
            if (!--n)
                return;
        }
    }
}

static void javelin_draw(item_t *t)
{
    uint8_t run = g(t->pic), r = run, n = t->a;

    for (; n; --n) {
        pen = n < 7 ? PEN_WHITE : n > 18 && n < 26 ? PEN_RED : PEN_LIGHT;
        plot();
        if (!--r) {
            py -= (int8_t)t->b;
            r = run;
        }
        ++px;
    }
}

static void item_line(item_t *t)
{
    uint8_t n;

    px = between(t->was_x, t->x);
    py = between(t->was_y, t->y);
    pen = PEN_WHITE;
    switch (t->kind) {
    case T_DOWN:
        pen = t->b ? PEN_LIGHT : PEN_WHITE;
        line_down(t->a);
        break;
    case T_UP:
        pen = PEN_LIGHT;
        py -= t->a - 1;
        line_down(t->a);
        break;
    case T_RIGHT:
        for (n = t->a; n; --n, ++px) {
            pen = n & 2 ? PEN_RED : PEN_WHITE;
            plot();
        }
        break;
    case T_SLANT:
        for (n = t->a; n; --n, ++px, ++py)
            plot();
        break;
    case T_TAPE:
        for (n = 0; n != 16; ++n) {
            pen = n & 2 ? PEN_RED : PEN_WHITE;
            plot();
            ++py;
            px += n & 1;
        }
        break;
    case T_SHAPE:
        javelin_draw(t);
        break;
    case T_POLE:
        pole_line(t);
        break;
    case T_BEND:
        pole_bend(t);
        break;
    case T_MARK:
        line_down(8);
    }
}

/* again: no line has moved since the last picture, and its tiles are still there. */
static void lines_draw(uint8_t again)
{
    uint8_t n, cell;
    item_t *t = now;

    if (!again) {
        memset(cell_tile, 0xFF, 16 * 12);
        line_tiles = 0;
        last_cell = 0xFF;
        ZXN_WRITE_MMU2(PAGE_LINES);
        for (n = now_n; n; --n, ++t)
            if (t->kind != T_PICTURE)
                item_line(t);
    }
    ZXN_WRITE_MMU2(PAGE_LINES);
    for (n = 0; n != line_tiles && pattern < 64; ++n) {
        cell = tile_cell[n];
        sprite_add((cell & 15) << 4, cell & 0xF0, 0x30, tile_send(SP_PTR(WIN_TO) + ((uint16_t)n << 7)));
    }
}

static uint8_t is_board(const item_t *t)
{
    return t->who == 4 || t->who == 5;
}

/* ---- the pit and the mat come in from the right ---- */

static uint8_t strip_from;              /* in pixels, 0 for none on the screen */

static void strip_frame(void)
{
    uint8_t cells = scene_now == S_FIELD || scene_now == S_EVENT ? pit_x < mat_x ? pit_x : mat_x : 32, x;

    if (cells >= 32) {
        strip_from = 0;
        return;
    }
    x = cells << 3;
    if (since_step < step_time && strip_from && strip_from > x)
        x += (uint8_t)((step_time - since_step) * 8 / step_time);
    if (!strip_from || x < strip_from) {
        strip_show(x, strip_from);
        strip_from = x;
    }
}

/* The next picture, and the wait for the beam. */
void sprites_frame(void)
{
    static uint8_t started, last_frame;
    item_t *t;
    uint8_t n, again;

    if (!started) {
        started = 1;
        now = items_a;
        next = items_b;
        now_n = 0;
    }
    if (all_there) {
        all_there = 0;
        since_step = 255;
    }
    n = since_step > step_time;
    if (steady && changed()) {
        snapshot();
        n = 0;
    }
    again = n;
    bank_half ^= 64;
    pattern = sprites = 0;
    attribute = sprite_bytes;
    /* the first is in front: the athletes, then the lines, then the boards */
    for (n = now_n, t = now; n; --n, ++t)
        if (t->kind == T_PICTURE && !is_board(t))
            pose_draw(t);
    lines_draw(again);
    for (n = now_n, t = now; n; --n, ++t)
        if (t->kind == T_PICTURE && is_board(t))
            pose_draw(t);
    strip_frame();
    if (crowd_up != crowd_is_up)
        crowd_show(crowd_up);
    frame_wait();
    sprites_send(sprites);
    scroll_set(scene_now < S_EVENT ? 0 : crowd_x, scene_now == S_TITLE ? title_x : 0);
    n = frames - last_frame;
    last_frame = frames;
    since_step = since_step + n < since_step ? 255 : since_step + n;
}
