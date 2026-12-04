/**
 * app_tasks.h - the three task bodies. main.c stubs call these; none of them returns.
 */
#ifndef APP_TASKS_H
#define APP_TASKS_H

void AppTasks_Init(void);      /* creates mutexes (Log, VehicleData): call after osKernelInitialize() */
void AppTask_CanRx(void);      /* CanRxTask : CAN start, queue -> vehicle_data */
void AppTask_Status(void);     /* StatusTask: UART status line every 2 s */
void AppTask_Eth(void);        /* EthTask   : W5500 init, link poll, POST to Flask */

#endif /* APP_TASKS_H */
