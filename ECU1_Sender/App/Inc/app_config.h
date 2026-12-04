/**
 * @file    app_config.h
 * @brief   All tunable constants of Board A (sender) in one place.
 *          Task priorities and stack sizes are set in CubeMX (.ioc), not here.
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "main.h"

/* ---- task periods (ms, 1 RTOS tick = 1 ms) ---- */
#define APP_BMP_PERIOD_MS         2000U  /* BMP280 read  -> CAN 0x100         */
#define APP_DS_PERIOD_MS          2000U  /* DS18B20 read -> CAN 0x101         */
#define APP_SPEED_PERIOD_MS         20U  /* pot read                          */
#define APP_SPEED_CAN_EVERY          5U  /* send 0x102 every 5th read (100 ms)*/
#define APP_HEARTBEAT_OK_MS       500U   /* LED toggle when all is fine       */
#define APP_HEARTBEAT_FAULT_MS    100U   /* LED toggle when BMP280 not found  */

/* ---- DS18B20 ---- */
#define APP_DS_CONVERT_MS         800U   /* wait for 12-bit conversion        */
#define APP_DS_READ_RETRIES         3U
#define APP_DS_PORT               GPIOB
#define APP_DS_PIN                GPIO_PIN_0

/* ---- CAN TX ---- */
#define APP_CAN_QUEUE_TIMEOUT_MS   10U   /* sensor task waits if queue is full */
#define APP_CAN_TX_RETRIES         20U   /* x 1 ms while all mailboxes busy    */

#endif /* APP_CONFIG_H */
