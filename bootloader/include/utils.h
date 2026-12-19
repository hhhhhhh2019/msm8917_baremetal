#ifndef UTILS_H_
#define UTILS_H_

#define bits(n, e, s) (((n) >> (s)) & (1 << ((e) - (s) + 1)) - 1)

void hang();
void delay_us(u32);

static inline u16 le16(const u8* p) {
    return p[0] | (p[1] << 8);
}
static inline u32 le32(const u8* p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24);
}
static inline u64 le64(const u8* p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((u64)p[3] << 24)
         | ((u64)p[0] << 32) | ((u64)p[1] << 40) | ((u64)p[2] << 48)
         | ((u64)p[3] << 56);
}

#endif // UTILS_H_
