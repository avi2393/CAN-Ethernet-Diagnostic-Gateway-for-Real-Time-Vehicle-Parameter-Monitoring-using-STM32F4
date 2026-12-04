/**
 * @file    bmp280.c
 * @brief   BMP280 driver. See bmp280.h. Compensation = Bosch integer formulas.
 */
#include "bmp280.h"

#define BMP_ADDR_A        (0x76U << 1)
#define BMP_ADDR_B        (0x77U << 1)
#define BMP_REG_ID        0xD0U
#define BMP_REG_CALIB     0x88U
#define BMP_REG_CTRL      0xF4U
#define BMP_REG_CONFIG    0xF5U
#define BMP_REG_DATA      0xF7U
#define BMP_I2C_TIMEOUT   100U

static I2C_HandleTypeDef *s_i2c  = NULL;
static uint16_t           s_addr = BMP_ADDR_A;

static uint16_t dig_T1, dig_P1;
static int16_t  dig_T2, dig_T3, dig_P2, dig_P3, dig_P4, dig_P5, dig_P6, dig_P7, dig_P8, dig_P9;
static int32_t  t_fine;

static int32_t comp_temp(int32_t adc_T)
{
  int32_t var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) * ((int32_t)dig_T2)) >> 11;
  int32_t var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) * ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12)
                  * ((int32_t)dig_T3)) >> 14;
  t_fine = var1 + var2;
  return (t_fine * 5 + 128) >> 8;
}

static uint32_t comp_press(int32_t adc_P)
{
  int32_t  var1, var2;
  uint32_t p;

  var1 = (((int32_t)t_fine) >> 1) - (int32_t)64000;
  var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * ((int32_t)dig_P6);
  var2 = var2 + ((var1 * ((int32_t)dig_P5)) << 1);
  var2 = (var2 >> 2) + (((int32_t)dig_P4) << 16);
  var1 = (((dig_P3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3)
          + ((((int32_t)dig_P2) * var1) >> 1)) >> 18;
  var1 = ((((32768 + var1)) * ((int32_t)dig_P1)) >> 15);
  if (var1 == 0) { return 0U; }
  p = (((uint32_t)(((int32_t)1048576) - adc_P) - (uint32_t)(var2 >> 12))) * 3125U;
  if (p < 0x80000000U) { p = (p << 1) / ((uint32_t)var1); }
  else                 { p = (p / (uint32_t)var1) * 2U;   }
  var1 = (((int32_t)dig_P9) * ((int32_t)(((p >> 3) * (p >> 3)) >> 13))) >> 12;
  var2 = (((int32_t)(p >> 2)) * ((int32_t)dig_P8)) >> 13;
  p = (uint32_t)((int32_t)p + ((var1 + var2 + dig_P7) >> 4));
  return p;
}

Bmp280_Status_t Bmp280_Init(I2C_HandleTypeDef *hi2c)
{
  uint8_t  id = 0U, cal[24], v;
  uint16_t addrs[2];
  uint8_t  i, found = 0U;

  s_i2c    = hi2c;
  addrs[0] = BMP_ADDR_A;
  addrs[1] = BMP_ADDR_B;

  for (i = 0U; i < 2U; i++)
  {
    id = 0U;
    if ((HAL_I2C_Mem_Read(s_i2c, addrs[i], BMP_REG_ID, I2C_MEMADD_SIZE_8BIT,
                          &id, 1U, BMP_I2C_TIMEOUT) == HAL_OK)
        && ((id == 0x58U) || (id == 0x60U)))
    {
      s_addr = addrs[i];
      found  = 1U;
      break;
    }
  }
  if (found == 0U) { return BMP280_ERR_NOT_FOUND; }

  if (HAL_I2C_Mem_Read(s_i2c, s_addr, BMP_REG_CALIB, I2C_MEMADD_SIZE_8BIT,
                       cal, 24U, BMP_I2C_TIMEOUT) != HAL_OK)
  {
    return BMP280_ERR_I2C;
  }

  dig_T1 = (uint16_t)((cal[1]  << 8) | cal[0]);
  dig_T2 = (int16_t) ((cal[3]  << 8) | cal[2]);
  dig_T3 = (int16_t) ((cal[5]  << 8) | cal[4]);
  dig_P1 = (uint16_t)((cal[7]  << 8) | cal[6]);
  dig_P2 = (int16_t) ((cal[9]  << 8) | cal[8]);
  dig_P3 = (int16_t) ((cal[11] << 8) | cal[10]);
  dig_P4 = (int16_t) ((cal[13] << 8) | cal[12]);
  dig_P5 = (int16_t) ((cal[15] << 8) | cal[14]);
  dig_P6 = (int16_t) ((cal[17] << 8) | cal[16]);
  dig_P7 = (int16_t) ((cal[19] << 8) | cal[18]);
  dig_P8 = (int16_t) ((cal[21] << 8) | cal[20]);
  dig_P9 = (int16_t) ((cal[23] << 8) | cal[22]);

  v = 0x00U;   /* config: no filter */
  if (HAL_I2C_Mem_Write(s_i2c, s_addr, BMP_REG_CONFIG, I2C_MEMADD_SIZE_8BIT,
                        &v, 1U, BMP_I2C_TIMEOUT) != HAL_OK) { return BMP280_ERR_I2C; }
  v = 0x57U;   /* ctrl_meas: temp x2, pressure x16, normal mode */
  if (HAL_I2C_Mem_Write(s_i2c, s_addr, BMP_REG_CTRL, I2C_MEMADD_SIZE_8BIT,
                        &v, 1U, BMP_I2C_TIMEOUT) != HAL_OK) { return BMP280_ERR_I2C; }
  return BMP280_OK;
}

Bmp280_Status_t Bmp280_Read(Bmp280_Data_t *out)
{
  uint8_t d[6];
  int32_t adc_P, adc_T;

  if (s_i2c == NULL) { return BMP280_ERR_NOT_FOUND; }
  if (HAL_I2C_Mem_Read(s_i2c, s_addr, BMP_REG_DATA, I2C_MEMADD_SIZE_8BIT,
                       d, 6U, BMP_I2C_TIMEOUT) != HAL_OK)
  {
    return BMP280_ERR_I2C;
  }

  adc_P = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | (int32_t)(d[2] >> 4);
  adc_T = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | (int32_t)(d[5] >> 4);

  out->temp_x100 = comp_temp(adc_T);
  out->press_pa  = comp_press(adc_P);
  if (out->press_pa == 0U) { return BMP280_ERR_RANGE; }
  return BMP280_OK;
}
