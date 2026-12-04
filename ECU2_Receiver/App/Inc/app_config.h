/**
 * app_config.h - Board B settings: periods, timeouts, network, pins
 * (Task priorities and stack sizes stay in CubeMX.)
 */
#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "main.h"

/* LED (LD2 on PA5) */
#define APP_LED_PORT            GPIOA
#define APP_LED_PIN             GPIO_PIN_5

/* Freshness: a value older than this is treated as missing */
#define APP_ENV_TIMEOUT_MS      5000U     /* BMP280 frame comes every 2 s */
#define APP_DS_TIMEOUT_MS       5000U     /* DS18B20 frame comes every 2 s */
#define APP_SPEED_TIMEOUT_MS    500U      /* speed frame comes every 100 ms */

/* Periods */
#define APP_STATUS_PERIOD_MS    2000U     /* UART status line */
#define APP_SEND_PERIOD_MS      2000U     /* POST to Flask */
#define APP_LINK_POLL_MS        100U      /* PHY link read */
#define APP_LINK_STABLE_MS      3000U     /* link must be up this long before a POST */
#define APP_ETH_TEST_NO_SEND    0         /* 1 = never send (does the link stay UP?) */

/* Network */
#define APP_MAC_INIT            {0x00, 0x08, 0xDC, 0x11, 0x22, 0x33}
#define APP_IP_INIT             {192, 168, 50, 2}
#define APP_SN_INIT             {255, 255, 255, 0}
#define APP_GW_INIT             {192, 168, 50, 1}
#define APP_DNS_INIT            {8, 8, 8, 8}

#define APP_SERVER_IP_INIT      {192, 168, 50, 1}      /* PC running Flask */
#define APP_SERVER_PORT         5000U
#define APP_SERVER_HOST         "192.168.50.1"

#endif /* APP_CONFIG_H */
