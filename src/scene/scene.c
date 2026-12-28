/* The pictures behind the things: drawn in a clean copy, then shown. */
#include <intrinsic.h>

#include "dma/dma.h"
#include "scene.h"

uint8_t field_on;
static uint8_t ink_room[24];
uint8_t *ink_row = ink_room;

/* ---- colours from 96: red, green and blue, 0 to 7 ---- */

#define C_GRASS   160       /* two stripes of 8, far to near */
#define C_SKY     176       /* 8, top to horizon */
#define C_WALL    184
#define C_TRACK   192
#define C_LANE    195
#define C_INFO    200
#define C_PANEL   206
#define C_SAND    212
#define C_MAT     218
#define C_GOLD    228
#define C_STONE   236
#define C_BAR     244
#define C_LAST    256

/* WORKAROUND(z88dk const-sum-overflow-warning): the plain form is  C_X + n.
 * zsdcc warns of an overflow for a sum that fits. */
#define HUE(c, n) ((uint8_t)((c) + (n)))

static const uint16_t inks_room[8][2] = {        /* the first and the last of a ramp, 0RGB */
    { 0x000, 0x012 }, { 0x237, 0x115 }, { 0x744, 0x600 }, { 0x747, 0x506 },
    { 0x474, 0x050 }, { 0x377, 0x156 }, { 0x776, 0x740 }, { 0x777, 0x556 } };

static const uint16_t field_room[] = {           /* from C_GRASS, 0x8000: leave it */
    0x131, 0x141, 0x141, 0x142, 0x242, 0x252, 0x252, 0x262,
    0x121, 0x131, 0x131, 0x132, 0x232, 0x242, 0x242, 0x252,
    0x013, 0x013, 0x024, 0x024, 0x135, 0x135, 0x246, 0x357,
    0x124, 0x235, 0x346, 0x013, 0x023, 0x456, 0x012, 0x777,
    0x521, 0x632, 0x411, 0x776, 0x310, 0x110, 0x222, 0x333,
    0x363, 0x363, 0x474, 0x363, 0x363, 0x141,
    0x400, 0x500, 0x600, 0x300, 0x711, 0x777,
    0x763, 0x752, 0x641, 0x774, 0x530, 0x420,
    0x426, 0x537, 0x315, 0x204, 0x746, 0x103,
    0, 0, 0, 0x8000,                        /* 224 to 227 */
    0x774, 0x763, 0x751, 0x640, 0x520, 0x410, 0x300, 0x200,
    0x666, 0x445, 0x444, 0x333, 0x700, 0x500, 0x066, 0x044,
    0x070, 0x170, 0x370, 0x570, 0x770, 0x760, 0x750, 0x740, 0x730, 0x710, 0x700, 0x222 };

static const uint16_t (*inks)[2] = inks_room;
BANK_TABLE(uint16_t, field);

static void entry(uint16_t c)
{
    ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (uint8_t)(c >> 3) & 0xE0 | (uint8_t)(c >> 2) & 0x1C | (uint8_t)c >> 1 & 3);
    ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (uint8_t)c & 1);
}

static uint8_t part(uint8_t a, uint8_t b, uint8_t n)
{
    return a > b ? a - (uint8_t)((a - b) * n + 3) / 7 : a + (uint8_t)((b - a) * n + 3) / 7;
}

/* The game's colours go in the second palette, which shows from then on. The
 * loading screen has the first. */
void *view_colours(void)
{
    uint8_t i, n;
    uint16_t a, b;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_1);
    ZXN_NEXTREG(REG_PALETTE_INDEX, C_INK);
    for (i = 0; i != 8; ++i) {
        a = inks[i][0];
        b = inks[i][1];
        for (n = 0; n != 8; ++n)
            entry((uint16_t)part(a >> 8, b >> 8, n) << 8 | part((uint8_t)a >> 4, (uint8_t)b >> 4, n) << 4 | part(a & 15, b & 15, n));
    }
    for (i = 0; i != sizeof(field_room) / 2; ++i)
        if (field[i] == 0x8000) {
            ZXN_NEXTREG(REG_PALETTE_VALUE_16, 0xE3);
            ZXN_NEXTREG(REG_PALETTE_VALUE_16, 1);
        } else
            entry(field[i]);
    return 0;
}

/* ---- the two copies ---- */

