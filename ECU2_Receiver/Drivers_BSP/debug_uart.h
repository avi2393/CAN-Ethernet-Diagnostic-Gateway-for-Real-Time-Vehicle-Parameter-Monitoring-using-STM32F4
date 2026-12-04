/**
 * debug_uart.h - print to USART2 from several tasks (mutex inside)
 * Call only from tasks (not from interrupts). The line length is limited to 127 characters.
 */
#ifndef DEBUG_UART_H
#define DEBUG_UART_H

#include "main.h"

void Log_Init(UART_HandleTypeDef *huart);          /* creates the mutex */
void Log_Print(const char *s);
void Log_Printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif /* DEBUG_UART_H */
