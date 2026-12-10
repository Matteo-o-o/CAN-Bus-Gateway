#include "parser.h"
#include <stdio.h>

int main(void){
    // ============================================================
    // Test 1: get frame type
    // ============================================================

    // Valid ID and DLC
    if(parser_get_type(BRAKE_DATA_ID, BRAKE_DATA_DLC) != FRAME_BRAKE_DATA){
        printf("Brake data frame not recognized\n");
        return 1;
    }
    if(parser_get_type(BRAKE_HB_ID, BRAKE_HB_DLC) != FRAME_BRAKE_HB){
        printf("Brake heartbeat frame not recognized\n");
        return 1;
    }
    if(parser_get_type(ENGINE_DATA_ID, ENGINE_DATA_DLC) != FRAME_ENGINE_DATA){
        printf("Engine data frame not recognized\n");
        return 1;
    }
    if(parser_get_type(ENGINE_HB_ID, ENGINE_HB_DLC) != FRAME_ENGINE_HB){
        printf("Engine heartbeat frame not recognized\n");
        return 1;
    }
    if(parser_get_type(DASH_HB_ID, DASH_HB_DLC) != FRAME_DASH_HB){
        printf("Dashboard heartbeat frame not recognized\n");
        return 1;
    }

    // valid ID but wrong DLC: must be rejected
    if(parser_get_type(BRAKE_DATA_ID, BRAKE_DATA_DLC + 1) != FRAME_UNKNOWN){
        printf("Brake data: invalid DLC not detected\n");
        return 1;
    }
    if(parser_get_type(BRAKE_HB_ID, BRAKE_HB_DLC + 1) != FRAME_UNKNOWN){
        printf("Brake heartbeat: invalid DLC not detected\n");
        return 1;
    }
    if(parser_get_type(ENGINE_DATA_ID, ENGINE_DATA_DLC - 1) != FRAME_UNKNOWN){
        printf("Engine data: invalid DLC not detected\n");
        return 1;
    }
    if(parser_get_type(ENGINE_HB_ID, ENGINE_HB_DLC + 1) != FRAME_UNKNOWN){
        printf("Engine heartbeat: invalid DLC not detected\n");
        return 1;
    }
    if(parser_get_type(DASH_HB_ID, DASH_HB_DLC + 1) != FRAME_UNKNOWN){
        printf("Dashboard heartbeat: invalid DLC not detected\n");
        return 1;
    }

    // Unknown ID: must be rejected 
    if(parser_get_type(0x7FF, 2) != FRAME_UNKNOWN){
        printf("Unknown ID not detected\n");
        return 1;
    }
    // Extended ID: must not be mistaken for the BRAKE_DATA ID
    if(parser_get_type(0x10000004, BRAKE_DATA_DLC) != FRAME_UNKNOWN){
        printf("Extended ID mistaken for a standard ID\n");
        return 1;
    }

    printf("Test get frame type: OK\n");



    // ============================================================
    // Test 2: parser decode
    // ============================================================


    uint8_t brake_data_test[2] = {0x01,0x2A}; // valid data
    parsed_frame_t out_test = {0};

    if((parser_decode(BRAKE_DATA_ID,BRAKE_DATA_DLC,brake_data_test,&out_test)) == false){
        printf("Decode parser frame failed\n");
        return 1;
    }
    else{
        if(out_test.type != FRAME_BRAKE_DATA){
            printf("frame type data decoded is wrong\n");
            return 1;
        }
        if(out_test.data.brake.brake_pressed != true){   // true = 0x01
            printf("brake pressed data decoded is wrong\n");
            return 1;
        }
        if(out_test.data.brake.pedal_position != 0x2A){
            printf("brake position data decoded is wrong\n");
            return 1;
        }
    }

    uint8_t brake_data_test_2[2] = {0x01,0x65}; // wrong data (0x65 = 101 and the range is 0 -> 100 for pedal position)
    parsed_frame_t out_test_2 = {0};

    if(parser_decode(BRAKE_DATA_ID,BRAKE_DATA_DLC,brake_data_test_2,&out_test_2)){
        printf("Wrong data not detected\n");
        return 1;
    }
    else{
        if( out_test_2.type != FRAME_UNKNOWN){
            printf("Output (type) modified on failure\n");
            return 1;
        }
        if(out_test_2.data.brake.brake_pressed != 0 || out_test_2.data.brake.pedal_position != 0){
            printf("Output (data) modified on failure\n");
            return 1;

        }
    }

    
    
    
    printf("Test parser decode : ok\n");

    return 0;
}