uint8_t *to_clean(uint8_t y)
{
    ZXN_WRITE_MMU2(PAGE_CLEAN + (y >> 5));
    return SP_PTR(WIN_TO + ((uint16_t)(y & 31) << 8));
}

uint8_t *to_screen(uint8_t y)
{
    ZXN_WRITE_MMU2(SPO_PAGE_L2 + (y >> 5));
    return SP_PTR(WIN_TO + ((uint16_t)(y & 31) << 8));
}

void clean_put(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t *to;
    uint16_t n = w ? w : 256;

    if (n > 256 - x)
        n = 256 - x;
    for (; h && y < 192; --h, ++y) {
        ZXN_WRITE_MMU3(PAGE_CLEAN + (y >> 5));
        to = to_screen(y) + x;
        sp_dma_copy(to + 0x2000, to, n);
    }
}

void clean_show(uint8_t y, uint8_t rows)
{
    clean_put(0, y, 0, rows);
}

static void rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t c)
{
    for (; h; --h, ++y)
        sp_dma_fill(to_clean(y) + x, w ? w : 256, c);
}

/* A plate with a light edge at the top and left, and a dark one. */
static void plate(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t face, uint8_t light_c, uint8_t dark)
{
    rect(x, y, w, h, face);
    rect(x, y, w, 1, light_c);
    rect(x, y, 1, h, light_c);
    rect(x, y + h - 1, w, 1, dark);
    rect(x + w - 1, y, 1, h, dark);
}

static uint8_t hash(uint8_t x, uint8_t y)
{
    uint8_t v = x * 29 ^ y * 71;

    v ^= v >> 3;
    return v * 53 ^ v >> 4;
}

static void discus_lines(void);

/* ---- the field ---- */

/* The back rows of the crowd: a head and a coat for each place of 6 by 8 pixels. */
static void crowd_back(uint8_t y0)
{
    uint8_t r, i, seat, v, y, row, skin, coat, hair, *to;
    uint16_t x;

    for (r = 0; r != 16; ++r) {
        to = to_clean(y0 + r);
        sp_dma_fill(to, 256, C_CROWD_DARK);
        row = r >> 3;
        y = r & 7;
        if (!y)
            continue;
        for (x = row ? 3 : 0, seat = 0; x < 251; x += 6, ++seat) {
            v = hash(seat, row + 3);
            skin = C_CROWD_SKIN + (v & 3);
            coat = C_CROWD_COAT + (v >> 3) % C_CROWD_COATS;
            hair = C_CROWD_HAIR + (seat & 1);
            if (y < 4)
                to[x + 1] = to[x + 2] = to[x + 3] = y == 1 ? hair : skin;
            else
                for (i = 0; i != 5; ++i)
                    to[x + i] = y == 7 && i == 2 ? skin : coat;
        }
    }
}

static void crowd_front(uint8_t y0, uint8_t up)
{
    uint8_t r, n, *to;
    const uint8_t *from;

    for (r = 0; r != 16; ++r) {
        to = to_clean(y0 + r);
        ZXN_WRITE_MMU3(PAGE_LAYER2);
        from = SP_PTR(WIN_FROM) + 27 * 8 * 24 + (up ? 1024 : 0) + ((uint16_t)r << 6);
        for (n = 4; n; --n, to += 64)
            sp_dma_copy(from, to, 64);
    }
}

static uint8_t crowd_on;

void *view_crowd(void)
{
    crowd_is_up = va;
    if (crowd_on) {
        crowd_front(56, va);
        clean_show(56, 16);
    }
    return 0;
}

/* Some pixels of a row in another colour. */
static void specks(uint8_t *to, uint8_t y, uint8_t n, uint8_t c)
{
    for (; n; --n)
        to[hash(n, y)] = c;
}

/* Grass, in stripes that lean. */
static void grass_row(uint8_t y)
{
    uint8_t d = scene_now == S_DISCUS_FAR ? (y - 72) >> 4 : (y - 96) >> 3, n, c, *to = to_clean(y);
    uint16_t x, end;

    if (d > 7)
        d = 7;
    c = C_GRASS + d + ((y >> 1) & 32 ? 8 : 0);
    for (x = 0; x != 256; x = end, c ^= 8) {
        end = x ? x + 32 : 32 - ((y >> 1) & 31);
        if (end > 256)
            end = 256;
        n = (uint8_t)(end - x);
        sp_dma_fill(to + x, n, c);
    }
    if (d)
        specks(to, y, 12, C_GRASS + 7 + d);
}

