#include "can_frame_bits.h"

size_t can_frame_build_bits(uint32_t id, uint8_t dlc, const uint8_t *data, uint8_t *bits, size_t bits_max){
    if(bits == NULL){
        return 0;
    }
    if(dlc > 0 && data == NULL){
        return 0;
    }
    if(id > 0x7FF){
        return 0;
    }
    if(dlc > 8){
        return 0;
    }
    //  1 (SOF) + 11 (id) + 1 (RTR) + 1 (IDE) + 1 (r0) + 4 (DLC) = 19 + 8*DLC (DATA)
    size_t total = 19 + (size_t)dlc*8;
    if(bits_max < total){
        return 0;
    }

    // Index for writing
    size_t pos = 0;

    // SOF = 0
    bits[pos] = 0;
    pos++;

    // ID (11 bits)
    for(size_t i = 0; i<11; i++){
        bits[pos] = ((id >> (10-i)) & 0x1);
        pos++;
    }

    // RTR = 0
    bits[pos] = 0;
    pos++;
    // IDE = 0
    bits[pos] = 0;
    pos++;
    // r0  = 0
    bits[pos] = 0;
    pos++;

    // DLC (4 bits)

    for(size_t i=0; i<4;i++){
        bits[pos] = (dlc >> (3-i)) & 0x1;
        pos++;
    }

    // Data (dlc bytes)

    for(size_t i = 0; i<dlc;i++){
        for(size_t j=0;j<8;j++){
            bits[pos] = (data[i] >> (7-j) ) & 0x1;
            pos++;
        }
    }

    return pos;


}