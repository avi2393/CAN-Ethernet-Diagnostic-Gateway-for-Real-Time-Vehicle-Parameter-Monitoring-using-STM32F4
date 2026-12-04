/**
 * @file    delay_us.h
 * @brief   Microsecond busy-wait delay using a free-running 1 MHz timer (TIM3).
 */
#ifndef DELAY_US_H
#define DELAY_US_H

#include "main.h"

/** Start the timer. The timer must count at 1 MHz (1 tick = 1 us). */
void DelayUs_Init(TIM_HandleTypeDef *htim);

/** Busy-wait for 'us' microseconds (1..65000). */
void DelayUs(uint16_t us);

#endif /* DELAY_US_H */
