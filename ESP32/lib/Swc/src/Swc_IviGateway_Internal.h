/**
 * @file    Swc_IviGateway_Internal.h
 * @brief   Internal interfaces of Swc_IviGateway.
 */
#ifndef SWC_IVIGATEWAY_INTERNAL_H
#define SWC_IVIGATEWAY_INTERNAL_H

#include <ArduinoJson.h>
#include "Rte.h"

namespace IviJson {
void ecus(JsonArray arr);
void system(JsonObject obj);
void sensors(JsonObject obj);
void dtcs(JsonArray arr, const Rte_DtcType *e, int n);
void info(JsonObject obj, const Rte_EcuInfoType &i);
void ota(JsonObject obj);
void vehicle(JsonObject obj);     /* battery, tires, mirrors (phase 7) */
void notifications(JsonObject obj);   /* phase 8: {"unread":n,"items":[...]} */
void updates(JsonObject obj);         /* phase 9: offers, backup, readiness       */
void powerSeq(JsonObject obj);        /* phase 9: lock-menu sequence progress      */
}

/* Settings blob of the Qt app (phase 7): RAM copy + debounced NVS write */
void        IviSettings_Init(void);
const char *IviSettings_Get(void);              /* "" if nothing stored         */
bool        IviSettings_Set(const char *json);  /* false: too long              */
void        IviSettings_MainFunction(void);     /* writes NVS after the delay   */

void IviHttp_Init(void);
void IviSerial_Init(void);
void IviSerial_MainFunction(void);

#endif
