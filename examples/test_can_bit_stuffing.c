#include "can_bit_stuffing.h"
#include <stdio.h>

int main(void){

    uint8_t out[200];
    size_t count;

    // ============================================================
    // Test 1: no run of 5, nothing inserted
    // ============================================================

    uint8_t in_1[] = {0,1,0,1,0,1,0,1,0};

    count = can_bit_stuff(in_1, 9, out, sizeof(out));
    if(count != 9){
        printf("Test 1: alternating bits, count should be 9\n");
        return 1;
    }
    for(size_t i = 0; i < count; i++){
        if(out[i] != in_1[i]){
            printf("Test 1: bit %zu should be unchanged\n", i);
            return 1;
        }
    }
    printf("Bit stuffing, no insertion : ok\n");

    // ============================================================
    // Test 2: five zeros, one 1 inserted
    // ============================================================

    uint8_t in_2[]       = {0,0,0,0,0};
    uint8_t expected_2[] = {0,0,0,0,0,1};

    count = can_bit_stuff(in_2, 5, out, sizeof(out));
    if(count != 6){
        printf("Test 2: five zeros, count should be 6\n");
        return 1;
    }
    for(size_t i = 0; i < count; i++){
        if(out[i] != expected_2[i]){
            printf("Test 2: bit %zu is wrong\n", i);
            return 1;
        }
    }
    printf("Bit stuffing, five zeros : ok\n");

    // ============================================================
    // Test 3: ten zeros, the inserted bit starts the next run
    // ============================================================

    uint8_t in_3[]       = {0,0,0,0,0,0,0,0,0,0};
    uint8_t expected_3[] = {0,0,0,0,0,1,0,0,0,0,0,1};

    count = can_bit_stuff(in_3, 10, out, sizeof(out));
    if(count != 12){
        printf("Test 3: ten zeros, count should be 12\n");
        return 1;
    }
    for(size_t i = 0; i < count; i++){
        if(out[i] != expected_3[i]){
            printf("Test 3: bit %zu is wrong\n", i);
            return 1;
        }
    }
    printf("Bit stuffing, ten zeros : ok\n");

    // ============================================================
    // Test 4: worst case, 13 bits give 3 inserted bits
    // ============================================================

    uint8_t in_4[]       = {0,0,0,0,0,1,1,1,1,0,0,0,0};
    uint8_t expected_4[] = {0,0,0,0,0,1,1,1,1,1,0,0,0,0,0,1};

    count = can_bit_stuff(in_4, 13, out, sizeof(out));
    if(count != 16){
        printf("Test 4: worst case, count should be 16\n");
        return 1;
    }
    for(size_t i = 0; i < count; i++){
        if(out[i] != expected_4[i]){
            printf("Test 4: bit %zu is wrong\n", i);
            return 1;
        }
    }
    printf("Bit stuffing, worst case : ok\n");

    // ============================================================
    // Test 5: invalid input and output capacity
    // ============================================================

    if(can_bit_stuff(NULL, 5, out, sizeof(out)) != 0){
        printf("Test 5: NULL in should be rejected\n");
        return 1;
    }
    if(can_bit_stuff(in_2, 5, NULL, sizeof(out)) != 0){
        printf("Test 5: NULL out should be rejected\n");
        return 1;
    }
    if(can_bit_stuff(in_2, 0, out, sizeof(out)) != 0){
        printf("Test 5: in_count 0 should be rejected\n");
        return 1;
    }
    if(can_bit_stuff(in_2, 5, out, 6) != 6){
        printf("Test 5: out_max 6 should be accepted\n");
        return 1;
    }
    if(can_bit_stuff(in_2, 5, out, 5) != 0){
        printf("Test 5: out_max 5 should be rejected\n");
        return 1;
    }
    printf("Bit stuffing, invalid input and capacity : ok\n");

    return 0;
}