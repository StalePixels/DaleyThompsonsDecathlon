/* The controls that the player chooses. machine.c reads them. */
#include "game/game.h"

void keys_choose(uint8_t c)
{
    uint8_t i;

    control = c;
    for (i = 0; i != 3; ++i)
        if (c == KEYS_SELF) {
            key_row[i] = 0x7F;
            key_bit[i] = i == 0 ? 8 : i == 1 ? 4 : 2;
        } else {                        /* Protek: 5, 8 and 0. Sinclair: 6, 7 and 0 */
            key_row[i] = c == 3 && !i ? 0xF7 : 0xEF;
            key_bit[i] = i == 0 ? 16 : i == 2 ? 1 : c == 3 ? 4 : 8;
        }
}

uint8_t menu_key(void)
{
    uint8_t k = row_read(0xF7), n;

    if (k & 16)
        return 5;
    for (n = 1; n != 5; ++n, k >>= 1)
        if (k & 1)
            return n;
    return 0;
}

uint8_t yes_key(void)
{
    if (row_read(0xDF) & 16)
        return 1;
    return row_read(0x7F) & 8 ? 2 : 0;
}

/* The original's table of the names of the keys: five for each row, SPACE's row last. */
#define KEY_NAMES (day == 1 ? 0xAEE1 : 0xAED4)

uint8_t key_code(void)
{
    uint8_t r, b, k;

    for (r = 8; r; --r) {
        k = row_read(~(1 << (r - 1)));
        for (b = 5; b; --b)
            if (k & 1 << (b - 1))
                return g(KEY_NAMES + (r - 1) * 5 + b - 1);
    }
    return 0xFF;
}

void key_set(uint8_t n, uint8_t code)
{
    uint8_t i;

    for (i = 0; i != 40; ++i)
        if (g(KEY_NAMES + i) == code) {
            key_row[n] = ~(1 << (i / 5));
            key_bit[n] = 1 << (i % 5);
            return;
        }
}
