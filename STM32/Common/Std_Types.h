/**
 * @file    Std_Types.h
 * @brief   AUTOSAR standard types (SWS_StandardTypes, simplified).
 */
#ifndef STD_TYPES_H
#define STD_TYPES_H

#include <stdint.h>
#include <stddef.h>

typedef uint8_t   uint8;
typedef uint16_t  uint16;
typedef uint32_t  uint32;
typedef uint64_t  uint64;
typedef int8_t    sint8;
typedef int16_t   sint16;
typedef int32_t   sint32;
typedef int64_t   sint64;
typedef uint8     boolean;

typedef uint8     Std_ReturnType;

#define E_OK        ((Std_ReturnType)0x00u)
#define E_NOT_OK    ((Std_ReturnType)0x01u)

#ifndef TRUE
#define TRUE        ((boolean)1u)
#endif
#ifndef FALSE
#define FALSE       ((boolean)0u)
#endif

#define STD_ON      1u
#define STD_OFF     0u
#define STD_HIGH    1u
#define STD_LOW     0u

#ifndef NULL_PTR
#define NULL_PTR    ((void *)0)
#endif

#endif /* STD_TYPES_H */
