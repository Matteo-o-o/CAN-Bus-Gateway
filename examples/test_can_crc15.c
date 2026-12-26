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
    
    if(can_crc15_update(0x4599U, 0U) != 0x4EABU){
        printf("Test 1: crc 0x4599, bit 0 ,crc update should be 0x4EAB\n");
        return 1;
    }
    if(can_crc15_update(0x4599U, 1U) != 0x0B32U){
        printf("Test 1: crc 0x4599, bit 1, crc update should be 0x0B32\n");
        return 1;
    }
    printf("CRC update on 1 bit  : ok\n");
    return 0;





}