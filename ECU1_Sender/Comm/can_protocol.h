/**
 * @file    can_protocol.h
 * @brief   CAN frame IDs, data layout and pack/unpack helpers.
 *          Shared by Board A (sender) and Board B (receiver).
 *
 * Frame layout (all values little-endian, standard 11-bit ID, 500 kbit/s)
 *
 *   ID     DLC  Bytes   Content
 *   0x100  6    0..1    BMP280 temperature, int16,  degC * 100
 *               2..5    BMP280 pressure,    uint32, Pa
 *   0x101  2    0..1    DS18B20 temperature, int16, degC * 100
 *   0x102  4    0..1    speed,      uint16, km/h * 10
 *               2..3    wheel rpm,  uint16
 */
#ifndef CAN_PROTOCOL_H
#define CAN_PROTOCOL_H

#include <stdint.h>

/* ---- frame IDs ---- */
#define CANP_ID_ENV      0x100U   /* BMP280 temperature + pressure */
#define CANP_ID_DS       0x101U   /* DS18B20 temperature           */
#define CANP_ID_SPEED    0x102U   /* speed + wheel rpm             */

/* ---- data length of each frame ---- */
#define CANP_DLC_ENV     6U
#define CANP_DLC_DS      2U
#define CANP_DLC_SPEED   4U

/**
 * Message stored in the RTOS queue (canTxQueue, item size = 16 bytes).
 * If you change this struct, change "Item Size" of the queue in CubeMX.
 */
typedef struct
{
  uint32_t id;        /* standard 11-bit ID          */
  uint8_t  dlc;       /* number of valid data bytes  */
  uint8_t  data[8];
  uint8_t  pad[3];    /* keeps the size at 16 bytes  */
} CanMsg_t;

/* Build fails (negative array size) if CanMsg_t is not exactly 16 bytes. */
typedef char CanMsg_size_must_be_16[(sizeof(CanMsg_t) == 16U) ? 1 : -1];

/* ---- pack (sender side) ---- */
void CanProto_PackEnv  (CanMsg_t *m, int16_t temp_x100, uint32_t press_pa);
void CanProto_PackDs   (CanMsg_t *m, int16_t ds_x100);
void CanProto_PackSpeed(CanMsg_t *m, uint16_t kmh_x10, uint16_t rpm);

/* ---- unpack (receiver side) : return 1 if id/dlc match, else 0 ---- */
uint8_t CanProto_UnpackEnv  (const CanMsg_t *m, int16_t *temp_x100, uint32_t *press_pa);
uint8_t CanProto_UnpackDs   (const CanMsg_t *m, int16_t *ds_x100);
uint8_t CanProto_UnpackSpeed(const CanMsg_t *m, uint16_t *kmh_x10, uint16_t *rpm);

#endif /* CAN_PROTOCOL_H */
