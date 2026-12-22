/**
 * @file    WebHost.h
 * @brief   [Infra, non-AUTOSAR] HTTP server of the gateway. Infra routes (firmware download,
 *          SPIFFS files) are registered here; vehicle routes by Swc_IviGateway.
 */
#ifndef WEB_HOST_H
#define WEB_HOST_H

#include <Arduino.h>
#include <WebServer.h>

void       WebHost_Create(int port);       /* before Rte_Start (SWCs register routes) */
void       WebHost_Start(void);            /* after Wi-Fi                              */
void       WebHost_MainFunction(void);     /* handleClient                             */
WebServer* WebHost_GetServer(void);

#endif
