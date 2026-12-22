/**
 * @file    Can.h
 * @brief   CAN driver for bxCAN (AUTOSAR Can, simplified).
 *          500 kbit/s, standard 11-bit IDs, RX FIFO0 by interrupt, TX polled.
 */
#ifndef CAN_H
#define CAN_H

#include "ComStack_Types.h"

typedef enum { CAN_OK = 0, CAN_NOT_OK, CAN_BUSY } Can_ReturnType;

#define CAN_MAX_RX_FILTER_IDS   8u   /* 2 filter banks x 4 IDs (16-bit list mode) */

Std_ReturnType Can_Init(const uint16 *rxIds, uint8 numIds);
void           Can_DeInit(void);
Can_ReturnType Can_Write(PduIdType pduId, uint16 canId, uint8 dlc, const uint8 *data);
void           Can_MainFunction_Read(void);
void           Can_MainFunction_Write(void);
boolean        Can_IsBusOff(void);
uint32         Can_GetRxOverrunCount(void);

#endif /* CAN_H */
