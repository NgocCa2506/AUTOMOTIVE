/**
 * @file    Wdg.h
 * @brief   Watchdog driver (IWDG, ~2 s timeout). Cannot be stopped once started.
 */
#ifndef WDG_H
#define WDG_H

void Wdg_Init(void);
void Wdg_Trigger(void);

#endif /* WDG_H */
