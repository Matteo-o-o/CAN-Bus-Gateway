#ifndef CAN_CRC15_H
#define CAN_CRC15_H

#include <stdint.h>
#include <stddef.h>

// CAN CRC-15 (polynomial 0x4599), computed one bit at a time.
// crc: current register value (start from 0).
// bit: next bit of the frame, 0 or 1.
// Returns the updated 15-bit CRC.
uint16_t can_crc15_update(uint16_t crc, uint8_t bit);

// Compute the CAN CRC-15 of a bit sequence.
// bits: array where each element is 0 or 1, in transmission order.
// count: number of bits in the array.
// Returns the 15-bit CRC, starting from a crc value of 0.
uint16_t can_crc15_compute(const uint8_t *bits, size_t count);

#endif // CAN_CRC15_H