#ifndef CAN_BIT_STUFFING_H
#define CAN_BIT_STUFFING_H

#include <stdint.h>
#include <stddef.h>

// Apply CAN bit stuffing: after 5 consecutive bits of the same value,
// insert one bit of the opposite value. The inserted bit counts as the
// first bit of the next run
// in: input bits, one bit (0 or 1) per element
// in_count: number of bits in the input array
// out: output array, one bit per element
// out_max: capacity of the output array
// Returns the number of bits written to out, or 0 on error
size_t can_bit_stuff(const uint8_t *in, size_t in_count, uint8_t *out, size_t out_max);

#endif // CAN_BIT_STUFFING_H