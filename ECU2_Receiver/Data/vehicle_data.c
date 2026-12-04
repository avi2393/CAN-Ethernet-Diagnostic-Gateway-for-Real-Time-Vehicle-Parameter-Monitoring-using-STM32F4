#include "vehicle_data.h"
#include "cmsis_os.h"
#include <stddef.h>

static struct
{
  int16_t  temp_x100;
  uint32_t press_pa;
  int16_t  ds_x100;
  uint16_t speed_x10;
  uint16_t rpm;
  uint32_t tEnv, tDs, tSpd;      /* tick of last frame */
  uint8_t  gotEnv, gotDs, gotSpd;/* at least one frame ever received */
} s_d;

static uint32_t s_toEnv, s_toDs, s_toSpd;
static osMutexId_t s_mx;

static void lock(void)   { if (s_mx != NULL) osMutexAcquire(s_mx, osWaitForever); }
static void unlock(void) { if (s_mx != NULL) osMutexRelease(s_mx); }

void VehicleData_Init(uint32_t env_timeout_ms, uint32_t ds_timeout_ms, uint32_t speed_timeout_ms)
{
  s_toEnv = env_timeout_ms;
  s_toDs  = ds_timeout_ms;
  s_toSpd = speed_timeout_ms;
  s_mx    = osMutexNew(NULL);
}

void VehicleData_SetEnv(int16_t temp_x100, uint32_t press_pa)
{
  uint32_t now = osKernelGetTickCount();
  lock();
  s_d.temp_x100 = temp_x100;
  s_d.press_pa  = press_pa;
  s_d.tEnv      = now;
  s_d.gotEnv    = 1;
  unlock();
}

void VehicleData_SetDs(int16_t temp_x100)
{
  uint32_t now = osKernelGetTickCount();
  lock();
  s_d.ds_x100 = temp_x100;
  s_d.tDs     = now;
  s_d.gotDs   = 1;
  unlock();
}

void VehicleData_SetSpeed(uint16_t speed_x10, uint16_t rpm)
{
  uint32_t now = osKernelGetTickCount();
  lock();
  s_d.speed_x10 = speed_x10;
  s_d.rpm       = rpm;
  s_d.tSpd      = now;
  s_d.gotSpd    = 1;
  unlock();
}

void VehicleData_Snapshot(VehicleSnapshot_t *out)
{
  uint32_t now = osKernelGetTickCount();

  lock();
  out->temp_x100  = s_d.temp_x100;
  out->press_pa   = s_d.press_pa;
  out->ds_x100    = s_d.ds_x100;
  out->speed_x10  = s_d.speed_x10;
  out->rpm        = s_d.rpm;
  out->envValid   = (uint8_t)(s_d.gotEnv && ((now - s_d.tEnv) <= s_toEnv));
  out->dsValid    = (uint8_t)(s_d.gotDs  && ((now - s_d.tDs)  <= s_toDs));
  out->speedValid = (uint8_t)(s_d.gotSpd && ((now - s_d.tSpd) <= s_toSpd));
  unlock();
}
