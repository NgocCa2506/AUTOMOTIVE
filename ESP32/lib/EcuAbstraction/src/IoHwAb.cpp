#include "IoHwAb.h"
#include "Dio.h"
#include "Gw_Cfg.h"

static boolean iohwab_power = FALSE;

void IoHwAb_SetEcuPower(boolean on)
{
    boolean high = (on == TRUE) ? ((GW_RELAY_ACTIVE_HIGH != 0) ? TRUE : FALSE) : ((GW_RELAY_ACTIVE_HIGH != 0) ? FALSE : TRUE);
    Dio_WriteChannel(DIO_CH_ECU_RELAY, (high == TRUE) ? STD_HIGH : STD_LOW);
    iohwab_power = on;
}

void IoHwAb_Init(void)
{
    IoHwAb_SetEcuPower((GW_ECU_POWER_AT_BOOT != 0) ? TRUE : FALSE);
}

boolean IoHwAb_GetEcuPower(void) { return iohwab_power; }