/* What a row of cells is: the original has a colour for each. */
static void field_rows(uint8_t attribute, uint8_t row, uint8_t count)
{
    uint8_t y = row << 3, end = (row + count) << 3, x, c, *to, paper = attribute >> 3 & 7;

    for (; y != end; ++y) {
        row = y >> 3;
        if (paper == 2 && row < 5)
            continue;
        if (row > 4 && row < 9 && crowd_on)
            continue;
        to = to_clean(y);
        if (row > 11 && scene_now >= S_DISCUS)
            grass_row(y);
        else if (row > 20) {                         /* the board with the numbers */
            c = y == 168 ? HUE(C_INFO, 2) : y == 191 ? HUE(C_INFO, 5) : y < 172 ? HUE(C_INFO, 1) : y < 184 ? C_INFO : HUE(C_INFO, 3);
            sp_dma_fill(to, 256, c);
        } else if (row == 20) {                 /* the kerb */
            sp_dma_fill(to, 256, y == 160 ? HUE(C_TRACK, 6) : y == 167 ? HUE(C_TRACK, 7) : HUE(C_TRACK, 5));
        } else if (paper == 2) {                /* the track */
            c = y & 7;
            sp_dma_fill(to, 256, C_TRACK);
            for (x = 255; x; --x)
                if (!(hash(x, y) & 15))
                    to[x] = HUE(C_TRACK, 1) + (x & 1);
            if (c == 0 && !(y & 8) || y == 159)
                sp_dma_fill(to, 256, C_LANE);
        } else if (paper == 4)
            grass_row(y);
        else if (row > 8 && row < 12 && field_on) {   /* the wall with the boards */
            c = y == 72 ? HUE(C_WALL, 5) : y == 73 ? HUE(C_WALL, 2) : y > 93 ? HUE(C_WALL, 3) : C_WALL;
            sp_dma_fill(to, 256, c);
            if (y > 73 && y < 94)
                for (x = 31; x != 255; x += 32)
                    to[x] = HUE(C_WALL, 4);
        } else                                  /* the sky */
            sp_dma_fill(to, 256, C_SKY + (y < 72 ? 0 : (uint8_t)(y - 72) / 10));
    }
}

/* The colours of the rows: how many entries, then colour, row and count of each. */
void *view_bands(void)
{
    uint16_t a = vw;
    uint8_t n = g(a++), at, row, count, r, grass = 0;
    uint8_t k;

    if (scene_now != S_FIELD && scene_now != S_EVENT && scene_now < S_DISCUS) {
        for (; n; --n, a += 3)
            for (r = g(a + 1), count = g(a + 2); count; --count, ++r)
                ink_row[r] = g(a) & 7;
        return 0;
    }
    crowd_on = 0;
    for (k = 0; k != n; ++k) {
        row = g(a + 3 * k + 1);
        at = g(a + 3 * k);
        for (r = row, count = g(a + 3 * k + 2); count; --count, ++r) {
            if (r < 24)
                ink_row[r] = at & 7;
            /* a crowd has a row of its own colour, and the rows of the pole vault do not */
            if (r > 4 && r < 9 && at != 0x57 && crowd_there)
                crowd_on = 1;
        }
        if ((at >> 3 & 7) == 4 && row < 16)
            grass = 1;
    }
    if (scene_now == S_DISCUS_FAR)
        crowd_on = 1;
    field_on = grass || scene_now >= S_DISCUS;
    if (crowd_on) {
        crowd_back(40);
        crowd_front(56, 0);
        crowd_is_up = 0;
    }
    for (; n; --n, a += 3)
        field_rows(g(a), g(a + 1), g(a + 2));
    if (scene_now >= S_DISCUS)
        discus_lines();
    clean_show(40, 152);
    word_draw(0x75F5, F_ROM | CELLS);
    return 0;
}

/* ---- the discus from above ---- */

static void dot(uint8_t x, uint8_t y, uint8_t c)
{
    to_clean(y)[x] = c;
}

