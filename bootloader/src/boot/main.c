#include "boot/mmu.h"
#include "devices/emmc.h"
#include "devices/gic.h"
#include "devices/qtimer.h"
#include "graphics/fb.h"
#include "interrupts/interrupts.h"
#include "log.h"
#include "task.h"
#include "utils.h"

extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

struct registers* timer_handler(u32, struct registers* regs) {
    start_timer(100);
    return task_switch(regs);
}

u8 buf[512*2];

void main() {
    // раскомментировать, если текст не выводится
    // TODO: починить bss либо поянть, почему caret сам не обнуляется
    /* caret_move(0, 0); */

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

    /* for (void (**foo)(void) = __init_array_start; foo < __init_array_end; foo++) { */
    /*     if ((*foo)()) */
    /*         hang(); */
    /* } */

    /* gic_unmask_interrupt(QTIMER_IRQ); */
    /* set_irq_handler(QTIMER_IRQ, &timer_handler); */

    /* start_timer(100); */

    if (emmc_init())
        hang();

    sd_read(1, 2, (u32*)buf);

    for (u32 i = 0; i < sizeof(buf); i += 16) {
        printf("%04x: ", i);
        printf("%02x ", buf[i + 0]);
        printf("%02x ", buf[i + 1]);
        printf("%02x ", buf[i + 2]);
        printf("%02x ", buf[i + 3]);
        printf("%02x ", buf[i + 4]);
        printf("%02x ", buf[i + 5]);
        printf("%02x ", buf[i + 6]);
        printf("%02x ", buf[i + 7]);
        printf("%02x ", buf[i + 8]);
        printf("%02x ", buf[i + 9]);
        printf("%02x ", buf[i + 10]);
        printf("%02x ", buf[i + 11]);
        printf("%02x ", buf[i + 12]);
        printf("%02x ", buf[i + 13]);
        printf("%02x ", buf[i + 14]);
        printf("%02x\n", buf[i + 15]);
    }

    hang();
}
