/**
 * @file    ds18b20.c
 * @brief   DS18B20 driver. See ds18b20.h.
 */
#include "ds18b20.h"
#include "delay_us.h"

#define DS_CMD_SKIP_ROM      0xCCU
#define DS_CMD_CONVERT_T     0x44U
#define DS_CMD_READ_SCRATCH  0xBEU

static GPIO_TypeDef *s_port = NULL;
static uint16_t      s_pin  = 0U;

/* ---- low level pin access ---- */
static void line_low(void)     { HAL_GPIO_WritePin(s_port, s_pin, GPIO_PIN_RESET); }
static void line_release(void) { HAL_GPIO_WritePin(s_port, s_pin, GPIO_PIN_SET);   }
static uint8_t line_read(void) { return (HAL_GPIO_ReadPin(s_port, s_pin) == GPIO_PIN_SET) ? 1U : 0U; }

/* Interrupts off only during a time-critical slot; safe if already off. */
static uint32_t irq_lock(void)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  return primask;
}

static void irq_unlock(uint32_t primask)
{
  __set_PRIMASK(primask);
}

/* ---- 1-Wire primitives ---- */
static uint8_t ow_reset(void)
{
  uint8_t  presence;
  uint32_t lock;

  line_low();
  DelayUs(480U);
  lock = irq_lock();
  line_release();
  DelayUs(70U);
  presence = (line_read() == 0U) ? 1U : 0U;
  irq_unlock(lock);
  DelayUs(410U);
  return presence;
}

static void ow_write_bit(uint8_t bit)
{
  uint32_t lock = irq_lock();

  line_low();
  if (bit != 0U) { DelayUs(6U);  line_release(); DelayUs(64U); }
  else           { DelayUs(60U); line_release(); DelayUs(10U); }
  irq_unlock(lock);
}

static uint8_t ow_read_bit(void)
{
  uint8_t  bit;
  uint32_t lock = irq_lock();

  line_low();
  DelayUs(2U);
  line_release();
  DelayUs(8U);
  bit = line_read();
  DelayUs(55U);
  irq_unlock(lock);
  return bit;
}

static void ow_write_byte(uint8_t v)
{
  uint8_t i;
  for (i = 0U; i < 8U; i++) { ow_write_bit(v & 1U); v >>= 1; }
}

static uint8_t ow_read_byte(void)
{
  uint8_t i, v = 0U;
  for (i = 0U; i < 8U; i++) { v |= (uint8_t)(ow_read_bit() << i); }
  return v;
}

static uint8_t crc8(const uint8_t *d, uint8_t n)
{
  uint8_t crc = 0U, i, b, mix;

  while (n-- > 0U)
  {
    b = *d++;
    for (i = 0U; i < 8U; i++)
    {
      mix = (uint8_t)((crc ^ b) & 1U);
      crc >>= 1;
      if (mix != 0U) { crc ^= 0x8CU; }
      b >>= 1;
    }
  }
  return crc;
}

/* ---- public API ---- */
void Ds18b20_Init(GPIO_TypeDef *port, uint16_t pin)
{
  s_port = port;
  s_pin  = pin;
  line_release();
}

Ds18b20_Status_t Ds18b20_StartConversion(void)
{
  if (ow_reset() == 0U) { return DS18B20_ERR_NO_PRESENCE; }
  ow_write_byte(DS_CMD_SKIP_ROM);
  ow_write_byte(DS_CMD_CONVERT_T);
  return DS18B20_OK;
}

Ds18b20_Status_t Ds18b20_ReadTemp(int16_t *temp_x100)
{
  uint8_t sp[9];
  uint8_t i;
  int16_t raw;

  if (ow_reset() == 0U) { return DS18B20_ERR_NO_PRESENCE; }
  ow_write_byte(DS_CMD_SKIP_ROM);
  ow_write_byte(DS_CMD_READ_SCRATCH);
  for (i = 0U; i < 9U; i++) { sp[i] = ow_read_byte(); }

  if (crc8(sp, 9U) != 0U) { return DS18B20_ERR_CRC; }

  raw = (int16_t)(((uint16_t)sp[1] << 8) | sp[0]);
  *temp_x100 = (int16_t)(((int32_t)raw * 25) / 4);     /* raw * 0.0625 * 100 */
  return DS18B20_OK;
}
