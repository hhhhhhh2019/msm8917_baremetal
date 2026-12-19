#include "utils.h"

void delay_us(u32 us) {
    u64 f, s, n;
    asm volatile("mrs %0, cntfrq_el0" : "=r"(f));
    u64 t = f * us / 1000000;
    asm volatile("mrs %0, cntpct_el0" : "=r"(s));
    do {
        asm volatile("mrs %0, cntpct_el0" : "=r"(n));
    } while (n - s < t);
}
