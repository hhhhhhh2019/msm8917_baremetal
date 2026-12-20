#include "string.h"
#include <stddef.h>

size_t strlen(const char* s) {
    size_t result = 0;
    while (*s++)
        result++;
    return result;
}

size_t strnlen(const char* s, size_t n) {
    size_t result = 0;
    for (; *s++ && n > 0; n--)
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

int strcmp(const char* s1, const char* s2) {
    while (1) {
        int v = *s1 - *s2;
        if (v != 0)
            return v;
        if (*s1 == 0 && *s2 == 0)
            return 0;
        s1++;
        s2++;
    }
}

int strncmp(const char* s1, const char* s2, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int v = *s1 - *s2;
        if (v != 0)
            return v;
        if (*s1 == 0 && *s2 == 0)
            return 0;
        s1++;
        s2++;
    }
    return 0;
}

int strcmp_utf16(const u16* s1, const u16* s2) {
    while (1) {
        int v = *s1 - *s2;
        if (v != 0)
            return v;
        if (*s1 == 0 && *s2 == 0)
            return 0;
        s1++;
        s2++;
    }
}

char* strchr(const char* s, int c) {
    return memchr((void*)s, c, strlen(s) + 1);
}

char* strstr(const char* haystack, const char* needle) {
    while (*haystack) {
        if (strncmp(haystack, needle, strlen(needle)) == 0)
            return haystack;
        haystack++;
    }
    return NULL;
}

char* strrchr(const char* s, int c) {
    for (size_t i = strlen(s) - 1; i >= 0; i--) {
        if (s[i] == c) {
            return s + i;
        }
    }
    return NULL;
}

bool is_digit(char ch) {
    return '0' <= ch && ch <= '9';
}

i32 atoi_end(const char* s, const char** end_ptr) {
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

i64 atol_end(const char* s, const char** end_ptr) {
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

void* memcpy(void* dest, void* src, size_t n) {
    for (size_t i = 0; i < n; i++)
        ((u8*)dest)[i] = ((u8*)src)[i];
    return dest;
}

void* memmove(void* dest, void* src, size_t n) {
    u8* d       = (u8*)dest;
    const u8* s = (const u8*)src;

    if (d == s || n == 0)
        return dest;

    if (d < s) {
        for (size_t i = 0; i < n; i++)
            d[i] = s[i];
    } else {
        for (size_t i = n; i > 0; i--)
            d[i - 1] = s[i - 1];
    }

    return dest;
}

void* memset(void* a, int c, size_t n) {
    for (size_t i = 0; i < n; i++)
        ((u8*)a)[i] = c;
    return a;
}

int memcmp(void* s1, void* s2, size_t n) {
    for (size_t i = 0; i < n; i++) {
        u8 k = ((u8*)s1)[i] - ((u8*)s2)[i];
        if (k != 0)
            return k;
    }
    return 0;
}

void* memchr(void* s, int c, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (*(u8*)s == (u8)c)
            return s;
        s++;
    }
    return NULL;
}
