#include "w5500_port.h"
#include "wizchip_conf.h"
#include "cmsis_os.h"
#include <string.h>

#define SPI_TO_MS  100U

static SPI_HandleTypeDef *s_spi;
static GPIO_TypeDef      *s_csPort;
static uint16_t           s_csPin;
static W5500Port_Config_t s_cfg;          /* copy of the config, used by Recover() */

/* ---------- callbacks for the ioLibrary ---------- */
static void cs_sel(void)   { HAL_GPIO_WritePin(s_csPort, s_csPin, GPIO_PIN_RESET); }
static void cs_desel(void) { HAL_GPIO_WritePin(s_csPort, s_csPin, GPIO_PIN_SET); }

static uint8_t spi_rb(void)
{
  uint8_t rx = 0, tx = 0xFF;
  HAL_SPI_TransmitReceive(s_spi, &tx, &rx, 1, SPI_TO_MS);
  return rx;
}

static void spi_wb(uint8_t b)                        { HAL_SPI_Transmit(s_spi, &b, 1, SPI_TO_MS); }
static void spi_rb_burst(uint8_t *buf, uint16_t len) { HAL_SPI_Receive(s_spi, buf, len, SPI_TO_MS); }
static void spi_wb_burst(uint8_t *buf, uint16_t len) { HAL_SPI_Transmit(s_spi, buf, len, SPI_TO_MS); }

uint8_t W5500Port_Init(const W5500Port_Config_t *cfg)
{
  wiz_NetInfo    net = {0};
  wiz_NetTimeout to;
  uint8_t        bufsize[2][8] = {{2,2,2,2,2,2,2,2}, {2,2,2,2,2,2,2,2}};

  if (cfg != &s_cfg) s_cfg = *cfg;

  s_spi    = cfg->hspi;
  s_csPort = cfg->csPort;
  s_csPin  = cfg->csPin;

  /* CS idle high, then hardware reset pulse */
  HAL_GPIO_WritePin(s_csPort, s_csPin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(cfg->rstPort, cfg->rstPin, GPIO_PIN_RESET);
  osDelay(10);
  HAL_GPIO_WritePin(cfg->rstPort, cfg->rstPin, GPIO_PIN_SET);
  osDelay(200);

  /* No critical-section callbacks: only EthTask uses the W5500, and masking
   * interrupts here would delay the CAN receive interrupt. */
  reg_wizchip_cs_cbfunc(cs_sel, cs_desel);
  reg_wizchip_spi_cbfunc(spi_rb, spi_wb);
  reg_wizchip_spiburst_cbfunc(spi_rb_burst, spi_wb_burst);

  if (wizchip_init(bufsize[0], bufsize[1]) != 0) return 0;

  memcpy(net.mac, cfg->net.mac, 6);
  memcpy(net.ip,  cfg->net.ip,  4);
  memcpy(net.sn,  cfg->net.sn,  4);
  memcpy(net.gw,  cfg->net.gw,  4);
  memcpy(net.dns, cfg->net.dns, 4);
  net.dhcp = NETINFO_STATIC;
  wizchip_setnetinfo(&net);

  /* connect() busy-waits: keep the timeout short. 3 tries x 100 ms */
  to.retry_cnt  = 3;
  to.time_100us = 1000;
  ctlnetwork(CN_SET_TIMEOUT, &to);

  return 1;
}

uint8_t W5500Port_Version(void)
{
  return (uint8_t)getVERSIONR();
}

uint8_t W5500Port_IsConfigured(void)
{
  uint8_t ip[4];

  if (getVERSIONR() != 0x04U) return 0;
  getSIPR(ip);
  return (uint8_t)(memcmp(ip, s_cfg.net.ip, 4) == 0);
}

uint8_t W5500Port_Recover(void)
{
  return W5500Port_Init(&s_cfg);
}

void W5500Port_ReadIp(uint8_t ip[4])
{
  getSIPR(ip);
}
