#include "disk/gpt.h"
#include "devices/emmc.h"
#include "log.h"
#include "string.h"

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

    gpt->crc_specified       = *(u32*)(buf + 16);
    gpt->current_lba         = *(u64*)(buf + 24);
    gpt->backup_lba          = *(u64*)(buf + 32);
    gpt->table_lba           = *(u64*)(buf + 72);
    gpt->entry_count         = *(u32*)(buf + 80);
    gpt->entry_size          = *(u32*)(buf + 84);
    gpt->entry_crc_specified = *(u32*)(buf + 88);

    gpt->real_entry_size = sizeof(struct GPT_entry) + (gpt->entry_size - 56);

    u32 entries_per_buf = 512 / gpt->entry_size;

    for (u32 i = 0; i < gpt->entry_count; i++) {
        if (i % entries_per_buf == 0) {
            sd_read(gpt->table_lba + i / entries_per_buf, 1, (u32*)buf);
        }

        struct GPT_entry* entry =
            ((void*)gpt->entries) + gpt->real_entry_size * i;
        u64 offset = gpt->entry_size * (i % entries_per_buf);

        memcpy(entry->type_guid, buf + offset + 0, 16);
        memcpy(entry->guid, buf + offset + 16, 16);
        entry->first_lba = *(u64*)(buf + offset + 32);
        entry->last_lba  = *(u64*)(buf + offset + 40);
        entry->flags     = *(u64*)(buf + offset + 48);
        memcpy(entry->name, buf + offset + 56, gpt->entry_size - 56);

        /* for (u32 j = 0; j < 16; j++) { */
        /*     printf("%02x", entry->type_guid[j]); */
        /* } */

        /* printf(" %S\n", entry->name); */
    }

    return gpt;
}