/* The arc of a circle around 54, 140, over the rows from y0 to y1, on the right. */
static void arc(uint16_t radius, uint8_t y0, uint8_t y1, uint8_t c, int16_t from)
{
    uint8_t y, d;
    uint16_t x = 0;
    uint32_t left_over;

    for (y = y0; y != y1; ++y) {
        d = y < 140 ? 140 - y : y - 140;
        left_over = (uint32_t)radius * radius - (uint16_t)d * d;
        while ((uint32_t)(x + 1) * (x + 1) <= left_over)
            ++x;
        while ((uint32_t)x * x > left_over)
            --x;
        if (from + (int16_t)x < 255) {
            dot((uint8_t)(from + x), y, c);
            dot((uint8_t)(from + x) + 1, y, c);
        }
    }
}

static void discus_lines(void)
{
    uint8_t x, y, r, d;

    if (scene_now == S_DISCUS) {
        for (y = 98; y != 183; ++y) {        /* the ring */
            d = y < 140 ? 140 - y : y - 140;
            for (r = 0; (uint16_t)r * r + (uint16_t)d * d < 43 * 43; ++r)
                ;
            rect(54 - r, y, r * 2, 1, y & 1 ? HUE(C_STONE, 1) : HUE(C_STONE, 2));
            rect(54 - r, y, 2, 1, C_WHITE);
            rect(54 + r - 2, y, 2, 1, C_WHITE);
        }
        for (x = 97; x != 252; ++x) {
            y = (uint8_t)(x - 97) >> 3;
            dot(x, 130 - y, C_WHITE);
            dot(x, 149 + y, C_WHITE);
        }
        arc(196, 111, 169, C_WHITE, 54);
        return;
    }
    x = 0;
    do {
        y = x >> 3;
        dot(x, 108 - y, C_WHITE);
        dot(x, 140 + y, C_WHITE);
    } while (++x);
    for (r = 0; r != 7; ++r)
        arc(300, 105 - r * 4, r > 5 ? 170 : 146 + r * 4, r & 1 ? C_WHITE : C_CROWD_LINE, (int16_t)r * 32 - 270);
}

/* ---- the pit and the mat ---- */

void *view_strip(void)
{
    uint8_t x = va, to_x = vb;
    uint8_t y, y0, y1, i, c, *to;
    uint8_t mat = mat_x < 32;
    uint8_t n = to_x ? to_x - x + 3 : (uint8_t)(0 - x);

    if (!n)
        return 0;
    if (n > (uint8_t)(0 - x))
        n = 0 - x;
    y0 = mat ? 136 : 128;
    y1 = mat ? 152 : 168;
    for (y = y0; y != y1; ++y) {
        to = to_screen(y) + x;
        for (i = 0; i != n; ++i) {
            if (mat)
                c = i == 0 ? HUE(C_MAT, 5) : y == y0 ? HUE(C_MAT, 4) : y < y0 + 5 ? HUE(C_MAT, 1) : y == y1 - 1 ? HUE(C_MAT, 5) : (y & 7) == 6 ? HUE(C_MAT, 3) : C_MAT;
            else {
                c = hash(x + i + pit_x * 8, y);
                c = i == 0 || y == y0 ? C_LANE : y == y0 + 1 ? HUE(C_SAND, 5) : c < 20 ? HUE(C_SAND, 2) : c > 240 ? HUE(C_SAND, 3) : c & 1 && y & 1 ? HUE(C_SAND, 1) : C_SAND;
            }
            to[i] = c;
        }
    }
    return 0;
}

/* ---- the speed and the energy ---- */

static uint8_t bar_colour(uint8_t i)
{
    if ((i & 7) == 7)
        return C_BLACK;
    return C_BAR + (uint8_t)((uint16_t)i * 11 / 64);
}

void *view_bar(void)
{
    uint8_t y0 = vb ? 177 : 185, y, i, *to, v = va & 63;

    if (scene_now != S_FIELD && scene_now != S_EVENT && scene_now < S_DISCUS)
        return 0;
    for (y = y0; y != y0 + 6; ++y) {
        to = to_screen(y) + 48;
        for (i = 0; i != 64; ++i)
            *to++ = i < v ? bar_colour(i) : HUE(C_BAR, 11);
    }
    return 0;
}

/* ---- the whole scenes ---- */

