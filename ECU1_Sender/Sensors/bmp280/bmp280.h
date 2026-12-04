/**
 * @file    bmp280.h
 * @brief   BMP280 driver (I2C, normal mode). Tries address 0x76 and 0x77.
 */
#ifndef BMP280_H
#define BMP280_H

#include "main.h"
#include <stdint.h>

typedef enum
{
  BMP280_OK = 0,
  BMP280_ERR_NOT_FOUND,   /* no chip answered, or wrong chip ID */
  BMP280_ERR_I2C,         /* I2C transfer failed                */
  BMP280_ERR_RANGE        /* compensation gave an invalid value */
} Bmp280_Status_t;

typedef struct
{
  int32_t  temp_x100;     /* degC * 100 */
  uint32_t press_pa;      /* Pa         */
} Bmp280_Data_t;

Bmp280_Status_t Bmp280_Init(I2C_HandleTypeDef *hi2c);
Bmp280_Status_t Bmp280_Read(Bmp280_Data_t *out);

#endif /* BMP280_H */
