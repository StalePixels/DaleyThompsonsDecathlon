/* The start of the view, and its picture for each frame. */
#include "file/file.h"
#include "palette/palette.h"
#include "view.h"
#include "own.h"

/* The masks and colours are in the NEX after the program: gfx/poses.msk,
 * gfx/layer2.msk, and the two palettes. OWN_SIZE is their length. */
void *view_start(void)
{
    uint8_t n, k, b, w, h, x, *to;
    uint16_t i, size, at, a;

    ZXN_WRITE_MMU2(10);
    sp_nex_data_seek(0UL - OWN_SIZE);
    poses_read();
    /* logo, crowd, and the crowd that jumps: a mask over the original's bits, in rows */
    at = 0;
    for (n = 0; n != 3; ++n) {
        a = n == 0 ? 0xB9E8 : n == 1 ? 0xDF40 : 0xF7A8;
        w = n ? 8 : 27;
        h = n ? 16 : 24;
        size = (uint16_t)w * 8 * h;
        for (i = 0; i != size; ++i) {
            if (!((uint8_t)i & 127)) {
                ZXN_WRITE_MMU2(10);
                k = size - i < 128 ? (uint8_t)(size - i) : 128;
                sp_nex_data_read(own_buffer, k);
                ZXN_WRITE_MMU2(PAGE_LAYER2);
            }
            x = (uint8_t)(i % (w * 8));
            k = (uint8_t)(i / (w * 8));
            b = x >> 3;
            if (!n)
                b = w - 1 - b;
            size = a + (uint16_t)b * h + k - ORIG_FIRST;
            ZXN_WRITE_MMU3(DATA_DAY1 + (uint8_t)(size >> 13));
            k = *SP_PTR(WIN_FROM + (size & 0x1FFF)) >> (7 - (x & 7)) & 1;
            size = (uint16_t)w * 8 * h;
            to = SP_PTR(WIN_TO) + at + i;
            *to = own_buffer[(uint8_t)i & 127] ^ (k ? 0xFF : 0);
        }
        at += size;
    }
    ZXN_WRITE_MMU2(10);
    for (n = 0; n != 8; ++n) {
        sp_nex_data_read(own_buffer, 128);
        ZXN_NEXTREGA(REG_PALETTE_CONTROL, n < 4 ? RPC_SELECT_SPRITES_PALETTE_0 : RPC_SELECT_LAYER_2_PALETTE_1);
        ZXN_NEXTREGA(REG_PALETTE_INDEX, (n & 3) << 6);
        for (k = 0; k != 128; ++k)
            ZXN_NEXTREGA(REG_PALETTE_VALUE_16, own_buffer[k]);
    }
    return 0;
}

void *view_frame(void)
{
    sprites_frame();
    return 0;
}
