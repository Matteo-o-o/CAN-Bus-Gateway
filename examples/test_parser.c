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
    return 0;
}