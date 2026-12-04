#include "http_client.h"
#include "fmt100.h"
#include "socket.h"
#include "wizchip_conf.h"
#include "cmsis_os.h"
#include <stdio.h>
#include <string.h>

#define HTTP_SOCKET  0

static uint8_t     s_ip[4];
static uint16_t    s_port;
static const char *s_host = "";
static int32_t     s_lastRet = 0;

int32_t HttpClient_LastRet(void) { return s_lastRet; }

void HttpClient_Init(const uint8_t server_ip[4], uint16_t port, const char *host)
{
  memcpy(s_ip, server_ip, 4);
  s_port = port;
  s_host = host;
}

HttpResult_t HttpClient_PostData(const VehicleSnapshot_t *s)
{
  static uint16_t srcPort = 50000;
  char ts[16], ps[16], dss[16], sps[16], json[140], req[360];
  int  jl, rl;
  int32_t r;

  Fmt100(ts, sizeof ts, s->temp_x100);
  Fmt100(ps, sizeof ps, (int32_t)s->press_pa);          /* Pa / 100 = hPa */
  if (s->dsValid) Fmt100(dss, sizeof dss, s->ds_x100);
  else            strcpy(dss, "null");

  if (s->speedValid)
  {
    snprintf(sps, sizeof sps, "%u.%u", (unsigned)(s->speed_x10 / 10U), (unsigned)(s->speed_x10 % 10U));
    jl = snprintf(json, sizeof json,
                  "{\"temp\":%s,\"press\":%s,\"ds\":%s,\"speed\":%s,\"rpm\":%u}",
                  ts, ps, dss, sps, (unsigned)s->rpm);
  }
  else
  {
    jl = snprintf(json, sizeof json,
                  "{\"temp\":%s,\"press\":%s,\"ds\":%s,\"speed\":null,\"rpm\":null}",
                  ts, ps, dss);
  }

  rl = snprintf(req, sizeof req,
                "POST /data HTTP/1.1\r\nHost: %s\r\n"
                "Content-Type: application/json\r\nContent-Length: %d\r\n"
                "Connection: close\r\n\r\n%s", s_host, jl, json);

  if (jl < 0 || jl >= (int)sizeof json || rl < 0 || rl >= (int)sizeof req) return HTTP_ERR_FORMAT;

  if (++srcPort > 60000U) srcPort = 50000U;              /* new source port each time */

  s_lastRet = socket(HTTP_SOCKET, Sn_MR_TCP, srcPort, 0);
  if (s_lastRet != HTTP_SOCKET) return HTTP_ERR_SOCKET;

  s_lastRet = connect(HTTP_SOCKET, s_ip, s_port);
  if (s_lastRet != SOCK_OK)
  {
    close(HTTP_SOCKET);
    return HTTP_ERR_CONNECT;
  }

  r = send(HTTP_SOCKET, (uint8_t *)req, (uint16_t)rl);
  s_lastRet = r;
  osDelay(50);                                           /* let the server read the request */
  disconnect(HTTP_SOCKET);
  close(HTTP_SOCKET);

  return (r > 0) ? HTTP_OK : HTTP_ERR_SEND;
}
