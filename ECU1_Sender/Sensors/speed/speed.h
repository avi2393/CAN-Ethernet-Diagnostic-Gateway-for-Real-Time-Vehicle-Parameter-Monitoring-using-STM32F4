/**
 * @file    speed.h
 * @brief   Speed and wheel rpm from a trimpot (ADC1, polling).
 *
 * Wiring (3388 trimpot): one end 3V3, other end GND, wiper -> PA0 (ADC1_IN0).
 * This module only measures. It does not know about CAN.
 */
#ifndef SPEED_H
#define SPEED_H

#include "main.h"
#include <stdint.h>

/* ---- settings ---- */
#define SPEED_MAX_KMH        120.0f   /* pot fully up   -> 120 km/h   */
#define WHEEL_DIAMETER_IN    28.0f    /* wheel diameter in inches     */
#define SPEED_ADC_MIN        40U      /* dead zone at 0   (of 4095)   */
#define SPEED_ADC_MAX        4050U    /* dead zone at max (of 4095)   */
#define SPEED_SAMPLES        8U       /* readings averaged per update */

void     Speed_Init(ADC_HandleTypeDef *hadc);
uint8_t  Speed_Update(void);          /* 1 = ok, 0 = ADC error (old value kept) */

uint16_t Speed_GetAdc(void);          /* filtered raw ADC, 0..4095  */
uint16_t Speed_GetKmhX10(void);       /* km/h * 10                  */
uint16_t Speed_GetRpm(void);          /* wheel rpm                  */

#endif /* SPEED_H */
