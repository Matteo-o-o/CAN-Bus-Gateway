#ifndef CAN_FRAME_BITS_H
#define CAN_FRAME_BITS_H

#include <stdint.h>
#include <stddef.h>

// Build the bit sequence of a CAN data frame, from SOF to the end
// of the data field (the CRC is not included)
// id: 11-bit identifier. dlc: data length, 0 to 8
// data: payload bytes, at least dlc bytes
// bits: output array, one bit (0 or 1) per element
// bits_max: capacity of the bits array
// Returns the number of bits written, or 0 on error
size_t can_frame_build_bits(uint32_t id, uint8_t dlc, const uint8_t *data, uint8_t *bits, size_t bits_max);


#endif // CAN_FRAME_BITS_H