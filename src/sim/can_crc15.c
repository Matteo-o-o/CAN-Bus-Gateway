#include "can_crc15.h"

uint16_t can_crc15_update(uint16_t crc, uint8_t bit){


    uint8_t feedback = ((crc >> 14) & 1) ^ (bit & 1);

    crc = (uint16_t)((crc << 1) & 0x7FFFU);

    if(feedback == 1){
        crc = (uint16_t)(crc ^ 0x4599U);
    } 

    return crc;
}
