/**
 * @file    Can.h
 * @brief   CAN driver (AUTOSAR Can, simplified) on the ESP32 TWAI controller.
 *          500 kbit/s, 11-bit IDs, 1 hardware TX object, RX polled by Can_MainFunction_Read
 *          (called from the BSW task of EcuM) -> CanIf_RxIndication().
 */
#ifndef CAN_H
#define CAN_H

#include "ComStack_Types.h"

Std_ReturnType Can_Init(void);
boolean        Can_IsReady(void);
Std_ReturnType Can_Write(uint16 canId, uint8 dlc, const uint8 *data);   /* blocking max 50 ms */
void           Can_MainFunction_Read(uint32 waitMs);                    /* waits for the first frame */
void           Can_MainFunction_BusOff(void);                           /* recovery */
uint32         Can_GetRxCount(void);
uint32         Can_GetTxErrorCount(void);

#endif
