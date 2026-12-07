#ifndef BRAKE_H
#define BRAKE_H
#include <stdint.h>
#include <stdbool.h>

#define BRAKE_PEDAL_MAX 100

typedef struct{
    bool brake_pressed;
    uint8_t pedal_position;
}brake_data_t;

// Encode brake date into 3 bytes 
bool brake_encode(const brake_data_t *in, uint8_t out[2]);

// Decode 3 bytes into brake data
bool brake_decode(const uint8_t in[2], brake_data_t *out);


#endif // BRAKE_H