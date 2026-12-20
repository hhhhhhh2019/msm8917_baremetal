#include "boot/mmu.h"
#include "devices/emmc.h"
#include "devices/gic.h"
#include "devices/qtimer.h"
#include "disk/ext2.h"
#include "disk/gpt.h"
#include "extlinux.h"
#include "graphics/fb.h"
#include "interrupts/interrupts.h"
#include "libfdt.h"
#include "log.h"
#include "string.h"
#include "task.h"
#include "tinf.h"
#include "utils.h"
#include <string.h>

static int chk(const char* what, int r) {
    if (r < 0) {
        printf("%s: %s\n", what, fdt_strerror(r));
        hang();
    }
    return r;
}

extern void (*__init_array_start[])(void);
extern void (*__init_array_end[])(void);

struct registers* timer_handler(u32, struct registers* regs) {
    start_timer(100);
    return task_switch(regs);
}

static u8* initrd_image = (u8*)0xc0000000ULL;
static u32 initrd_len;
static u8* tmp          = (u8*)0xc0000000ULL;
static u8* kernel_image = (u8*)0xc4000000ULL;
static u32 kernel_len;
static u8* dtb_image = (u8*)0xc8000000ULL;
static u64 dtb_size  = 0x4000000ULL;
u64 aboot_dtb_address;

void start_linux(u64 kernel_address, u64 dtb_address);

void dtb_disable(char* name) {
    int node = fdt_path_offset(dtb_image, name);
    if (node >= 0) {
        fdt_setprop_string(dtb_image, node, "status", "disabled");
    }
}

void patch_dtb(u64 src, u64 initrd_pa, u64 initrd_len, const char* cmdline) {
    int r = fdt_check_header((void*)src);
    if (r) {
        printf("bad dtb @%X: %s\n", src, fdt_strerror(r));
        hang();
    }

    printf("dtb @%X totalsize=%u\n", src, fdt_totalsize((void*)src));

    chk("open_into", fdt_open_into((void*)src, dtb_image, dtb_size));

    int chosen = fdt_path_offset(dtb_image, "/chosen");
    if (chosen < 0)
        chosen = chk("add chosen", fdt_add_subnode(dtb_image, 0, "chosen"));

    chk("initrd-start",
        fdt_setprop_u64(dtb_image, chosen, "linux,initrd-start", initrd_pa));
    chk("initrd-end", fdt_setprop_u64(dtb_image, chosen, "linux,initrd-end",
                                      initrd_pa + initrd_len));
    chk("bootargs", fdt_setprop_string(dtb_image, chosen, "bootargs", cmdline));

    int fb =
        chk("find fb",
            fdt_node_offset_by_compatible(dtb_image, -1, "simple-framebuffer"));
    chk("fb status", fdt_setprop_string(dtb_image, fb, "status", "okay"));

    int panel = chk(
        "find panel",
        fdt_path_offset(
            dtb_image, "/soc@0/display-subsystem@1a00000/dsi@1a94000/panel@0"));

    const char compat[] = "xiaomi,rolex-hx8394f-boe\0xiaomi,rolex-panel";
    chk("panel compat",
        fdt_setprop(dtb_image, panel, "compatible", compat, sizeof(compat)));

    int touchscreen =
        chk("find touchscreen",
            fdt_path_offset(dtb_image, "/soc@0/i2c@78b7000/touchscreen@5d"));
    chk("touchscreen status",
        fdt_setprop_string(dtb_image, touchscreen, "status", "okay"));

    /* dtb_disable("/soc@0/dma-controller@7ac4000"); */
    /* dtb_disable("/soc@0/i2c@78b6000"); */
    /* dtb_disable("/soc@0/i2c@78b7000"); */
    /* dtb_disable("/soc@0/mmc@7864900"); */

    chk("pack", fdt_pack(dtb_image));
    printf("patched: totalsize=%u initrd=%x+%x\n", fdt_totalsize(dtb_image),
           (u32)initrd_pa, (u32)initrd_len);
}

char* cfg_get_param(char* cfg, char* param) {
    char* start = strstr(cfg, param);
    if (start == NULL) {
        printf("parameter %s was not found\n", param);
        hang();
    }
    start     = strchr(start, ' ') + 1;
    char* end = strchr(start, '\n');
    *end      = 0;
    return start;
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

    if (ext2_mount(userdata_lba + 0x800)) {
        printf("failed to mount boot partition\n");
        hang();
    }
    struct inode root;
    ext2_lookup("/", &root);
    ext2_ls(&root);

    int n;

    struct inode config;
    if (ext2_lookup("/extlinux/extlinux.conf", &config)) {
        printf("failed to read bootloader configuration!\n");
        hang();
    }

    static char cfg[8192] __attribute__((aligned(4)));
    n      = ext2_read_file(&config, cfg, sizeof(cfg) - 1);
    cfg[n] = 0;
    puts(cfg);

    struct extlinux_cfg extlinux;
    parse_extlinux(cfg, &extlinux);

    const char* kernel = extlinux.entries[0].kernel;
    const char* initrd = extlinux.entries[0].initrd;

    const char* cmdline_append = ""; //"modprobe.blacklist=msm";

    char cmdline[strlen(extlinux.entries[0].append) + 1 + strlen(cmdline_append)
                 + 1];
    memcpy(cmdline, extlinux.entries[0].append,
           strlen(extlinux.entries[0].append));
    cmdline[strlen(extlinux.entries[0].append)] = ' ';
    memcpy(cmdline + strlen(extlinux.entries[0].append) + 1, cmdline_append,
           strlen(cmdline_append));
    cmdline[strlen(extlinux.entries[0].append) + 1 + strlen(cmdline_append)] =
        0;

    struct inode file;
    if (ext2_lookup(kernel, &file)) {
        printf("%s not found\n", kernel);
        hang();
    }

    printf("reading %s\n", kernel);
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

    printf("reading %s\n", initrd);
    n = ext2_read_file(&file, initrd_image, kernel_image - initrd_image);
    if (n == -1) {
        printf("failed to read %s\n", initrd);
        hang();
    }

    patch_dtb(aboot_dtb_address, (u64)initrd_image, n, cmdline);

    printf("starting linux\n");

    start_linux((u64)kernel_image, (u64)dtb_image);
}
