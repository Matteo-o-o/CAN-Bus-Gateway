#include "brake.h"
#include <stdio.h>
#include <stdint.h>

int main(void)
{
    // pressed -> 0x01, 42 % -> 0x2A, expected frame: 01 2A
    brake_data_t brake_data_test_1 = {.brake_pressed = true, .pedal_position = 42};
    uint8_t frame[2];

    if (brake_encode(&brake_data_test_1, frame) == false) {
        printf("Encode fail\n");
        return 1;
    }
    printf("Data encoded : %02X %02X\n", frame[0], frame[1]);

    brake_data_t brake_data_test_2 = {0};
    if (brake_decode(frame, &brake_data_test_2) == false) {
        printf("Decode fail\n");
        return 1;
    }
    printf("Decoded brake_pressed : %d\n", brake_data_test_2.brake_pressed);
    printf("Decoded pedal_position : %u\n", brake_data_test_2.pedal_position);

    return 0;
}