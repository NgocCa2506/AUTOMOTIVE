#include "Swc_IviGateway.h"
#include "Swc_IviGateway_Internal.h"

void Swc_IviGateway_Init(void)
{
    IviHttp_Init();
    IviSerial_Init();
}

void Swc_IviGateway_MainFunction(void)
{
    IviSerial_MainFunction();
}
