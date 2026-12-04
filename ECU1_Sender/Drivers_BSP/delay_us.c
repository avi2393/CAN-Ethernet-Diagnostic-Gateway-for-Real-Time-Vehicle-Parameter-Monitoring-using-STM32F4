/*
 * delay_us.c
 *
 *  Created on: Oct 29, 2026
 *      Author: Avishkar
 */
/**
 * @file    delay_us.c
 * @brief   Microsecond delay. See delay_us.h.
 */
#include "delay_us.h"

static TIM_HandleTypeDef *s_tim = NULL;

void DelayUs_Init(TIM_HandleTypeDef *htim)
{
  s_tim = htim;
  (void)HAL_TIM_Base_Start(s_tim);
}

void DelayUs(uint16_t us)
{
  if (s_tim == NULL) { return; }

  __HAL_TIM_SET_COUNTER(s_tim, 0U);
  while (__HAL_TIM_GET_COUNTER(s_tim) < (uint32_t)us)
  {
    /* wait */
  }
}
