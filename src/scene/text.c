/* Texts in the original's own letters, on Layer 2. A text that is written again
 * goes away, as in the original: its place gets the scene back. */
#include "scene.h"

#define TEXTS 64

typedef struct { uint16_t a; uint8_t x, y, n, font; } text_t;

BANK_ARRAY(text_t, texts, TEXTS);

/* Where a font starts: the address of its first letter, which has the code 1. */
static uint16_t font_at(uint8_t font)
{
    switch (font) {
    case F_WIDE:  return 0xEFE0;
    case F_THIN:  return 0xF0B0;
    case F_SMALL: return 0xDE30;
    case F_HEAVY: return 0xDED0;
    case F_DIAL:  return day == 1 ? 0x62B5 : 0x62CB;
    case F_COMMA: return 0x85E6;
    case F_DOT:   return 0xAC1D;
    }
    return day == 1 ? 0x9974 : 0x9A43;
}

/* The ink of a cell. The letters to choose from have two in red. */
static uint8_t ink_of(uint8_t col, uint8_t y)
{
    uint8_t row = y >> 3;

    if (scene_now == S_NAMES && row > 7 && row < 24) {
        if (row == 11 && col == 5 || row == 13 && col == 3)
            return 2;
        return row == 14 && col > 12 && col < 18 ? 7 : 5;
    }
    return ink_row[row];
}

static void letter(uint8_t c, uint8_t font, uint8_t col, uint8_t y)
{
    uint8_t rows[8], r, k, ink = C_INK + (ink_of(col, y) << 3);
    uint16_t a;
    uint8_t *to;

    if (font == F_ROM) {
        a = 0x3D00 + ((uint16_t)(c - 0x20) << 3);
        for (r = 0; r != 8; ++r)
            rows[r] = *SP_PTR(a + r);
    } else {
        if (font == F_HEAVY && c >= 0xC8)
            c -= 0xC7;                  /* the names of the shift keys */
        a = font_at(font) + ((uint16_t)(c - 1) << 3);
        for (r = 0; r != 8; ++r)
            rows[r] = g(a + r);
    }
    for (r = 0; r != 8 && y < 192; ++r, ++y) {
        k = rows[r];
        if (!k)
            continue;
        to = to_screen(y) + (col << 3);
        for (; k; k <<= 1, ++to)
            if (k & 0x80)
                *to = ink + r;
    }
}

static uint8_t length(uint16_t a)
{
    uint8_t n = 0;

    while (g(a + n) != 0xFF)
        ++n;
    return n;
}

void word_draw(uint16_t a, uint8_t font)
{
    uint8_t y = g(a), x = g(a + 1), c;

    if (font & CELLS)
        y <<= 3;
    for (a += 2; (c = g(a)) != 0xFF; ++a)
        letter(c, font & ~CELLS, x++, y);
}

void *view_text(void)
{
    text_t *t = texts, *room = 0;
    uint8_t i, n, y = g(vw), x = g(vw + 1);

    if (vb & CELLS)
        y <<= 3;
    for (i = 0; i != TEXTS; ++i, ++t) {
        if (!t->n) {
            if (!room)
                room = t;
        } else if (t->a == vw && t->x == x && t->y == y) {
            clean_put(x << 3, y, t->n << 3, 8);
            n = t->n;
            t->n = 0;
            /* what was under it */
            for (i = 0, t = texts; i != TEXTS; ++i, ++t)
                if (t->n && (uint8_t)(t->y - y + 7) < 15 && t->x < x + n && x < t->x + t->n)
                    word_draw(t->a, t->font);
            return 0;
        }
    }
    if (room) {
        room->a = vw;
        room->x = x;
        room->y = y;
        room->font = vb;
        room->n = length(vw + 2);
    }
    word_draw(vw, vb);
    return 0;
}

/* The texts from this pixel row down are not on the screen any more. */
void texts_forget(uint8_t from_row)
{
    text_t *t = texts;
    uint8_t i;

    for (i = 0; i != TEXTS; ++i, ++t)
        if (t->y >= from_row)
            t->n = 0;
}

/* Digit va in two cells, one over the other, at row vb and column vc. */
void *view_big(void)
{
    uint8_t r, k, n, y = vb << 3, ink = C_INK + (ink_row[vb] << 3);
    uint16_t a = 0xDD88 + 8 + ((uint16_t)va << 4);
    uint8_t *to;

    for (r = 0; r != 16; ++r) {
        k = g(a + r);
        /* from the scene and the letter at once, so that no half of it shows */
        ZXN_WRITE_MMU3(PAGE_CLEAN + ((y + r) >> 5));
        to = to_screen(y + r) + (vc << 3);
        for (n = 8; n; --n, k <<= 1, ++to)
            *to = k & 0x80 ? ink + (r >> 1) : to[0x2000];
    }
    return 0;
}

/* A mark on the name of the key that the program asks for. */
void *view_light(void)
{
    uint8_t r, i, *to;

    for (r = 0; r != 8; ++r) {
        to = to_screen(0x58 + (va << 3) + r) + 48;
        for (i = 0; i != 8; ++i)
            *to++ = vb && i < (r < 4 ? r * 2 + 1 : 15 - r * 2) ? C_RED : C_BLACK;
    }
    return 0;
}
