#include "boot/mmu.h"
#include "devices/emmc.h"
#include "devices/gic.h"
#include "devices/qtimer.h"
#include "disk/ext2.h"
#include "disk/gpt.h"
#include "graphics/fb.h"
#include "interrupts/interrupts.h"
#include "log.h"
#include "string.h"
#include "task.h"
#include "tinf.h"
#include "utils.h"

extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

struct registers* timer_handler(u32, struct registers* regs) {
    start_timer(100);
    return task_switch(regs);
}

static u8* initrd_image = (u8*)0xc0000000ULL;
static u8* tmp          = (u8*)0xc0000000ULL;
static u8* kernel_image = (u8*)0xc4000000ULL;
static u32 kernel_len;
u64 dtb_address;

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

    if (ext2_mount(userdata_lba + 0x800)) {
        printf("failed to mount boot partition\n");
        hang();
    }
    struct inode root;
    ext2_lookup("/", &root);
    ext2_ls(&root);

    char* kernel = "/vmlinuz";
    char* initrd = "/initramfs";
    char* dtb    = "/";

    int n;

    // TODO: parsing extlinux.conf
    struct inode config;
    if (ext2_lookup("/extlinux/extlinux.conf", &config)) {
        printf("failed to read bootloader configuration!\n");
        hang();
    }

    static char cfg[8192] __attribute__((aligned(4)));
    n      = ext2_read_file(&config, cfg, sizeof(cfg) - 1);
    cfg[n] = 0;
    puts(cfg);

    struct inode file;
    if (ext2_lookup(kernel, &file)) {
        printf("%s not found\n", kernel);
        hang();
    }

    n = ext2_read_file(&file, tmp, kernel_image - tmp);
    if (n == -1) {
        printf("failed to read %s\n", kernel);
        hang();
    }

    if (tmp[0] == 0x1f && tmp[1] == 0x8b) { // gzip
        kernel_len = 0x8000000;             // 128 Mib
        int status = tinf_gzip_uncompress(kernel_image, &kernel_len, tmp, n);
        printf("gzip status: %d\n", status);
    } else {
        memcpy(kernel_image, tmp, n);
        kernel_len = n;
    }

    if (le32(kernel_image + 8 * 7) != 0x644d5241) {
        printf("EFI image is not supported\n");
        hang();
    }

    if (ext2_lookup(initrd, &file)) {
        printf("%s not found\n", initrd);
        hang();
    }

    n = ext2_read_file(&file, initrd_image, kernel_image - initrd_image);
    if (n == -1) {
        printf("failed to read %s\n", initrd);
        hang();
    }

    printf("dtb address: %X\n", dtb_address);
    hang();
}
