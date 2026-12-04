/**
 * @file    can_bus.h
 * @brief   Thin wrapper around HAL CAN. The only code that sends CAN frames.
 *          Must be called from ONE task only (CanTxTask) - no locking inside.
 */
#ifndef CAN_BUS_H
#define CAN_BUS_H

#include "main.h"
#include "can_protocol.h"

typedef enum
{
  CANBUS_OK = 0,
  CANBUS_ERR_START,    /* HAL_CAN_Start failed       */
  CANBUS_ERR_BUSY,     /* all 3 TX mailboxes in use  */
  CANBUS_ERR_TX        /* HAL_CAN_AddTxMessage error */
} CanBus_Status_t;

CanBus_Status_t CanBus_Init(CAN_HandleTypeDef *hcan);
CanBus_Status_t CanBus_Send(const CanMsg_t *msg);

uint32_t CanBus_GetSentCount(void);
uint32_t CanBus_GetDropCount(void);

#endif /* CAN_BUS_H */
