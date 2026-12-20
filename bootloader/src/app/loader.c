#include "app/loader.h"
#include "disk/ext2.h"
#include "disk/gpt.h"
#include "event_queue.h"
#include "extlinux.h"
#include "libfdt.h"
#include "log.h"
#include "string.h"
#include "task.h"
#include "tinf.h"
#include "utils.h"

__attribute__((constructor)) int init_loader() {
    task_create(loader_loop, NULL);
    return 0;
}

static u8* tmp     = (u8*)0xcc000000ULL;
static u64 tmp_len = 0x4000000UL;

static char cfg[8196];

static u8* initrd_image = (u8*)0xc0000000ULL;
static u64 initrd_len;

static u8* kernel_image = (u8*)0xc4000000ULL;
static u32 kernel_len;

static u8* dtb_image = (u8*)0xc8000000ULL;
static u64 dtb_size  = 0x4000000ULL;

u64 aboot_dtb_address;

void start_linux(u64 kernel_address, u64 dtb_address);

static int chk(const char* what, int r) {
    if (r < 0) {
        printf("%s: %s\n", what, fdt_strerror(r));
        task_exit();
    }
    return r;
}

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
        task_exit();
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

void loader_loop(void*) {
    struct GPT* gpt = read_gpt(1);
    if (gpt == NULL) {
        printf("Failed to read GPT\n");
        task_exit();
    }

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
        task_exit();
    }

    u32 userdata_lba = GPT_ENTRY(gpt, userdata_id)->first_lba;

    if (ext2_mount(userdata_lba + 0x800)) {
        printf("failed to mount boot partition\n");
        task_exit();
    }
    struct inode root;
    ext2_lookup("/", &root);

    int n;

    struct inode config;
    if (ext2_lookup("/extlinux/extlinux.conf", &config)) {
        printf("failed to read bootloader configuration!\n");
        task_exit();
    }

    n      = ext2_read_file(&config, cfg, sizeof(cfg));
    cfg[n] = 0;

    struct extlinux_cfg extlinux;
    parse_extlinux(cfg, &extlinux);

    const char* kernel = extlinux.entries[0].kernel;
    const char* initrd = extlinux.entries[0].initrd;

    const char* cmdline_append = ""; //"modprobe.blacklist=msm";

    char cmdline[strlen(extlinux.entries[0].append) + 1 + strlen(cmdline_append)
                 + 1];
    memcpy(cmdline, (void*)extlinux.entries[0].append,
           strlen(extlinux.entries[0].append));
    cmdline[strlen(extlinux.entries[0].append)] = ' ';
    memcpy(cmdline + strlen(extlinux.entries[0].append) + 1,
           (void*)cmdline_append, strlen(cmdline_append));
    cmdline[strlen(extlinux.entries[0].append) + 1 + strlen(cmdline_append)] =
        0;

    struct inode file;
    if (ext2_lookup(kernel, &file)) {
        printf("%s not found\n", kernel);
        task_exit();
    }

    printf("reading %s\n", kernel);
    n = ext2_read_file(&file, tmp, kernel_image - tmp);
    if (n == -1) {
        printf("failed to read %s\n", kernel);
        task_exit();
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
        task_exit();
    }

    if (ext2_lookup(initrd, &file)) {
        printf("%s not found\n", initrd);
        task_exit();
    }

    printf("reading %s\n", initrd);
    n = ext2_read_file(&file, initrd_image, kernel_image - initrd_image);
    if (n == -1) {
        printf("failed to read %s\n", initrd);
        task_exit();
    }

    patch_dtb(aboot_dtb_address, (u64)initrd_image, n, cmdline);

    printf("dtb patched\n");

    event_subscribe(EV_BTN_POWER);

    printf("Linux is ready\n");

    while (event_wait() == EV_BTN_POWER)
        start_linux((u64)kernel_image, (u64)dtb_image);
}
