/**
 * @file    Lib.c
 * @brief   [project-specific] Helper library + memcpy/memset for freestanding build.
 */
#include "Lib.h"

void Lib_MemCopy(void *dst, const void *src, uint32 len)
{
    uint8 *d = (uint8 *)dst;
    const uint8 *s = (const uint8 *)src;
    while (len-- != 0u) { *d++ = *s++; }
}

void Lib_MemSet(void *dst, uint8 val, uint32 len)
{
    uint8 *d = (uint8 *)dst;
    while (len-- != 0u) { *d++ = val; }
}

sint32 Lib_MemCompare(const void *a, const void *b, uint32 len)
{
    const uint8 *pa = (const uint8 *)a;
    const uint8 *pb = (const uint8 *)b;
    uint32 i;
    for (i = 0u; i < len; i++) {
        if (pa[i] != pb[i]) { return (sint32)pa[i] - (sint32)pb[i]; }
    }
    return 0;
}

#ifndef HOST_TEST
/* GCC may emit calls to these even with -ffreestanding (struct copy/init). */
void *memcpy(void *dst, const void *src, size_t n)  { Lib_MemCopy(dst, src, (uint32)n); return dst; }
void *memset(void *dst, int c, size_t n)            { Lib_MemSet(dst, (uint8)c, (uint32)n); return dst; }
void *memmove(void *dst, const void *src, size_t n)
{
    uint8 *d = (uint8 *)dst; const uint8 *s = (const uint8 *)src;
    if (d < s) { while (n--) { *d++ = *s++; } }
    else { d += n; s += n; while (n--) { *--d = *--s; } }
    return dst;
}
int memcmp(const void *a, const void *b, size_t n)  { return (int)Lib_MemCompare(a, b, (uint32)n); }
#endif
