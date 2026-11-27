#ifndef UTILS_H_
#define UTILS_H_

#define bits(n, e, s) (((n) >> (s)) & (1 << ((e) - (s) + 1)) - 1)

void hang();
void* memcpy(void* dest, void* src, size_t n);
void delay_us(u32);

#endif // UTILS_H_
