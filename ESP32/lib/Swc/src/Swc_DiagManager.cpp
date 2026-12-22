#include "Swc_DiagManager.h"
#include "Rte.h"

void Swc_DiagManager_Init(void) {}

sint32 Swc_DiagManager_ReadDtcs(uint8 ecu, Rte_DtcType *out, uint8 max)
{
    if (Rte_Call_DiagTester_Lock(0u) == FALSE) { return RTE_E_BUSY; }
    DiagTester::Uds uds(Rte_Call_DiagTester_GetLink());
    sint32 n = DiagTester::readDtcs(uds, ecu, out, max);
    Rte_Call_DiagTester_Unlock();
    return n;
}

sint32 Swc_DiagManager_ClearDtcs(uint8 ecu)
{
    if (Rte_Call_DiagTester_Lock(0u) == FALSE) { return RTE_E_BUSY; }
    DiagTester::Uds uds(Rte_Call_DiagTester_GetLink());
    sint32 r = DiagTester::clearDtcs(uds, ecu);
    Rte_Call_DiagTester_Unlock();
    return r;
}

boolean Swc_DiagManager_ReadInfo(uint8 ecu, Rte_EcuInfoType *info)
{
    info->ok = false;
    if (Rte_Call_DiagTester_Lock(0u) == FALSE) { return FALSE; }
    DiagTester::Uds uds(Rte_Call_DiagTester_GetLink());
    boolean ok = DiagTester::readInfo(uds, ecu, *info) ? TRUE : FALSE;
    Rte_Call_DiagTester_Unlock();
    return ok;
}
