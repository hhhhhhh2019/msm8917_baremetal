#ifndef STRING_H_
#define STRING_H_

size_t strlen(const char*);
size_t strnlen(const char*, size_t n);
size_t strlen_utf16(const u16*);
int strcmp(const char* s1, const char* s2);
int strncmp(const char* s1, const char* s2, size_t n);
int strcmp_utf16(const u16* s1, const u16* s2);
char* strchr(const char*, int c);
char* strstr(const char* haystack, const char* needle);
char* strrchr(const char*, int c);

void* memcpy(void* dest, void* src, size_t n);
void* memmove(void* dest, void* src, size_t n);
void* memset(void* a, int c, size_t n);
int memcmp(void* s1, void* s2, size_t n);
void* memchr(void* s, int c, size_t n);

bool is_digit(char);

i32 atoi_end(const char*, const char** end_ptr);
i64 atol_end(const char*, const char** end_ptr);

#endif // STRING_H_
