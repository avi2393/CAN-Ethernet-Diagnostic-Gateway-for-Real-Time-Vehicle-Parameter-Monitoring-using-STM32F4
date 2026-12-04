/**
 * @file    ds18b20.h
 * @brief   DS18B20 1-Wire temperature sensor (single sensor on the bus).
 *
 * Wiring: DQ -> GPIO pin (open-drain output, 4.7 k pull-up to 3V3).
 * The driver is blocking only for the short 1-Wire time slots (< 70 us each).
 * The conversion time is NOT waited for here: call Ds18b20_StartConversion(),
 * wait (e.g. osDelay 800 ms), then Ds18b20_ReadTemp().
 * Needs delay_us (TIM3, 1 MHz).
 */
#ifndef DS18B20_H
#define DS18B20_H

#include "main.h"
#include <stdint.h>

typedef enum
{
  DS18B20_OK = 0,
  DS18B20_ERR_NO_PRESENCE,   /* no sensor answered the reset pulse */
  DS18B20_ERR_CRC            /* scratchpad CRC mismatch            */
} Ds18b20_Status_t;

void             Ds18b20_Init(GPIO_TypeDef *port, uint16_t pin);
Ds18b20_Status_t Ds18b20_StartConversion(void);
Ds18b20_Status_t Ds18b20_ReadTemp(int16_t *temp_x100);   /* degC * 100 */

#endif /* DS18B20_H */
