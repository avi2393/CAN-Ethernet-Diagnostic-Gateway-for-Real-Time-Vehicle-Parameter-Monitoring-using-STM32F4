/**
 * vehicle_data.h - latest received values + freshness, protected by its own mutex
 *
 *  Writers : CanRxTask  (VehicleData_Set*)
 *  Readers : StatusTask, EthTask (VehicleData_Snapshot -> consistent copy)
 * Never call Log_Print while holding this mutex (it is only held inside this file).
 */
#ifndef VEHICLE_DATA_H
#define VEHICLE_DATA_H

#include <stdint.h>

typedef struct
{
  int16_t  temp_x100;     /* BMP280, 0.01 degC */
  uint32_t press_pa;      /* BMP280, Pa */
  int16_t  ds_x100;       /* DS18B20, 0.01 degC */
  uint16_t speed_x10;     /* 0.1 km/h */
  uint16_t rpm;
  uint8_t  envValid;      /* 1 = value received within its timeout */
  uint8_t  dsValid;
  uint8_t  speedValid;
} VehicleSnapshot_t;

void VehicleData_Init(uint32_t env_timeout_ms, uint32_t ds_timeout_ms, uint32_t speed_timeout_ms);
void VehicleData_SetEnv(int16_t temp_x100, uint32_t press_pa);
void VehicleData_SetDs(int16_t temp_x100);
void VehicleData_SetSpeed(uint16_t speed_x10, uint16_t rpm);
void VehicleData_Snapshot(VehicleSnapshot_t *out);

#endif /* VEHICLE_DATA_H */
