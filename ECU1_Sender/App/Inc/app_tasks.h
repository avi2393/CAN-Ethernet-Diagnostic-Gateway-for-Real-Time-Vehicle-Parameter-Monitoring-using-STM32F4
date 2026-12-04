/**
 * @file    app_tasks.h
 * @brief   RTOS task bodies for Board A. Each function never returns.
 *          They are called from the CubeMX task stubs in main.c.
 */
#ifndef APP_TASKS_H
#define APP_TASKS_H

/** Initialise drivers. Call once in main() before osKernelStart(). */
void App_Init(void);

void App_CanTxTask(void);       /* queue -> CAN bus          */
void App_SpeedTask(void);       /* pot -> CAN 0x102          */
void App_BmpTask(void);         /* BMP280 -> CAN 0x100       */
void App_DsTask(void);          /* DS18B20 -> CAN 0x101      */
void App_HeartbeatTask(void);   /* LED                       */

#endif /* APP_TASKS_H */
