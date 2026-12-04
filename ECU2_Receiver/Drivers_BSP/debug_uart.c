#include "debug_uart.h"
#include "cmsis_os.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define LOG_LINE_MAX  128U

static UART_HandleTypeDef *s_huart = NULL;
static osMutexId_t         s_mx    = NULL;

void Log_Init(UART_HandleTypeDef *huart)
{
  s_huart = huart;
  s_mx    = osMutexNew(NULL);
}

static void tx(const char *p, uint16_t n)
{
  uint32_t baud = s_huart->Init.BaudRate;
  uint32_t to;

  if (baud == 0U) baud = 9600U;
  to = ((uint32_t)n * 10000U) / baud + 20U;     /* time on the wire + margin, in ms */

  if (s_mx != NULL) osMutexAcquire(s_mx, osWaitForever);
  HAL_UART_Transmit(s_huart, (uint8_t *)p, n, to);
  if (s_mx != NULL) osMutexRelease(s_mx);
}

void Log_Print(const char *s)
{
  if (s_huart == NULL || s == NULL) return;
  tx(s, (uint16_t)strlen(s));
}

void Log_Printf(const char *fmt, ...)
{
  char    buf[LOG_LINE_MAX];
  va_list ap;
  int     n;

  if (s_huart == NULL) return;

  va_start(ap, fmt);
  n = vsnprintf(buf, sizeof buf, fmt, ap);
  va_end(ap);

  if (n <= 0) return;
  if ((size_t)n >= sizeof buf) n = (int)sizeof buf - 1;
  tx(buf, (uint16_t)n);
}
