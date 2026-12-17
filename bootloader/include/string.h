#ifndef STRING_H_
#define STRING_H_

size_t strlen(const char*);
size_t strlen_utf16(const u16*);
int strcmp(const char *s1, const char *s2);
int strcmp_utf16(const u16 *s1, const u16 *s2);

bool is_digit(char);

i32 atoi(const char*, const char** end_ptr);
i64 atol(const char*, const char** end_ptr);

#endif // STRING_H_
