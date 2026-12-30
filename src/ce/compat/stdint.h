#ifndef PAR_STDINT_H
#define PAR_STDINT_H
/* CLARM warns on every int argument passed to a 16-bit parameter. */
#ifdef ARM
#pragma warning(disable:4761)
#endif
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef unsigned int uintptr_t;
#ifndef offsetof
#define offsetof(T, m) ((unsigned int)&((T *)0)->m)
#endif
typedef __int64 int64_t;
typedef unsigned __int64 uint64_t;
#define INT16_MAX 32767
#define INT32_MAX 2147483647
#define INT32_MIN (-2147483647 - 1)
#define UINT16_MAX 65535U
#define UINT32_MAX 4294967295U
#endif
