/**
 * @file    Lib.h
 * @brief   [project-specific] Small helper library (no newlib is linked).
 */
#ifndef LIB_H
#define LIB_H

#include "Std_Types.h"

void   Lib_MemCopy(void *dst, const void *src, uint32 len);
void   Lib_MemSet(void *dst, uint8 val, uint32 len);
sint32 Lib_MemCompare(const void *a, const void *b, uint32 len);

/* Big-endian helpers (UDS / CAN payloads are big-endian) */
static inline void   Lib_PutU16BE(uint8 *p, uint16 v) { p[0] = (uint8)(v >> 8); p[1] = (uint8)v; }
static inline void   Lib_PutU24BE(uint8 *p, uint32 v) { p[0] = (uint8)(v >> 16); p[1] = (uint8)(v >> 8); p[2] = (uint8)v; }
static inline void   Lib_PutU32BE(uint8 *p, uint32 v) { p[0] = (uint8)(v >> 24); p[1] = (uint8)(v >> 16); p[2] = (uint8)(v >> 8); p[3] = (uint8)v; }
static inline uint16 Lib_GetU16BE(const uint8 *p) { return (uint16)(((uint16)p[0] << 8) | p[1]); }
static inline uint32 Lib_GetU24BE(const uint8 *p) { return ((uint32)p[0] << 16) | ((uint32)p[1] << 8) | p[2]; }
static inline uint32 Lib_GetU32BE(const uint8 *p) { return ((uint32)p[0] << 24) | ((uint32)p[1] << 16) | ((uint32)p[2] << 8) | p[3]; }

/* Elapsed time with wrap-around safety */
static inline uint32 Lib_Elapsed(uint32 now, uint32 start) { return (uint32)(now - start); }

#endif /* LIB_H */
