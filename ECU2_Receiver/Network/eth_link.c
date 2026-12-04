#include "eth_link.h"
#include "wizchip_conf.h"

uint8_t EthLink_PhyUp(void)
{
  return (wizphy_getphylink() == PHY_LINK_ON) ? 1U : 0U;
}

void EthLink_Init(EthLink_t *l)
{
  l->up      = 0;
  l->upSince = 0;
}

uint8_t EthLink_Update(EthLink_t *l, uint32_t now_ms)
{
  uint8_t up = EthLink_PhyUp();

  if (up == l->up) return 0;

  l->up      = up;
  l->upSince = up ? now_ms : 0U;
  return 1;
}

uint8_t EthLink_IsStable(const EthLink_t *l, uint32_t now_ms, uint32_t min_up_ms)
{
  return (uint8_t)(l->up && ((now_ms - l->upSince) >= min_up_ms));
}
