/**
 * @file    Swc_IviGateway.h
 * @brief   SWC: interface to the IVI (Qt app) and the web dashboard.
 *          Data only through the RTE; the transports are project-specific I/O
 *          (Wi-Fi HTTP and USB serial are outside AUTOSAR Classic):
 *            Swc_IviGateway_Http.cpp   - REST API on the WebHost (Infra)
 *            Swc_IviGateway_Serial.cpp - JSON lines on USB serial (App_Qt Esp32Controller)
 *            Swc_IviGateway_Json.cpp   - same JSON for both
 *          API description: docs/GATEWAY_API.md
 */
#ifndef SWC_IVIGATEWAY_H
#define SWC_IVIGATEWAY_H

void Swc_IviGateway_Init(void);          /* registers HTTP routes, restores lock/light/warn */
void Swc_IviGateway_MainFunction(void);  /* serial link, periodic pushes */

#endif
