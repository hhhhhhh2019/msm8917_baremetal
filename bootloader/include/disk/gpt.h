#ifndef DISK_H_
#define DISK_H_

struct GPT_entry {
    u8 type_guid[16];
    u8 guid[16];
    u64 first_lba;
    u64 last_lba;
    u64 flags;
    u16 name[];
};

struct GPT {
    u32 crc_specified;
    u32 crc_calculated;
    u64 current_lba;
    u64 backup_lba;
    u64 table_lba;
    u32 entry_count;
    u32 entry_size;
    u32 entry_crc_specified;
    u32 entry_crc_calculated;

    u64 real_entry_size;

    struct GPT_entry entries[];
};

#define GPT_ENTRY(gpt, id) \
    ((struct GPT_entry*)(((void*)(gpt)->entries) + (gpt)->real_entry_size * (id)))
struct GPT* read_gpt(u64 lba);

#endif // DISK_H_
