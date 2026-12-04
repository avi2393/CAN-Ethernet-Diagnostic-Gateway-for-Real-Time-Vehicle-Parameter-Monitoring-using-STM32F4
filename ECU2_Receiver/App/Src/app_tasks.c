#include "app_tasks.h"
#include "app_config.h"
#include "cmsis_os.h"
#include "can_rx.h"
#include "can_protocol.h"
#include "vehicle_data.h"
#include "fmt100.h"
#include "debug_uart.h"
#include "w5500_port.h"
#include "eth_link.h"
#include "http_client.h"
#include <string.h>

/* Handles created by CubeMX in main.c */
extern CAN_HandleTypeDef  hcan1;
extern SPI_HandleTypeDef  hspi1;
extern UART_HandleTypeDef huart2;

static volatile uint8_t s_linkUp = 0;     /* written by EthTask, read by StatusTask */

/* Fixed-period loop helper: sleeps until *next, re-syncs if the task ran late. */
static void wait_until(uint32_t *next, uint32_t period_ms)
{
  *next += period_ms;
  if (osDelayUntil(*next) != osOK) *next = osKernelGetTickCount();
}

void AppTasks_Init(void)
{
  Log_Init(&huart2);
  VehicleData_Init(APP_ENV_TIMEOUT_MS, APP_DS_TIMEOUT_MS, APP_SPEED_TIMEOUT_MS);
}

/* ------------------------------------------------------------------ CanRxTask */
void AppTask_CanRx(void)
{
  CanMsg_t m;

  if (CanRx_Init(&hcan1) != HAL_OK) Error_Handler();

  for (;;)
  {
    if (CanRx_Receive(&m, osWaitForever) != osOK) continue;

    switch (m.id)
    {
      case CANP_ID_ENV:
        if (m.dlc == CANP_DLC_ENV)
        {
          int16_t  t;
          uint32_t p;
          CanP_UnpackEnv(m.data, &t, &p);
          VehicleData_SetEnv(t, p);
          HAL_GPIO_TogglePin(APP_LED_PORT, APP_LED_PIN);     /* LED follows BMP frames */
        }
        break;

      case CANP_ID_DS:
        if (m.dlc == CANP_DLC_DS)
        {
          int16_t t;
          CanP_UnpackDs(m.data, &t);
          VehicleData_SetDs(t);
        }
        break;

      case CANP_ID_SPEED:
        if (m.dlc == CANP_DLC_SPEED)
        {
          uint16_t kmh, rpm;
          CanP_UnpackSpeed(m.data, &kmh, &rpm);
          VehicleData_SetSpeed(kmh, rpm);
        }
        break;

      default:
        break;
    }
  }
}

/* ----------------------------------------------------------------- StatusTask */
void AppTask_Status(void)
{
  uint32_t next = osKernelGetTickCount();

  Log_Print("\r\nB2 receiver start (RTOS)\r\n");

  for (;;)
  {
    VehicleSnapshot_t s;
    char ts[16], ps[16], dss[16];

    wait_until(&next, APP_STATUS_PERIOD_MS);

    VehicleData_Snapshot(&s);

    if (s.envValid)
    {
      Fmt100(ts, sizeof ts, s.temp_x100);
      Fmt100(ps, sizeof ps, (int32_t)s.press_pa);
      if (s.dsValid) Fmt100(dss, sizeof dss, s.ds_x100);
      else           strcpy(dss, "--");
      Log_Printf("BMP280: %s C, %s hPa | DS18B20: %s | link %s\r\n",
                 ts, ps, dss, s_linkUp ? "UP" : "DOWN");
    }
    else
    {
      HAL_GPIO_WritePin(APP_LED_PORT, APP_LED_PIN, GPIO_PIN_RESET);   /* LED off = no CAN data */
      Log_Printf("No CAN data | link %s\r\n", s_linkUp ? "UP" : "DOWN");
    }
  }
}

/* -------------------------------------------------------------------- EthTask */
void AppTask_Eth(void)
{
  const W5500Port_Config_t cfg =
  {
    .hspi    = &hspi1,
    .csPort  = W5500_CS_GPIO_Port,
    .csPin   = W5500_CS_Pin,
    .rstPort = W5500_RST_GPIO_Port,
    .rstPin  = W5500_RST_Pin,
    .net = { .mac = APP_MAC_INIT, .ip = APP_IP_INIT, .sn = APP_SN_INIT,
             .gw  = APP_GW_INIT,  .dns = APP_DNS_INIT }
  };
  const uint8_t serverIp[4] = APP_SERVER_IP_INIT;

  EthLink_t link;
  uint32_t  lastCycle   = osKernelGetTickCount();
  uint32_t  lastSendEnd = 0;

  if (!W5500Port_Init(&cfg)) Log_Print("W5500 init FAILED\r\n");
  Log_Printf("W5500 version: 0x%02X (expect 0x04)\r\n", (unsigned)W5500Port_Version());
  {
    uint8_t ip[4];
    W5500Port_ReadIp(ip);
    Log_Printf("W5500 ip: %u.%u.%u.%u\r\n", ip[0], ip[1], ip[2], ip[3]);
  }

  HttpClient_Init(serverIp, APP_SERVER_PORT, APP_SERVER_HOST);
  EthLink_Init(&link);

  for (;;)
  {
    uint32_t now = osKernelGetTickCount();

    /* A) PHY link every 100 ms; log every change */
    if (EthLink_Update(&link, now))
    {
      s_linkUp = link.up;
      Log_Printf(">> link %s at %lu ms (last send ended %lu ms ago)\r\n",
                 link.up ? "UP" : "DOWN", (unsigned long)now, (unsigned long)(now - lastSendEnd));
    }

    /* B) every 2 s: POST if CAN data is fresh and the link has been UP long enough */
    if ((now - lastCycle) >= APP_SEND_PERIOD_MS)
    {
      lastCycle = now;

#if !APP_ETH_TEST_NO_SEND
      VehicleSnapshot_t s;
      VehicleData_Snapshot(&s);

      if (s.envValid && EthLink_IsStable(&link, now, APP_LINK_STABLE_MS))
      {
        HttpResult_t r;

        /* the chip may have been reset by a power glitch: it then has IP 0.0.0.0 and
         * socket() fails. Detect that and re-initialise it. */
        if (!W5500Port_IsConfigured())
        {
          Log_Print(">> W5500 lost its settings -> re-init\r\n");
          if (!W5500Port_Recover()) Log_Print("W5500 re-init FAILED\r\n");
          osDelay(APP_LINK_POLL_MS);
          continue;
        }

        r = HttpClient_PostData(&s);
        lastSendEnd = osKernelGetTickCount();

        if (r != HTTP_OK)
        {
          Log_Printf("POST failed (code %d, ret %ld)\r\n", (int)r, (long)HttpClient_LastRet());
          if (r == HTTP_ERR_SOCKET) W5500Port_Recover();     /* socket() failed: start clean */
        }
        /* read the link again right after the send: DOWN here = the send killed it */
        if (!EthLink_PhyUp()) Log_Print(">> link lost DURING/AFTER send\r\n");
      }
#endif
    }

    osDelay(APP_LINK_POLL_MS);
  }
}
