/**
 * @file    Dcm_Mem.h
 * @brief   UDS 0x23 ReadMemoryByAddress (Dcm DSP part, Application only, phase 9).
 *
 *  Used by the ESP32 gateway to make a BACKUP of the running firmware before an OTA
 *  (the flash area App Header + Application is byte for byte an OTA file).
 *
 *  Request : 23 24 AAAAAAAA LLLL      ALFID 0x24 = 2-byte size, 4-byte address (big-endian)
 *  Response: 63 <LLLL bytes>
 *  Rules   : Extended session only; whole range inside 0x08004400..0x0800F7FF
 *            (App Header + Application); 1..256 bytes. Otherwise NRC 0x31 / 0x13 / 0x7F.
 *  Simplification: a real ECU requires SecurityAccess (0x27) before 0x23; the project
 *  dropped 0x27 (00_SYSTEM_CONTRACT.md) -> read-only access, limited to the firmware area.
 */
#ifndef DCM_MEM_H
#define DCM_MEM_H

#include "Dcm.h"

#define DCM_MEM_ALFID        0x24u
#define DCM_MEM_MAX_READ     256u

Std_ReturnType Dcm_SvcReadMemByAddr(Dcm_OpStatusType op, Dcm_MsgContextType *msg, Dcm_NegativeResponseCodeType *nrc);

#endif
