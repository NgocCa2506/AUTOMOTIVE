/**
 * @file    Boot_Dcm.h
 * @brief   Bootloader UDS services: 0x31 (FF00 erase, FF01 check), 0x34, 0x36, 0x37
 *          + Dcm callouts + DIDs of the bootloader image.
 */
#ifndef BOOT_DCM_H
#define BOOT_DCM_H

#include "Dcm.h"

#define BOOT_RID_ERASE_MEMORY      0xFF00u
#define BOOT_RID_CHECK_PROGRAMMING 0xFF01u
#define BOOT_MAX_BLOCK_DATA        256u                        /* data bytes per 0x36 */
#define BOOT_MAX_BLOCK_LENGTH      (BOOT_MAX_BLOCK_DATA + 2u)  /* incl. SID + BSC     */

void           Boot_Dcm_Init(void);
Std_ReturnType Boot_SvcRoutineControl(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);
Std_ReturnType Boot_SvcRequestDownload(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);
Std_ReturnType Boot_SvcTransferData(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);
Std_ReturnType Boot_SvcRequestTransferExit(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);

Std_ReturnType Boot_ReadDid_F180(uint8 *out);
Std_ReturnType Boot_ReadDid_F186(uint8 *out);
Std_ReturnType Boot_ReadDid_F189(uint8 *out);
Std_ReturnType Boot_ReadDid_F1A0(uint8 *out);

#endif /* BOOT_DCM_H */
