/**
 * @file    Swc_Notification.h
 * @brief   SWC (phase 8): notification list for the IVI, built from RTE data only:
 *          - status frame of an ECU changed (DTC count / active / fault bits) or ECU came online
 *            -> read its DTCs (Rte_Call_DiagManager_ReadDtcs) -> one item per DTC (Đang lỗi / Đã hết)
 *          - battery < 20 % for 5 s (not charging) -> "Pin yếu"; >= 25 % or charging -> resolved
 *          - ECU lost on CAN (ECU power on, no OTA) -> "MCUx mất kết nối"; back -> resolved
 *          - OTA finished -> success / failure item
 *          10 items, read / unread, persisted in NVS (Rte_Call_NotifStore_*). Logic: Notification_Logic.
 *          Runs in the loop task (same task as Swc_IviGateway): no locking needed for the store.
 */
#ifndef SWC_NOTIFICATION_H
#define SWC_NOTIFICATION_H

#include "Rte_Types.h"

void                Swc_Notification_Init(void);
void                Swc_Notification_MainFunction(void);
const Notif::Store &Swc_Notification_GetStore(void);
boolean             Swc_Notification_MarkRead(uint16 id);
boolean             Swc_Notification_MarkAllRead(void);
boolean             Swc_Notification_Remove(uint16 id);
void                Swc_Notification_DtcCleared(uint8 ecu);
/* phase 9: thread safe (queue), applied in the next Swc_Notification_MainFunction */
void Swc_Notification_PostUpdate(uint8 ecu, const uint8 ver[3], const uint8 running[3], uint8 decision, uint8 dl, const char *msg);
void Swc_Notification_PostRemoveUpdate(uint8 ecu);
void Swc_Notification_PostOtaResult(uint8 ecu, uint8 code, const uint8 ver[3], const char *msg);

#endif
