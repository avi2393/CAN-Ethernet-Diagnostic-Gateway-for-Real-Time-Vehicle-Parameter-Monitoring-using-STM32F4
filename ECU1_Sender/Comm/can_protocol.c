/*
 * can_protocol.c
 *
 *  Created on: Oct 30, 2026
 *      Author: Avishkar
 */
/**
 * @file    can_protocol.c
 * @brief   Pack / unpack of the CAN frames. See can_protocol.h for the layout.
 */
#include "can_protocol.h"
#include <string.h>

static void msg_begin(CanMsg_t *m, uint32_t id, uint8_t dlc)
{
  memset(m, 0, sizeof(*m));
  m->id  = id;
  m->dlc = dlc;
}

void CanProto_PackEnv(CanMsg_t *m, int16_t temp_x100, uint32_t press_pa)
{
  uint16_t t = (uint16_t)temp_x100;

  msg_begin(m, CANP_ID_ENV, CANP_DLC_ENV);
  m->data[0] = (uint8_t)(t & 0xFFU);
  m->data[1] = (uint8_t)(t >> 8);
  m->data[2] = (uint8_t)(press_pa & 0xFFU);
  m->data[3] = (uint8_t)((press_pa >> 8) & 0xFFU);
  m->data[4] = (uint8_t)((press_pa >> 16) & 0xFFU);
  m->data[5] = (uint8_t)((press_pa >> 24) & 0xFFU);
}

void CanProto_PackDs(CanMsg_t *m, int16_t ds_x100)
{
  uint16_t t = (uint16_t)ds_x100;

  msg_begin(m, CANP_ID_DS, CANP_DLC_DS);
  m->data[0] = (uint8_t)(t & 0xFFU);
  m->data[1] = (uint8_t)(t >> 8);
}

void CanProto_PackSpeed(CanMsg_t *m, uint16_t kmh_x10, uint16_t rpm)
{
  msg_begin(m, CANP_ID_SPEED, CANP_DLC_SPEED);
  m->data[0] = (uint8_t)(kmh_x10 & 0xFFU);
  m->data[1] = (uint8_t)(kmh_x10 >> 8);
  m->data[2] = (uint8_t)(rpm & 0xFFU);
  m->data[3] = (uint8_t)(rpm >> 8);
}

uint8_t CanProto_UnpackEnv(const CanMsg_t *m, int16_t *temp_x100, uint32_t *press_pa)
{
  if (m->id != CANP_ID_ENV || m->dlc != CANP_DLC_ENV) return 0U;
  *temp_x100 = (int16_t)((uint16_t)m->data[0] | ((uint16_t)m->data[1] << 8));
  *press_pa  = (uint32_t)m->data[2]
             | ((uint32_t)m->data[3] << 8)
             | ((uint32_t)m->data[4] << 16)
             | ((uint32_t)m->data[5] << 24);
  return 1U;
}

uint8_t CanProto_UnpackDs(const CanMsg_t *m, int16_t *ds_x100)
{
  if (m->id != CANP_ID_DS || m->dlc != CANP_DLC_DS) return 0U;
  *ds_x100 = (int16_t)((uint16_t)m->data[0] | ((uint16_t)m->data[1] << 8));
  return 1U;
}

uint8_t CanProto_UnpackSpeed(const CanMsg_t *m, uint16_t *kmh_x10, uint16_t *rpm)
{
  if (m->id != CANP_ID_SPEED || m->dlc != CANP_DLC_SPEED) return 0U;
  *kmh_x10 = (uint16_t)((uint16_t)m->data[0] | ((uint16_t)m->data[1] << 8));
  *rpm     = (uint16_t)((uint16_t)m->data[2] | ((uint16_t)m->data[3] << 8));
  return 1U;
}
