/* The start-up, then the choice of the day, and the day. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <setjmp.h>
#include <z80.h>

#include "game/game.h"

static jmp_buf out;

void leave(void)
{
    longjmp(out, 1);
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    z80_outp(0xFE, 0);
    load_group(GROUP_DAY1);
    load_group(GROUP_DAY2);
    sp_far16(view_start, SP_BANK16(BANK_VIEW));
    sp_far16(view_colours, SP_BANK16(BANK_SCENE));
    machine_start();
    setjmp(out);
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    intrinsic_ei();
    sp_far16(view_choice, SP_BANK16(BANK_SCENE));
    day_choose();
    sp_far16((sp_far16_fn_t)day_run, SP_BANK16(BANK_FLOW));
    for (;;)
        ;
}
