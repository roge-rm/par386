#ifndef CE_PLATFORM_H
#define CE_PLATFORM_H

#include <windows.h>
#include <stdint.h>
#include <string.h>

/* Types and calls shared with the Palm game controller. */
typedef uint8_t Boolean;
typedef uint8_t UInt8;
typedef uint16_t UInt16;
typedef int16_t Int16;
typedef uint32_t UInt32;
typedef int32_t Int32;
typedef void *MemPtr;
typedef int Err;
#define true 1
#define false 0
#define errNone 0
#define MemSet(p,n,v) memset(p,v,n)
#define MemMove memmove
#define MemCmp memcmp
#define StrCopy strcpy
#define StrCat strcat
#define StrLen strlen
#define StrCompare strcmp
#define StrNCompare strncmp
#define TimGetTicks GetTickCount
#define SysTicksPerSecond() 1000U

#include "storage.h"

extern HWND ce_window;
#endif
