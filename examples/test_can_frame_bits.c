#include "can_frame_bits.h"
#include <stdio.h>

int main(void){

    uint8_t bits[100];
    size_t count;

    // ============================================================
    // Test 1: minimal frame, id 0, no data
    // ============================================================

    count = can_frame_build_bits(0x000, 0, NULL, bits, sizeof(bits));
    //  1 (SOF) + 11 (id) + 1 (RTR) + 1 (IDE) + 1 (r0) + 4 (DLC) = 19 + 8*DLC(DATA) = 19 bits
    if(count != 19){
        printf("Test 1: id 0x000, dlc 0, count should be 19\n");
        return 1;
    }
    for(size_t i = 0; i < count; i++){
        if(bits[i] != 0){
            printf("Test 1: bit %zu should be 0\n", i);
            return 1;
        }
    }
    printf("Frame bits, minimal frame : ok\n");

    // ============================================================
    // Test 2: id 0x7FF, no data
    // ============================================================

    // 0x7FF = 111 1111 1111
    uint8_t expected_2[] = {0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0}; // SOF (1 bit): 0 , ID (11 bit) : 1 ,else 0

    count = can_frame_build_bits(0x7FF, 0, NULL, bits, sizeof(bits));
    if(count != 19){
        printf("Test 2: id 0x7FF, dlc 0, count should be 19\n");
        return 1;
    }
    for(size_t i = 0; i < count; i++){
        if(bits[i] != expected_2[i]){
            printf("Test 2: bit %zu is wrong\n", i);
            return 1;
        }
    }
    printf("Frame bits, id 0x7FF : ok\n");

    // ============================================================
    // Test 3: brake frame, id 0x004(BRAKE_DATA_ID), 2 data bytes
    // ============================================================

    uint8_t data_3[]     = {1,100};   // brake_pressed = 1 and pedal_position 100
    // SOF : 0
    // ID (0x004) : 000 0000 0100
    // RTR , IDE , r0 = 0, 0, 0
    // DLC (2) = 0010
    // Data (1 = 0x01 and 100 = 0x64)= 0000 0001 0110 0100
    uint8_t expected_3[] = {0, 0,0,0,0,0,0,0,0,1,0,0, 0,0,0 ,0,0,1,0 ,0,0,0,0, 0,0,0,1, 0,1,1,0, 0,1,0,0};  

    count = can_frame_build_bits(0x004, 2, data_3, bits, sizeof(bits));
    // 19 + 8*2 = 35
    if(count != 35){
        printf("Test 3: id 0x004, dlc 2, count should be 35\n");
        return 1;
    }
    for(size_t i = 0; i < count; i++){
        if(bits[i] != expected_3[i]){
            printf("Test 3: bit %zu is wrong\n", i);
            return 1;
        }
    }
    printf("Frame bits, brake frame : ok\n");

    // ============================================================
    // Test 4: engine frame, id 0x010, 3 data bytes
    // ============================================================

    uint8_t data_4[] = {0x40, 0x1F, 0x5A};   // engine speed 8000 (0x1F40, little endian), coolant temp raw 90 (50 degC after offset)
    // SOF : 0
    // ID (0x010) : 000 0001 0000
    // RTR , IDE , r0 = 0, 0, 0
    // DLC (3) = 0011
    // Data (0x40, 0x1F, 0x5A) : 0100 0000 0001 1111 0101 1010
    uint8_t expected_4[] = {0, 0,0,0,0,0,0,1,0,0,0,0, 0,0,0, 0,0,1,1, 0,1,0,0,0,0,0,0, 0,0,0,1,1,1,1,1, 0,1,0,1,1,0,1,0};

    count = can_frame_build_bits(0x010, 3, data_4, bits, sizeof(bits));
    if(count != 43){
        printf("Test 4: id 0x010, dlc 3, count should be 43\n");
        return 1;
    }
    for(size_t i = 0; i < count; i++){
        if(bits[i] != expected_4[i]){
            printf("Test 4: bit %zu is wrong\n", i);
            return 1;
        }
    }
    printf("Frame bits, engine frame : ok\n");

    // ============================================================
    // Test 5: buffer capacity, exact size and one bit too small
    // ============================================================

    count = can_frame_build_bits(0x000, 0, NULL, bits, 19);   // exact size
    if(count != 19){
        printf("Test 5: bits_max 19 should be accepted\n");
        return 1;
    }
    count = can_frame_build_bits(0x000, 0, NULL, bits, 18);   // one bit too small
    if(count != 0){
        printf("Test 5: bits_max 18 should be rejected\n");
        return 1;
    }
    printf("Frame bits, buffer capacity : ok\n");

    // ============================================================
    // Test 6: invalid input
    // ============================================================

    uint8_t data_6[] = { 0x00, 0x00 };

    if(can_frame_build_bits(0x004, 2, data_6, NULL, sizeof(bits)) != 0){
        printf("Test 6: NULL bits should be rejected\n");
        return 1;
    }
    if(can_frame_build_bits(0x004, 9, data_6, bits, sizeof(bits)) != 0){
        printf("Test 6: dlc 9 should be rejected\n");
        return 1;
    }
    if(can_frame_build_bits(0x800, 2, data_6, bits, sizeof(bits)) != 0){
        printf("Test 6: id 0x800 should be rejected\n");
        return 1;
    }
    if(can_frame_build_bits(0x004, 2, NULL, bits, sizeof(bits)) != 0){
        printf("Test 6: NULL data with dlc 2 should be rejected\n");
        return 1;
    }
    printf("Frame bits, invalid input : ok\n");

    return 0;
}