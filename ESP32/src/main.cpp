/**
 * @file    main.cpp
 * @brief   Arduino entry points -> EcuM (lib/Services/src/EcuM.cpp).
 *          Architecture: docs/ARCHITECTURE.md
 */
#include <Arduino.h>
#include <EcuM.h>

void setup() { EcuM_Init(); }
void loop()  { EcuM_MainFunction(); }
