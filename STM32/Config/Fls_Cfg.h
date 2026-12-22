/**
 * @file    Fls_Cfg.h
 * @brief   Flash windows each image may erase/write (defense in depth).
 *          The bootloader region is never in any window.
 */
#ifndef FLS_CFG_H
#define FLS_CFG_H

#include "Fls.h"

extern const Fls_WindowType Fls_Windows[];
extern const uint8          Fls_NumWindows;

#endif /* FLS_CFG_H */
