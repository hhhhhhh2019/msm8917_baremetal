#include "disk/ext2.h"
#include "devices/emmc.h"
#include "log.h"
#include "string.h"

#define BAD 0xFFFFFFFFu

static struct {
    u32 part_lba, bs, spb, ipg, isz, fdb, incompat;
} ext2_fs;

static u8 blkbuf[4096] __attribute__((aligned(4)));
static u32 ind[3][1024];
static u32 ind_blk[3];

static inline u16 le16(const u8* p) {
    return p[0] | (p[1] << 8);
}
static inline u32 le32(const u8* p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24);
}

static int fs_read(u32 blk, u32 n, void* dst) {
    return sd_read(ext2_fs.part_lba + blk * ext2_fs.spb, n * ext2_fs.spb, dst);
}

int ext2_mount(u32 part_lba) {
    static u8 sb[1024] __attribute__((aligned(4)));
    ext2_fs.part_lba = part_lba;
    if (sd_read(part_lba + 2, 2, (u32*)sb))
        return -1;
    ext2_fs.bs = 1024u << le32(sb + 24);
    if (ext2_fs.bs > 4096)
        return -3;
    ext2_fs.spb      = ext2_fs.bs / 512;
    ext2_fs.ipg      = le32(sb + 40);
    ext2_fs.fdb      = le32(sb + 20);
    u32 rev          = le32(sb + 76);
    ext2_fs.isz      = rev ? le16(sb + 88) : 128;
    ext2_fs.incompat = rev ? le32(sb + 96) : 0;
    printf("ext2: bs=%u ipg=%u isz=%u incompat=%x\n", ext2_fs.bs, ext2_fs.ipg,
           ext2_fs.isz, ext2_fs.incompat);
    if (ext2_fs.incompat & ~(0x2u | 0x200u))
        return -4;
    for (int i = 0; i < 3; i++)
        ind_blk[i] = 0;
    return 0;
}

static int get_inode(u32 ino, struct inode* o) {
    u32 grp = (ino - 1) / ext2_fs.ipg, idx = (ino - 1) % ext2_fs.ipg;
    u32 doff = grp * 32;
    if (fs_read(ext2_fs.fdb + 1 + doff / ext2_fs.bs, 1, blkbuf))
        return -1;
    u32 itab = le32(blkbuf + doff % ext2_fs.bs + 8);
    u32 off  = idx * ext2_fs.isz;
    if (fs_read(itab + off / ext2_fs.bs, 1, blkbuf))
        return -1;
    const u8* p = blkbuf + off % ext2_fs.bs;
    o->mode     = le16(p);
    o->size     = le32(p + 4);
    o->flags    = le32(p + 32);
    for (int i = 0; i < 15; i++)
        o->block[i] = le32(p + 40 + 4 * i);
    if (o->flags & 0x80000)
        return -3; // extents (ext4)
    return 0;
}

static u32 ind_get(int lvl, u32 blk, u32 idx) {
    if (ind_blk[lvl] != blk) {
        if (fs_read(blk, 1, ind[lvl]))
            return BAD;
        ind_blk[lvl] = blk;
    }
    return ind[lvl][idx];
}

static u32 bmap(const struct inode* in, u32 l) {
    u32 ppb = ext2_fs.bs / 4, b1, b2;
    if (l < 12)
        return in->block[l];
    l -= 12;
    if (l < ppb)
        return in->block[12] ? ind_get(0, in->block[12], l) : 0;
    l -= ppb;
    if (l < ppb * ppb) {
        b1 = in->block[13] ? ind_get(0, in->block[13], l / ppb) : 0;
        if (b1 == BAD)
            return BAD;
        return b1 ? ind_get(1, b1, l % ppb) : 0;
    }
    l -= ppb * ppb;
    b1 = in->block[14] ? ind_get(0, in->block[14], l / (ppb * ppb)) : 0;
    if (b1 == BAD)
        return BAD;
    b2 = b1 ? ind_get(1, b1, (l / ppb) % ppb) : 0;
    if (b2 == BAD)
        return BAD;
    return b2 ? ind_get(2, b2, l % ppb) : 0;
}

int ext2_read_file(const struct inode* in, void* dst_, u32 max) {
    u8* dst  = dst_;
    u32 size = in->size < max ? in->size : max;
    u32 nblk = (size + ext2_fs.bs - 1) / ext2_fs.bs;
    for (u32 l = 0; l < nblk;) {
        u32 p = bmap(in, l);
        if (p == BAD)
            return -1;
        if (!p) {
            memset(dst + (u64)l * ext2_fs.bs, 0, ext2_fs.bs);
            l++;
            continue;
        } // дыра
        u32 run = 1;
        while (l + run < nblk && run < 65535 / ext2_fs.spb
               && bmap(in, l + run) == p + run)
            run++;
        if (fs_read(p, run, dst + (u64)l * ext2_fs.bs))
            return -2;
        l += run;
    }
    return size;
}

typedef int (*dir_cb)(u32 ino, const u8* name, u32 nlen, u8 type, void* ctx);

static int dir_iter(const struct inode* d, dir_cb cb, void* ctx) {
    static u8 dbuf[4096] __attribute__((aligned(4)));
    u32 nblk = (d->size + ext2_fs.bs - 1) / ext2_fs.bs;
    for (u32 l = 0; l < nblk; l++) {
        u32 p = bmap(d, l);
        if (!p)
            continue;
        if (p == BAD || fs_read(p, 1, dbuf))
            return -1;
        for (u32 o = 0; o + 8 <= ext2_fs.bs;) {
            u32 rl = le16(dbuf + o + 4);
            if (rl < 8 || o + rl > ext2_fs.bs)
                break;
            u32 ino = le32(dbuf + o);
            if (ino && cb(ino, dbuf + o + 8, dbuf[o + 6], dbuf[o + 7], ctx))
                return 1;
            o += rl;
        }
    }
    return 0;
}

struct find {
    const char* name;
    u32 nlen, ino;
};
static int find_cb(u32 ino, const u8* n, u32 nl, u8 t, void* c) {
    struct find* f = c;
    if (nl == f->nlen && !memcmp(n, f->name, nl)) {
        f->ino = ino;
        return 1;
    }
    return 0;
}
static int ls_cb(u32 ino, const u8* n, u32 nl, u8 t, void* c) {
    char s[256];
    memcpy(s, n, nl);
    s[nl] = 0;
    printf("%5u type=%u %s\n", ino, t, s);
    return 0;
}

int ext2_lookup(const char* path, struct inode* out) {
    struct inode cur;
    if (get_inode(2, &cur))
        return -1;
    while (*path) {
        while (*path == '/')
            path++;
        if (!*path)
            break;
        const char* e = path;
        while (*e && *e != '/')
            e++;
        if ((cur.mode & 0xF000) != 0x4000)
            return -3; // не каталог
        struct find f = {path, (u32)(e - path), 0};
        if (dir_iter(&cur, find_cb, &f) != 1)
            return -2; // не найдено
        if (get_inode(f.ino, &cur))
            return -1;
        path = e;
    }
    *out = cur;
    return 0;
}

void ext2_ls(const struct inode* dir) {
    dir_iter(dir, ls_cb, NULL);
}
