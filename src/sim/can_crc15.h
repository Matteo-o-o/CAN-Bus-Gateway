#ifndef CAN_CRC15_H
#define CAN_CRC15_H

#include <stdint.h>

// CAN CRC-15 (polynomial 0x4599), computed one bit at a time.
// crc: current register value (start from 0).
// bit: next bit of the frame, 0 or 1.
// Returns the updated 15-bit CRC.
uint16_t can_crc15_update(uint16_t crc, uint8_t bit);

#endif // CAN_CRC15_H