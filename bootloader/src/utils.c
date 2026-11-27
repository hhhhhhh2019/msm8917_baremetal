#include "utils.h"

void* memcpy(void* dest, void* src, size_t n) {
    for (size_t i = 0; i < n; i++) {
        *((u8*)dest + i) = *((u8*)src + i);
    }
    return dest;
}

void delay_us(u32 us) {
    u64 f, s, n;
    asm volatile("mrs %0, cntfrq_el0" : "=r"(f));
    u64 t = f * us / 1000000;
    asm volatile("mrs %0, cntpct_el0" : "=r"(s));
    do {
        asm volatile("mrs %0, cntpct_el0" : "=r"(n));
    } while (n - s < t);
}
