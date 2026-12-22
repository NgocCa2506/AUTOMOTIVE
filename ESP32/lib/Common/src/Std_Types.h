/**
 * @file    Std_Types.h
 * @brief   AUTOSAR standard types (SWS_StandardTypes) for the ESP32 gateway.
 */
#ifndef STD_TYPES_H
#define STD_TYPES_H

#include <stdint.h>
#include <stddef.h>

typedef uint8_t   uint8;
typedef uint16_t  uint16;
typedef uint32_t  uint32;
typedef int8_t    sint8;
typedef int16_t   sint16;
typedef int32_t   sint32;
typedef bool      boolean;
typedef uint8     Std_ReturnType;

#ifndef E_OK
#define E_OK        ((Std_ReturnType)0x00u)
#endif
#ifndef E_NOT_OK
#define E_NOT_OK    ((Std_ReturnType)0x01u)
#endif
#ifndef TRUE
#define TRUE        ((boolean)1u)
#endif
#ifndef FALSE
#define FALSE       ((boolean)0u)
#endif
#define STD_HIGH    1u
#define STD_LOW     0u
#ifndef NULL_PTR
#define NULL_PTR    ((void *)0)
#endif

#endif /* STD_TYPES_H */
