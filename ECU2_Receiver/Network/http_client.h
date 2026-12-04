/**
 * http_client.h - POST the vehicle data as JSON to the Flask server (socket 0)
 *
 * JSON (unchanged, app.py keeps working):
 *   {"temp":27.43,"press":1013.25,"ds":26.10,"speed":55.0,"rpm":412}
 *   ds is null when the DS18B20 value is stale; speed and rpm are null when stale.
 * HttpClient_PostData() blocks (connect/disconnect wait): run it only in EthTask.
 */
#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <stdint.h>
#include "vehicle_data.h"

typedef enum
{
  HTTP_OK = 0,
  HTTP_ERR_FORMAT,
  HTTP_ERR_SOCKET,
  HTTP_ERR_CONNECT,
  HTTP_ERR_SEND
} HttpResult_t;

/* host string must stay valid (use a string literal) */
void         HttpClient_Init(const uint8_t server_ip[4], uint16_t port, const char *host);
HttpResult_t HttpClient_PostData(const VehicleSnapshot_t *s);
int32_t      HttpClient_LastRet(void);   /* raw ioLibrary return of the step that failed */

#endif /* HTTP_CLIENT_H */
