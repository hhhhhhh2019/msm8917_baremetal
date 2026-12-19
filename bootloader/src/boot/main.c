#include "boot/mmu.h"
#include "devices/emmc.h"
#include "devices/gic.h"
#include "devices/qtimer.h"
#include "disk/ext2.h"
#include "disk/gpt.h"
#include "graphics/fb.h"
#include "interrupts/interrupts.h"
#include "log.h"
#include "task.h"
#include "utils.h"
#include <string.h>

extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

struct registers* timer_handler(u32, struct registers* regs) {
    start_timer(100);
    return task_switch(regs);
}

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

    /* for (void (**foo)(void) = __init_array_start; foo < __init_array_end;
     * foo++) { */
    /*     if ((*foo)()) */
    /*         hang(); */
    /* } */

    /* gic_unmask_interrupt(QTIMER_IRQ); */
    /* set_irq_handler(QTIMER_IRQ, &timer_handler); */

    /* start_timer(100); */

    for (u32 i = 0; i < 16; i++) {
        if (emmc_init() == 0)
            goto emmc_ready;
    }

    hang();

emmc_ready:

    struct GPT* gpt = read_gpt(1);
    if (gpt == NULL)
        hang();

    u32 userdata_id = -1;

    for (u32 i = 0; i < gpt->entry_count; i++) {
        struct GPT_entry* entry = GPT_ENTRY(gpt, i);

        if (strcmp_utf16(entry->name, u"userdata") == 0) {
            userdata_id = i;
            break;
        }
    }

    if (userdata_id == -1) {
        printf("The userdata partition was not found.\n");
        hang();
    }

    u32 userdata_lba = GPT_ENTRY(gpt, userdata_id)->first_lba;

    ext2_mount(userdata_lba + 0x800);
    struct inode root;
    ext2_lookup("/", &root);
    struct inode f;
    if (!ext2_lookup("/extlinux/extlinux.conf", &f)) {
        static char cfg[8192] __attribute__((aligned(4)));
        int n  = ext2_read_file(&f, cfg, sizeof(cfg) - 1);
        cfg[n] = 0;
        puts(cfg); // конфиг загрузки
    }

    hang();
}
