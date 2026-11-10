#include "utils.h"

void* memcpy(void* dest, void* src, size_t n) {
    for (size_t i = 0; i < n; i++) {
        *((u8*)dest + i) = *((u8*)src + i);
    }
    return dest;
}
