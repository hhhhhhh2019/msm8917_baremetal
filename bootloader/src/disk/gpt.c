#include "disk/gpt.h"
#include "devices/emmc.h"
#include "log.h"

static u8 gpt_buf[512 * 32];
static struct GPT* gpt = NULL;
static u8 buf[512];

struct GPT* read_gpt(u64 lba) {
    if (gpt != NULL)
        return gpt;

    if (sd_read(lba, 1, (u32*)buf)) {
        printf("failed to read gpt header\n");
        return NULL;
    }

    if (buf[0] != 0x45 || buf[1] != 0x46 || buf[2] != 0x49 || buf[3] != 0x20
        || buf[4] != 0x50 || buf[5] != 0x41 || buf[6] != 0x52
        || buf[7] != 0x54) {
        printf("wrong GPT signature!\n");
        return NULL;
    }

    if (*(u32*)(buf + 8) != 0x10000) {
        printf("unsupported gpt version!\n");
        return NULL;
    }

    gpt = (void*)gpt_buf;

    gpt->crc_specified = *(u32*)(buf + 16);
    gpt->current_lba = *(u64*)(buf + 24);
    gpt->backup_lba = *(u64*)(buf + 32);
    gpt->table_lba = *(u64*)(buf + 72);
    gpt->entry_count = *(u32*)(buf + 80);
    gpt->entry_size = *(u32*)(buf + 84);
    gpt->entry_crc_specified = *(u32*)(buf + 88);

    return gpt;
}
