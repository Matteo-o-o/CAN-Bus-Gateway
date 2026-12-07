#include "engine.h"
#include <stdio.h>
#include <stdint.h>


int main(void){

    // 3000 rpm -> 0x0BB8, 90 degC + 40 offset -> 0x82, expected frame: B8 0B 82
    engine_data_t engine_data_test_1 = {.engine_speed = 3000, .coolant_temp = 90};

    uint8_t frame[3];

    if(engine_encode(&engine_data_test_1,frame) == false){
        printf("Encode code fail \n");
        return 1;
    }

    printf("Data encoded : ");
    printf("%02X %02X %02X", frame[0], frame[1], frame[2]); 
    printf("\n");


    engine_data_t engine_data_test_2 = {0};

    if(!engine_decode(frame,&engine_data_test_2)){
        printf("Decode code fail \n");
        return 0;
    }

    printf("Data Decoded Speed : ");
    printf("%u\n",engine_data_test_2.engine_speed );
    printf("Data Decoded coolant temp : ");
    printf("%d\n",engine_data_test_2.coolant_temp);


    printf("\n");



    return 0;
}


