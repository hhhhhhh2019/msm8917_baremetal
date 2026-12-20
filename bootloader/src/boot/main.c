#include "boot/mmu.h"
#include "devices/emmc.h"
#include "devices/gic.h"
#include "event_queue.h"
#include "graphics/fb.h"
#include "interrupts/interrupts.h"
#include "libfdt.h"
#include "log.h"
#include "task.h"
#include "utils.h"

extern int (*__init_array_start[])(void);
extern int (*__init_array_end[])(void);
u64 aboot_dtb_address;

void main() {
    fb_draw_at((void*)0x90001000ULL);

    puts("start\n");

    set_vector_table(&vector_table);
    gic_init();

    /*
     D or bit 9 - when it’s set to 1, debug exceptions are masked;
     A or bit 8 - when it’s set to 1, SError is masked;
     I or bit 7 - when it’s set to 1, IRQs are masked;
     F or bit 6 - when it’s set to 1, FIQs are masked.
     */
    asm volatile("msr daifclr, #15" ::: "memory");

#ifdef CONFIG_MMU
    mmu_init();

    puts("mmu finished\n");
#endif

    task_system_init();

    for (int (**foo)(void) = __init_array_start; foo < __init_array_end;
         foo++) {
        if ((*foo)())
            hang();
    }

    for (u32 i = 0; i < 16; i++) {
        if (emmc_init() == 0)
            goto emmc_ready;
    }

    hang();

emmc_ready:

    // go idle
    while (1) {
        asm volatile("wfi");
        event_send(EV_BTN_VOL_UP);
    }
}
