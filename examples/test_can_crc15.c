#include "can_crc15.h"
#include <stdio.h>

int main(void){

    // ============================================================
    // Test 1: CRC update on 1 bit 
    // ============================================================

    if(can_crc15_update(0x0000,0) != 0){
        printf("Test 1: crc 0x0000, bit 0 ,crc update should be 0X000\n");
        return 1;
    }
    if(can_crc15_update(0x0000,1) != 0x4599){
        printf("Test 1: crc 0x0000, bit 1 ,crc update should be 0x4599\n");
        return 1;
    }
    if(can_crc15_update(0x0001,0) != 0x0002){
        printf("Test 1: crc 0x0001, bit 0 ,crc update should be 0x0002\n");
        return 1;
    }
    if(can_crc15_update(0x0001,1) != 0x459B){
        printf("Test 1: crc 0x0001, bit 1 ,crc update should be 0x459B\n");
        return 1;
    }
    
    if(can_crc15_update(0x4599, 0) != 0x4EAB){
        printf("Test 1: crc 0x4599, bit 0 ,crc update should be 0x4EAB\n");
        return 1;
    }
    if(can_crc15_update(0x4599, 1) != 0x0B32){
        printf("Test 1: crc 0x4599, bit 1, crc update should be 0x0B32\n");
        return 1;
    }
    printf("CRC update on 1 bit  : ok\n");

    // ============================================================
    // Test 2: CRC compute on a bit sequence
    // ============================================================

    uint8_t bits_1[]     = {1};
    uint8_t bits_10[]    = {1, 0};
    uint8_t bits_11[]    = {1, 1};
    uint8_t bits_byte[]  = {1, 0, 1, 1, 0, 0, 1, 0};

    if(can_crc15_compute(NULL, 3) != 0x0000){
        printf("Test 2: NULL bits, crc compute should be 0x0000\n");
        return 1;
    }
    if(can_crc15_compute(bits_10, 0) != 0x0000){
        printf("Test 2: count 0, crc compute should be 0x0000\n");
        return 1;
    }
    if(can_crc15_compute(bits_1, 1) != 0x4599){
        printf("Test 2: bits {1}, crc compute should be 0x4599\n");
        return 1;
    }
    if(can_crc15_compute(bits_10, 2) != 0x4EAB){
        printf("Test 2: bits {1,0}, crc compute should be 0x4EAB\n");
        return 1;
    }
    if(can_crc15_compute(bits_11, 2) != 0x0B32){
        printf("Test 2: bits {1,1}, crc compute should be 0x0B32\n");
        return 1;
    }
    if(can_crc15_compute(bits_byte, 8) != 0x1A01){
        printf("Test 2: bits {1,0,1,1,0,0,1,0}, crc compute should be 0x1A01\n");
        return 1;
    }
    printf("CRC compute on a bit sequence : ok\n");

    return 0;





}