/**
 * @file    EcuM.h
 * @brief   ECU State Manager (AUTOSAR EcuM, simplified to STARTUP + RUN):
 *          initialises MCAL -> ECU abstraction -> services -> CDD -> RTE/SWCs -> Infra,
 *          starts the BSW task and runs the cyclic part from loop().
 */
#ifndef ECUM_H
#define ECUM_H

void EcuM_Init(void);          /* setup() */
void EcuM_MainFunction(void);  /* loop()  */
void EcuM_Reset(void);         /* phase 9: "Cập nhật và khởi động lại" */

#endif
