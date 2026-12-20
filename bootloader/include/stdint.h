#ifndef STDINT_H_
#define STDINT_H_

typedef signed char i8;
typedef unsigned char u8;
typedef short i16;
typedef unsigned short u16;
typedef int i32;
typedef unsigned int u32;
typedef long i64; // надейтесь на это
typedef unsigned long u64;
typedef u64 size_t;

typedef char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long int64_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long uint64_t;
typedef unsigned long uintptr_t;

#define INT32_MAX ((1ULL << 31) - 1)

#define NULL 0

#endif // STDINT_H_
