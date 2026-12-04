#include "can_rx.h"
#include <string.h>

/* Created by CubeMX in main.c */
extern osMessageQueueId_t canRxQueueHandle;

volatile uint32_t canRxCount = 0;
volatile uint32_t canRxDrop  = 0;

HAL_StatusTypeDef CanRx_Init(CAN_HandleTypeDef *hcan)
{
  CAN_FilterTypeDef f = {0};

  f.FilterBank           = 0;
  f.FilterMode           = CAN_FILTERMODE_IDMASK;
  f.FilterScale          = CAN_FILTERSCALE_32BIT;
#if CANRX_ACCEPT_ALL
  f.FilterIdHigh         = 0x0000U;
  f.FilterMaskIdHigh     = 0x0000U;
  f.FilterMaskIdLow      = 0x0000U;
#else
  /* mask 0x7FC: accepts 0x100..0x103; low mask also compares IDE and RTR (both 0) */
  f.FilterIdHigh         = (uint16_t)(0x100U << 5);
  f.FilterMaskIdHigh     = (uint16_t)(0x7FCU << 5);
  f.FilterMaskIdLow      = 0x0006U;
#endif
  f.FilterIdLow          = 0x0000U;
  f.FilterFIFOAssignment = CAN_FILTER_FIFO0;
  f.FilterActivation     = CAN_FILTER_ENABLE;
  f.SlaveStartFilterBank = 14;

  if (HAL_CAN_ConfigFilter(hcan, &f) != HAL_OK) return HAL_ERROR;
  if (HAL_CAN_Start(hcan) != HAL_OK)            return HAL_ERROR;
  return HAL_CAN_ActivateNotification(hcan, CAN_IT_RX_FIFO0_MSG_PENDING);
}

osStatus_t CanRx_Receive(CanMsg_t *msg, uint32_t timeout_ms)
{
  return osMessageQueueGet(canRxQueueHandle, msg, NULL, timeout_ms);
}

/* Runs in the CAN1_RX0 interrupt (priority 5 = allowed to use FromISR calls).
 * Timeout MUST be 0 here. */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  CAN_RxHeaderTypeDef h;
  CanMsg_t m;

  while (HAL_CAN_GetRxFifoFillLevel(hcan, CAN_RX_FIFO0) > 0U)
  {
    memset(&m, 0, sizeof m);
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &h, m.data) != HAL_OK) break;
    if (h.IDE != CAN_ID_STD || h.RTR != CAN_RTR_DATA) continue;

    m.id  = h.StdId;
    m.dlc = (uint8_t)((h.DLC > 8U) ? 8U : h.DLC);

    if (canRxQueueHandle != NULL && osMessageQueuePut(canRxQueueHandle, &m, 0U, 0U) == osOK)
      canRxCount++;
    else
      canRxDrop++;
  }
}
