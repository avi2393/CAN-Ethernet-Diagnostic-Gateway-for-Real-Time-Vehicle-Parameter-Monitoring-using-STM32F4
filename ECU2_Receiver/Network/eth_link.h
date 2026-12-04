/**
 * eth_link.h - PHY link state with debounce ("up for N ms")
 * Call EthLink_Update() from EthTask every ~100 ms.
 */
#ifndef ETH_LINK_H
#define ETH_LINK_H

#include <stdint.h>

typedef struct
{
  uint8_t  up;         /* current link state */
  uint32_t upSince;    /* tick when the link went up (valid while up == 1) */
} EthLink_t;

void    EthLink_Init(EthLink_t *l);
uint8_t EthLink_Update(EthLink_t *l, uint32_t now_ms);                  /* 1 = state changed */
uint8_t EthLink_IsStable(const EthLink_t *l, uint32_t now_ms, uint32_t min_up_ms);
uint8_t EthLink_PhyUp(void);                                            /* raw PHY read */

#endif /* ETH_LINK_H */
