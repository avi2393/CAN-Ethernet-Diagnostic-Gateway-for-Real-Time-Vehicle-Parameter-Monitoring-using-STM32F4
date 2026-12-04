/**
 * can_protocol.h - CAN frame IDs and data layout (Board A sender / Board B receiver)
 *
 * No HAL or RTOS includes. All IDs are 11-bit standard IDs, all multi-byte
 * fields are LITTLE-ENDIAN.
 *
 *   0x100  DLC 6  ENV     [0..1] temperature int16 (0.01 degC)  [2..5] pressure uint32 (Pa)
 *   0x101  DLC 2  DS18B20 [0..1] temperature int16 (0.01 degC)
 *   0x102  DLC 4  SPEED   [0..1] speed uint16 (0.1 km/h)        [2..3] wheel rpm uint16
 *   0x103  reserved (commands Board B -> Board A)
 */
#ifndef CAN_PROTOCOL_H
#define CAN_PROTOCOL_H

#include <stdint.h>

#define CANP_ID_ENV     0x100U
#define CANP_ID_DS      0x101U
#define CANP_ID_SPEED   0x102U
#define CANP_ID_CMD     0x103U

#define CANP_DLC_ENV    6U
#define CANP_DLC_DS     2U
#define CANP_DLC_SPEED  4U

static inline uint16_t CanP_Get16(const uint8_t *d)
{
  return (uint16_t)((uint16_t)d[0] | ((uint16_t)d[1] << 8));
}

static inline uint32_t CanP_Get32(const uint8_t *d)
{
  return (uint32_t)d[0] | ((uint32_t)d[1] << 8) |
         ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
}

static inline void CanP_UnpackEnv(const uint8_t *d, int16_t *temp_x100, uint32_t *press_pa)
{
  *temp_x100 = (int16_t)CanP_Get16(d);
  *press_pa  = CanP_Get32(d + 2);
}

static inline void CanP_UnpackDs(const uint8_t *d, int16_t *temp_x100)
{
  *temp_x100 = (int16_t)CanP_Get16(d);
}

static inline void CanP_UnpackSpeed(const uint8_t *d, uint16_t *kmh_x10, uint16_t *rpm)
{
  *kmh_x10 = CanP_Get16(d);
  *rpm     = CanP_Get16(d + 2);
}

#endif /* CAN_PROTOCOL_H */
