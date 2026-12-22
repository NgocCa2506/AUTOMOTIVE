/**
 * @file    App_Dcm.h
 * @brief   Application-side Dcm callouts and DID read functions.
 */
#ifndef APP_DCM_H
#define APP_DCM_H

#include "Dcm.h"

Std_ReturnType App_ReadDid_F180(uint8 *out);
Std_ReturnType App_ReadDid_F186(uint8 *out);
Std_ReturnType App_ReadDid_F189(uint8 *out);
Std_ReturnType App_ReadDid_F1A0(uint8 *out);

#endif /* APP_DCM_H */
