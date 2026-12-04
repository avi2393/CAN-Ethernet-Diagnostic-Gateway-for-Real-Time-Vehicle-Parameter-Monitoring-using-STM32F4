/**
 * can_rx.h - Board B CAN receive layer
 *
 *  - CanRx_Init()    : filter 0x100..0x103, HAL_CAN_Start, RX interrupt on
 *  - ISR callback    : (in can_rx.c) copies each frame into canRxQueue, never blocks
 *  - CanRx_Receive() : CanRxTask waits here for the next frame
 */
#ifndef CAN_RX_H
#define CAN_RX_H

#include "main.h"
#include "cmsis_os.h"
#include "can_protocol.h"
#include <stdint.h>

/* 1 = accept every ID (debug only) */
#ifndef CANRX_ACCEPT_ALL
#define CANRX_ACCEPT_ALL  0
#endif

/* Queue item, exactly 16 bytes = osMessageQueueNew(16, 16, ...) in CubeMX. */
typedef struct
{
  uint32_t id;
  uint8_t  dlc;
  uint8_t  data[8];
  uint8_t  pad[3];
} CanMsg_t;

_Static_assert(sizeof(CanMsg_t) == 16U, "CanMsg_t must be 16 bytes (queue item size)");

extern volatile uint32_t canRxCount;   /* frames pushed into the queue */
extern volatile uint32_t canRxDrop;    /* frames lost: queue full */

HAL_StatusTypeDef CanRx_Init(CAN_HandleTypeDef *hcan);
osStatus_t        CanRx_Receive(CanMsg_t *msg, uint32_t timeout_ms);

#endif /* CAN_RX_H */
