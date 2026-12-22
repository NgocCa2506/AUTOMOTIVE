/**
 * @file    Fls.h
 * @brief   Internal flash driver (AUTOSAR Fls, simplified: synchronous API).
 *
 *  Safety: every erase/write is checked against the allowed windows of the
 *  current image (Config/Fls_Cfg.c). The bootloader region can never be modified.
 */
#ifndef FLS_H
#define FLS_H

#include "Std_Types.h"

typedef struct {
    uint32 start;
    uint32 size;
} Fls_WindowType;

void           Fls_Init(void);
Std_ReturnType Fls_Erase(uint32 addr, uint32 len);                  /* page aligned                    */
Std_ReturnType Fls_Write(uint32 addr, const uint8 *src, uint32 len); /* addr even; odd len -> pad 0xFF  */
Std_ReturnType Fls_Read(uint32 addr, uint8 *dst, uint32 len);
boolean        Fls_IsBlank(uint32 addr, uint32 len);
boolean        Fls_IsAllowed(uint32 addr, uint32 len);

#endif /* FLS_H */