static void panel(void)
{
    uint8_t y;

    plate(0, 0, 0, 12, HUE(C_PANEL, 2), HUE(C_PANEL, 4), HUE(C_PANEL, 3));
    rect(255, 0, 1, 12, HUE(C_PANEL, 3));
    plate(0, 12, 121, 28, HUE(C_PANEL, 1), HUE(C_PANEL, 5), HUE(C_PANEL, 5));
    plate(122, 12, 134, 28, HUE(C_PANEL, 1), HUE(C_PANEL, 5), HUE(C_PANEL, 5));
    for (y = 13; y != 39; ++y) {
        rect(1, y, 119, 1, C_PANEL + (y < 20 ? 2 : y < 30 ? 1 : 0));
        rect(123, y, 132, 1, C_PANEL + (y < 20 ? 2 : y < 30 ? 1 : 0));
    }
}

static void logo_draw(void)
{
    uint8_t y;

    for (y = 0; y != 24; ++y) {
        ZXN_WRITE_MMU3(PAGE_LAYER2);
        sp_dma_copy(SP_PTR(WIN_FROM) + (uint16_t)y * 216, to_clean(24 + y) + 16, 216);
    }
}

static void screw(uint8_t x, uint8_t y)
{
    rect(x, y, 3, 3, HUE(C_GOLD, 1));
    dot(x + 1, y + 1, HUE(C_GOLD, 5));
}

static void box(uint8_t x, uint8_t y, uint8_t w, uint8_t c)
{
    plate(x, y, w, 160 - y, HUE(c, 1), c, HUE(C_STONE, 3));
    rect(x + 1, y + 1, w - 2, 3, c);
}

void *view_scene(void)
{
    uint8_t i, y;

    scene_now = va;
    if (va == S_FIELD) {
        texts_forget(40);
        rect(0, 40, 0, 152, C_BLACK);
        clean_show(40, 152);
        field_on = 0;
        return 0;
    }
    if (va >= S_DISCUS)
        return 0;                       /* the bands draw it */
    texts_forget(0);
    field_on = 0;
    rect(0, 0, 0, 192, C_BLACK);
    for (i = 0; i != 24; ++i)
        ink_row[i] = 7;
    if (va == S_EVENT)
        panel();
    else if (va != S_BLACK) {
        logo_draw();
        ink_row[1] = 5;
    }
    if (va == S_TITLE)
        for (i = 0; i != 32; ++i) {
            rect(i << 3 | 1, 152, 7, 6, C_RED);
            rect(i << 3 | 1, 152, 7, 1, HUE(C_PANEL, 4));
            rect(i << 3 | 1, 157, 7, 1, C_PANEL);
        }
    if (va == S_BOARD) {
        for (i = 0; i != 7; ++i)
            rect(56 + i, 72 + i, 136 - 2 * i, 72 - 2 * i, C_GOLD + (i < 2 ? i : i < 5 ? 2 : i));
        for (y = 79; y != 137; ++y)
            rect(63, y, 122, 1, C_PANEL + (y < 96 ? 2 : y < 118 ? 1 : 0));
        screw(67, 83);
        screw(178, 83);
        screw(67, 130);
        screw(178, 130);
    }
    if (va == S_PODIUM) {
        box(64, 136, 40, HUE(C_STONE, 4));
        box(144, 144, 40, HUE(C_STONE, 6));
        box(104, 128, 40, C_STONE);
    }
    clean_show(0, 192);
    return 0;
}

/* ---- the day, as the player chose a side of the tape ---- */

void *view_choice(void)
{
    static uint8_t k;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_ENABLE_LAYER_2_PALETTE_1);
    sprites_send(0);
    scroll_set(0, 0);
    day = 1;
    day_choose();
    va = S_BOARD;
    view_scene();
    for (k = 0; k != 24; ++k)
        ink_row[k] = 7;
    for (k = 0; k != 2; ++k) {
        /* DAY 1 and DAY 2, in the letters of the tape, with the key in front */
        p(0x8000, 88 + 24 * k);
        p(0x8001, 11);
        p(0x8002, 2 + k);
        p(0x8003, 0xFF);
        word_draw(0x8000, F_HEAVY);
        p(0x8001, 14);
        p(0x8002, 4);
        p(0x8003, 1);
        p(0x8004, 25);
        p(0x8005, 0xFF);
        word_draw(0x8000, F_WIDE);
        p(0x8001, 18);
        p(0x8002, 2 + k);
        p(0x8003, 0xFF);
        word_draw(0x8000, F_HEAVY);
    }
    while (row_read(0xF7) & 3)
        ;
    while (!(k = row_read(0xF7) & 3))
        ;
    day = k & 1 ? 1 : 2;
    return 0;
}
