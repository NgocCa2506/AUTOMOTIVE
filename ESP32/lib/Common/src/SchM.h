/**
 * @file    SchM.h
 * @brief   BSW Scheduler exclusive areas (AUTOSAR SchM, simplified).
 *          ESP32: FreeRTOS spinlock (lib/Rte/src/SchM.cpp). Host tests: no-op.
 *          Keep the protected code short (no blocking call inside).
 */
#ifndef SCHM_H
#define SCHM_H

typedef enum {
    SCHM_EA_CAN = 0,      /* Can TX bookkeeping            */
    SCHM_EA_COM,          /* Com I-PDU buffers             */
    SCHM_EA_TIMESYNC,     /* TimeSync counters             */
    SCHM_EA_SWC,          /* SWC state shared between tasks */
    SCHM_EA_COUNT
} SchM_ExclusiveAreaType;

void SchM_Enter(SchM_ExclusiveAreaType ea);
void SchM_Exit(SchM_ExclusiveAreaType ea);

#endif /* SCHM_H */
