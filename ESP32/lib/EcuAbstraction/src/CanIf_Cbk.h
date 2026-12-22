/**
 * @file    CanIf_Cbk.h
 * @brief   Callback of the Can driver into CanIf.
 */
#ifndef CANIF_CBK_H
#define CANIF_CBK_H

#include "Std_Types.h"

void CanIf_RxIndication(uint16 canId, uint8 dlc, const uint8 *data);

#endif
