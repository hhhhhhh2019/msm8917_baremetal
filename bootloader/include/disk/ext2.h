#ifndef EXT2_H_
#define EXT2_H_

struct inode {
    u16 mode;
    u32 size, flags, block[15];
};

int ext2_mount(u32 part_lba);
int ext2_lookup(const char* path, struct inode* out);
int ext2_read_file(const struct inode* in, void* dst_, u32 max);
void ext2_ls(const struct inode* dir);

#endif // EXT2_H_
