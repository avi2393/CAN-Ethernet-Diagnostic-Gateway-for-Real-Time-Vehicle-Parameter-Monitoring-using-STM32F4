/**
 * @file    can_bus.c
 * @brief   CAN transmit wrapper. See can_bus.h.
 */
#include "can_bus.h"

static CAN_HandleTypeDef *s_can  = NULL;
static uint32_t           s_sent = 0U;
static uint32_t           s_drop = 0U;

CanBus_Status_t CanBus_Init(CAN_HandleTypeDef *hcan)
{
  s_can = hcan;
  if (HAL_CAN_Start(s_can) != HAL_OK) { return CANBUS_ERR_START; }
  return CANBUS_OK;
}

CanBus_Status_t CanBus_Send(const CanMsg_t *msg)
{
  CAN_TxHeaderTypeDef h;
  uint32_t            mailbox;

  if (s_can == NULL) { return CANBUS_ERR_START; }
  if (HAL_CAN_GetTxMailboxesFreeLevel(s_can) == 0U)
  {
    s_drop++;
    return CANBUS_ERR_BUSY;
  }

  h.StdId              = msg->id;
  h.ExtId              = 0U;
  h.IDE                = CAN_ID_STD;
  h.RTR                = CAN_RTR_DATA;
  h.DLC                = msg->dlc;
  h.TransmitGlobalTime = DISABLE;

  if (HAL_CAN_AddTxMessage(s_can, &h, (uint8_t *)msg->data, &mailbox) != HAL_OK)
  {
    s_drop++;
    return CANBUS_ERR_TX;
  }
  s_sent++;
  return CANBUS_OK;
}

uint32_t CanBus_GetSentCount(void) { return s_sent; }
uint32_t CanBus_GetDropCount(void) { return s_drop; }
