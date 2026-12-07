#ifndef ENGINE_H
#define ENGINE_H

#include <stdint.h>
#include <stdbool.h>

#define ENGINE_SPEED_MAX 8000
#define ENGINE_COOLANT_MAX 150
#define ENGINE_COOLANT_MIN (-40)
#define ENGINE_COOLANT_OFFSET 40

typedef struct{
    uint16_t engine_speed; // rpm 0 to 8000
    int16_t coolant_temp; // -40 to 150 degC
}engine_data_t;

// Encode engine date into 3 bytes 
bool engine_encode(const engine_data_t *in,uint8_t out[3]);

// Decode 3 bytes into engine data
bool engine_decode(const uint8_t in[3],engine_data_t *out);


#endif // ENGINE_H