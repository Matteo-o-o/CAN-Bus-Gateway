#include "can_crc15.h"

uint16_t can_crc15_update(uint16_t crc, uint8_t bit){

    uint8_t feedback = ((crc >> 14) & 1) ^ (bit & 1);

    crc = (uint16_t)((crc << 1) & 0x7FFFU);

    if(feedback == 1){
        crc = (uint16_t)(crc ^ 0x4599U);
    } 

    return crc;
}

uint16_t can_crc15_compute(const uint8_t *bits, size_t count){
    if(bits == NULL){
        return 0;
    }
    uint16_t crc = 0;

    for(size_t i = 0; i< count ; i++ ){
        crc = can_crc15_update(crc,bits[i]);
    }
    
    return crc;
    
}