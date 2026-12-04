/**
 * w5500_port.h - W5500 hardware glue: SPI/CS callbacks, reset pulse, buffers, IP setup
 * Only EthTask may call into the W5500 / SPI1, so no locking is needed.
 * W5500Port_Init() uses osDelay: call it from a task, not before the scheduler starts.
 */
#ifndef W5500_PORT_H
#define W5500_PORT_H

#include "main.h"
#include <stdint.h>

typedef struct
{
  uint8_t mac[6];
  uint8_t ip[4];
  uint8_t sn[4];
  uint8_t gw[4];
  uint8_t dns[4];
} W5500Port_Net_t;

typedef struct
{
  SPI_HandleTypeDef *hspi;
  GPIO_TypeDef      *csPort;
  uint16_t           csPin;
  GPIO_TypeDef      *rstPort;
  uint16_t           rstPin;
  W5500Port_Net_t    net;
} W5500Port_Config_t;

/* returns 1 = ok, 0 = wizchip_init failed */
uint8_t W5500Port_Init(const W5500Port_Config_t *cfg);
uint8_t W5500Port_Version(void);      /* expect 0x04 */

/* 1 = chip answers (version 0x04) AND its source IP still equals the configured one.
 * 0 = chip was reset (brown-out / glitch) and lost its settings: socket() would fail. */
uint8_t W5500Port_IsConfigured(void);
uint8_t W5500Port_Recover(void);      /* full re-init with the stored config (uses osDelay) */
void    W5500Port_ReadIp(uint8_t ip[4]);

#endif /* W5500_PORT_H */
