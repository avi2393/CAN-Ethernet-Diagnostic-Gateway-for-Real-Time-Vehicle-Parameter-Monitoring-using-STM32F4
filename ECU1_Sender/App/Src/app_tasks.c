/**
 * @file    app_tasks.c
 * @brief   Task bodies. Sensor tasks measure and post CAN frames to
 *          canTxQueue; CanTxTask is the only task that touches the CAN bus.
 */
#include "app_tasks.h"
#include "app_config.h"
#include "cmsis_os.h"
#include "can_bus.h"
#include "can_protocol.h"
#include "bmp280.h"
#include "ds18b20.h"
#include "speed.h"
#include "delay_us.h"

/* Objects created by CubeMX in main.c */
extern osMessageQueueId_t canTxQueueHandle;
extern ADC_HandleTypeDef  hadc1;
extern CAN_HandleTypeDef  hcan1;
extern I2C_HandleTypeDef  hi2c1;
extern TIM_HandleTypeDef  htim3;

static volatile uint8_t s_bmpOk = 0U;   /* read by HeartbeatTask */

/* Put a frame into the CAN queue (waits at most APP_CAN_QUEUE_TIMEOUT_MS). */
static void can_post(const CanMsg_t *msg)
{
  (void)osMessageQueuePut(canTxQueueHandle, msg, 0U, APP_CAN_QUEUE_TIMEOUT_MS);
}

void App_Init(void)
{
  DelayUs_Init(&htim3);
  Ds18b20_Init(APP_DS_PORT, APP_DS_PIN);
  Speed_Init(&hadc1);
  (void)CanBus_Init(&hcan1);
}

/* ---------------- CAN TX ---------------- */
void App_CanTxTask(void)
{
  CanMsg_t msg;
  uint8_t  tries;

  for (;;)
  {
    if (osMessageQueueGet(canTxQueueHandle, &msg, NULL, osWaitForever) == osOK)
    {
      for (tries = 0U; tries < APP_CAN_TX_RETRIES; tries++)
      {
        if (CanBus_Send(&msg) != CANBUS_ERR_BUSY) { break; }
        (void)osDelay(1U);                    /* mailboxes busy: try again */
      }
    }
  }
}

/* ---------------- Speed (pot) ---------------- */
void App_SpeedTask(void)
{
  CanMsg_t msg;
  uint32_t wake  = osKernelGetTickCount();
  uint8_t  count = 0U;

  for (;;)
  {
    wake += APP_SPEED_PERIOD_MS;
    (void)Speed_Update();

    count++;
    if (count >= APP_SPEED_CAN_EVERY)
    {
      count = 0U;
      CanProto_PackSpeed(&msg, Speed_GetKmhX10(), Speed_GetRpm());
      can_post(&msg);
    }
    (void)osDelayUntil(wake);
  }
}

/* ---------------- BMP280 ---------------- */
void App_BmpTask(void)
{
  CanMsg_t      msg;
  Bmp280_Data_t d;
  uint32_t      wake = osKernelGetTickCount();

  for (;;)
  {
    wake += APP_BMP_PERIOD_MS;

    if (s_bmpOk == 0U)                         /* (re)try until found */
    {
      s_bmpOk = (Bmp280_Init(&hi2c1) == BMP280_OK) ? 1U : 0U;
    }
    if (s_bmpOk != 0U)
    {
      if (Bmp280_Read(&d) == BMP280_OK)
      {
        CanProto_PackEnv(&msg, (int16_t)d.temp_x100, d.press_pa);
        can_post(&msg);
      }
      else
      {
        s_bmpOk = 0U;                          /* force re-init next cycle */
      }
    }
    (void)osDelayUntil(wake);
  }
}

/* ---------------- DS18B20 ---------------- */
void App_DsTask(void)
{
  CanMsg_t         msg;
  int16_t          t = 0;
  uint8_t          i;
  Ds18b20_Status_t st;
  uint32_t         wake = osKernelGetTickCount();

  for (;;)
  {
    wake += APP_DS_PERIOD_MS;

    if (Ds18b20_StartConversion() == DS18B20_OK)
    {
      (void)osDelay(APP_DS_CONVERT_MS);        /* CPU is free during this */

      st = DS18B20_ERR_NO_PRESENCE;
      for (i = 0U; (i < APP_DS_READ_RETRIES) && (st != DS18B20_OK); i++)
      {
        st = Ds18b20_ReadTemp(&t);
      }
      if (st == DS18B20_OK)
      {
        CanProto_PackDs(&msg, t);
        can_post(&msg);
      }
    }
    (void)osDelayUntil(wake);
  }
}

/* ---------------- Heartbeat LED ---------------- */
void App_HeartbeatTask(void)
{
  for (;;)
  {
    HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
    (void)osDelay((s_bmpOk != 0U) ? APP_HEARTBEAT_OK_MS : APP_HEARTBEAT_FAULT_MS);
  }
}
