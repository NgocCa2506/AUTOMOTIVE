/**
 * @file    InfraApi.h
 * @brief   [Infra, non-AUTOSAR] plain C++ entry points of the connectivity services used by the RTE
 *          (no Arduino types here, so the RTE builds on the PC for the co-simulation). Phase 9.
 */
#ifndef INFRA_API_H
#define INFRA_API_H

bool Infra_CatalogRefresh(void);                              /* SupabasePoller::fetchCatalog   */
bool Infra_Download(const char *url, const char *path);       /* FirmwareDownloader::downloadTo */

#endif
