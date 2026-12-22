/**
 * @file    Com.h
 * @brief   Communication module (AUTOSAR Com, simplified):
 *          - static I-PDUs / signals (Config/Com_Cfg.c), byte-aligned big-endian signals
 *          - periodic TX (100 ms) I-PDUs and event-triggered I-PDUs (Com_TriggerIPDUSend)
 *          - RX I-PDU with a notification callback (time sync from the ESP32)
 */
#ifndef COM_H
#define COM_H

#include "ComStack_Types.h"
#include "Com_Cfg.h"

typedef struct {
    PduIdType canIfTxPdu;
    boolean   enabled;
    boolean   periodic;            /* FALSE: sent only by Com_TriggerIPDUSend */
    uint8     initValue;           /* fill byte at init */
} Com_IPduCfgType;

typedef struct {
    uint8 ipdu;                    /* COM_IPDU_xxx */
    uint8 startByte;               /* 0..7         */
    uint8 size;                    /* 1, 2 or 4    */
} Com_SignalCfgType;

typedef void (*Com_RxNotificationFct)(const uint8 *data, uint8 len);

extern const Com_IPduCfgType       Com_IPduCfg[COM_NUM_IPDUS];
extern const Com_SignalCfgType     Com_SignalCfg[COM_NUM_SIGNALS];
extern const Com_RxNotificationFct Com_RxNotification[COM_NUM_RX_IPDUS];

void           Com_Init(void);
void           Com_MainFunctionTx(void);                                 /* every 10 ms */
Std_ReturnType Com_SendSignal(Com_SignalIdType id, const void *data);    /* uint8 / uint16 / uint32 ptr */
Std_ReturnType Com_TriggerIPDUSend(uint8 ipdu);
const uint8   *Com_GetIPduBuffer(uint8 ipdu);                            /* test / debug */
void           Com_RxIndication(PduIdType rxPduId, const PduInfoType *info);   /* from CanIf */

#endif /* COM_H */
