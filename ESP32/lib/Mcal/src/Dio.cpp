#include "Dio.h"
#include <Arduino.h>

void Dio_WriteChannel(Dio_ChannelType ch, Dio_LevelType level) { digitalWrite(ch, level == STD_HIGH ? HIGH : LOW); }
Dio_LevelType Dio_ReadChannel(Dio_ChannelType ch) { return digitalRead(ch) == HIGH ? STD_HIGH : STD_LOW; }
