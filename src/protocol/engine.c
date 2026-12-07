#include "engine.h"
#include <stddef.h>

bool engine_encode(const engine_data_t *in,uint8_t out[3]){
    if(in == NULL || out ==NULL ){
        return false;
    }

    if(in->engine_speed > ENGINE_SPEED_MAX ){
        return false;
    }

    if((in->coolant_temp > ENGINE_COOLANT_MAX ) || (in->coolant_temp < ENGINE_COOLANT_MIN) ){
        return false;
    }

    out[0] = in->engine_speed & 0xFF;
    out[1] = (in->engine_speed >> 8) & 0xFF;

    out[2] = in->coolant_temp + ENGINE_COOLANT_OFFSET;

    return true;
}

bool engine_decode(const uint8_t in[3],engine_data_t *out){
    if(in == NULL || out == NULL ){
        return false;
    }

    uint16_t engine_speed = in[0] + (in[1] << 8);

    if(engine_speed > ENGINE_SPEED_MAX){
        return false;
    }

    int16_t coolant_temp = in[2] - ENGINE_COOLANT_OFFSET;

    if(coolant_temp > ENGINE_COOLANT_MAX){
        return false;
    }

    out->engine_speed = engine_speed;
    out->coolant_temp = coolant_temp;


    return true;
}


