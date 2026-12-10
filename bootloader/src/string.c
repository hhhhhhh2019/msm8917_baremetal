#include "string.h"
#include <stddef.h>

size_t strlen(const char* s) {
    size_t result = 0;
    while (*s++)
        result++;
    return result;
}

size_t strlen_utf16(const u16* s) {
    size_t len = 0;
    while (*s) {
        u16 c = *s++;
        if (c >= 0xD800 && c <= 0xDBFF && (*s >= 0xDC00 && *s <= 0xDFFF)) {
            s++;
        }
        len++;
    }
    return len;
}

bool is_digit(char ch) {
    return '0' <= ch && ch <= '9';
}

i32 atoi(const char* s, const char** end_ptr) {
    i32 result = 0;
    i32 sign   = 1;

    if (*s == '-') {
        sign = -1;
        s++;
    }

    while (is_digit(*s)) {
        result = result * 10 + (*s++ - '0');
    }

    if (end_ptr != NULL) {
        *end_ptr = s;
    }

    return result * sign;
}

i64 atol(const char* s, const char** end_ptr) {
    i64 result = 0;
    i64 sign   = 1;

    if (*s == '-') {
        sign = -1;
        s++;
    }

    while (is_digit(*s)) {
        result = result * 10 + (*s++ - '0');
    }

    if (end_ptr != NULL) {
        *end_ptr = s;
    }

    return result * sign;
}
