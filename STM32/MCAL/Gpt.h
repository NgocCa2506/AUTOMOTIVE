/**
 * @file    Gpt.h
 * @brief   [project-specific] 1 ms system tick on SysTick (Os-counter replacement).
 */
#ifndef GPT_H
#define GPT_H

#include "Std_Types.h"

void   Gpt_Init(void);
void   Gpt_DeInit(void);
uint32 Gpt_GetTickMs(void);
void   Gpt_DelayMs(uint32 ms);

#endif /* GPT_H */
