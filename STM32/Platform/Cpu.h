/**
 * @file    Cpu.h
 * @brief   [project-specific] Cortex-M3 intrinsics (replaces CMSIS core).
 */
#ifndef CPU_H
#define CPU_H

#include "Std_Types.h"

#ifndef HOST_TEST
static inline void   Cpu_DisableIrq(void) { __asm volatile ("cpsid i" ::: "memory"); }
static inline void   Cpu_EnableIrq(void)  { __asm volatile ("cpsie i" ::: "memory"); }
static inline void   Cpu_Dsb(void)        { __asm volatile ("dsb 0xF" ::: "memory"); }
static inline void   Cpu_Isb(void)        { __asm volatile ("isb 0xF" ::: "memory"); }
static inline uint32 Cpu_GetPrimask(void)
{
    uint32 r;
    __asm volatile ("mrs %0, primask" : "=r" (r) :: "memory");
    return r;
}
static inline void   Cpu_SetPrimask(uint32 v) { __asm volatile ("msr primask, %0" :: "r" (v) : "memory"); }
#else
static inline void   Cpu_DisableIrq(void) {}
static inline void   Cpu_EnableIrq(void)  {}
static inline void   Cpu_Dsb(void)        {}
static inline void   Cpu_Isb(void)        {}
static inline uint32 Cpu_GetPrimask(void) { return 0u; }
static inline void   Cpu_SetPrimask(uint32 v) { (void)v; }
#endif

#endif /* CPU_H */
