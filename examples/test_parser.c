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

    // ============================================================
    // Test 3: parser decode, valid engine data
    // ============================================================

    // Raw frame: 3000 rpm = 0x0BB8 in little-endian (low byte first),coolant temperature 90 degC is stored with an offset of +40 (90 + 40 = 130)
    uint8_t engine_data_test[3] = {0xB8, 0x0B, 130};
    parsed_frame_t out_test_3 = {0};

    // A valid frame must be decoded successfully
    if(parser_decode(ENGINE_DATA_ID, ENGINE_DATA_DLC, engine_data_test, &out_test_3) == false){
        printf("Decode engine frame failed\n");
        return 1;
    }

    // The parser must tag the frame with the right type
    if(out_test_3.type != FRAME_ENGINE_DATA){
        printf("Engine frame type decoded is wrong\n");
        return 1;
    }

    // Two bytes must be rebuilt into one uint16 (0x0B << 8 | 0xB8 = 3000)
    if(out_test_3.data.engine.engine_speed != 3000){
        printf("Engine speed decoded is wrong\n");
        return 1;
    }

    // The +40 offset must be removed by the decoder
    if(out_test_3.data.engine.coolant_temp != 90){
        printf("Coolant temperature decoded is wrong\n");
        return 1;
    }

    printf("Engine data decode test: OK\n");

    // ============================================================
    // Test 4: parser decode, invalid engine data (all or nothing)
    // ============================================================

    // Speed out of range: 8001 = 0x1F41, little-endian -> {0x41, 0x1F}. Max is 8000.
    uint8_t engine_bad_speed[3] = {0x41, 0x1F, 130};
    parsed_frame_t out_test_4 = {0};

    // Fill the output with known values to prove it is not touched on failure
    out_test_4.type = FRAME_UNKNOWN;
    out_test_4.data.engine.engine_speed = 1234;
    out_test_4.data.engine.coolant_temp = 55;

    // The frame must be rejected
    if(parser_decode(ENGINE_DATA_ID, ENGINE_DATA_DLC, engine_bad_speed, &out_test_4) == true){
        printf("Engine speed out of range accepted\n");
        return 1;
    }
    // The output must be unchanged
    if(out_test_4.type != FRAME_UNKNOWN){
        printf("Output type modified on failure (speed)\n");
        return 1;
    }
    if(out_test_4.data.engine.engine_speed != 1234){
        printf("Output speed modified on failure\n");
        return 1;
    }
    if(out_test_4.data.engine.coolant_temp != 55){
        printf("Output temperature modified on failure (speed case)\n");
        return 1;
    }

    // Temperature out of range: raw 191 (max raw is 190). Speed is valid (3000 = 0x0BB8).
    uint8_t engine_bad_temp[3] = {0xB8, 0x0B, 191};
    parsed_frame_t out_test_5 = {0};

    out_test_5.type = FRAME_UNKNOWN;
    out_test_5.data.engine.engine_speed = 1234;
    out_test_5.data.engine.coolant_temp = 55;

    // The frame must be rejected, even though the speed is valid
    if(parser_decode(ENGINE_DATA_ID, ENGINE_DATA_DLC, engine_bad_temp, &out_test_5) == true){
        printf("Coolant temperature out of range accepted\n");
        return 1;
    }
    // The valid speed must not have been written into the output
    if(out_test_5.type != FRAME_UNKNOWN){
        printf("Output type modified on failure (temperature)\n");
        return 1;
    }
    if(out_test_5.data.engine.engine_speed != 1234){
        printf("Output speed modified on failure (temperature case)\n");
        return 1;
    }
    if(out_test_5.data.engine.coolant_temp != 55){
        printf("Output temperature modified on failure\n");
        return 1;
    }

    printf("Engine data invalid decode test: OK\n");

    // ============================================================
    // Test 5: parser decode, valid heartbeat (BRAKE_HB, OK state)
    // ============================================================

    // Raw frame: byte 0 = node_state (1 = OK), byte 1 = counter (7)
    uint8_t brake_hb_test[2] = {0x01, 0x07};
    parsed_frame_t out_test_6 = {0};

    // A valid heartbeat must be decoded successfully
    if(parser_decode(BRAKE_HB_ID, BRAKE_HB_DLC, brake_hb_test, &out_test_6) == false){
        printf("Decode brake heartbeat failed\n");
        return 1;
    }

    // The parser must tag the frame with the right type
    if(out_test_6.type != FRAME_BRAKE_HB){
        printf("Brake heartbeat type decoded is wrong\n");
        return 1;
    }

    // The raw state byte must be converted to the right enum value
    if(out_test_6.data.heartbeat.node_state != NODE_STATE_OK){
        printf("Brake heartbeat node_state decoded is wrong\n");
        return 1;
    }

    // The counter must be copied as is
    if(out_test_6.data.heartbeat.counter != 7){
        printf("Brake heartbeat counter decoded is wrong\n");
        return 1;
    }

    printf("Brake heartbeat decode test: OK\n");

    // ============================================================
    // Test 6: parser decode, valid heartbeat (ENGINE_HB, BOOT state)
    // ============================================================

    // Raw frame: byte 0 = node_state (2 = BOOT), byte 1 = counter (255, the max before wrap)
    uint8_t engine_hb_test[2] = {0x02, 0xFF};
    parsed_frame_t out_test_7 = {0};

    // A valid heartbeat must be decoded successfully
    if(parser_decode(ENGINE_HB_ID, ENGINE_HB_DLC, engine_hb_test, &out_test_7) == false){
        printf("Decode engine heartbeat failed\n");
        return 1;
    }

    // The parser must tag the frame with the right type
    if(out_test_7.type != FRAME_ENGINE_HB){
        printf("Engine heartbeat type decoded is wrong\n");
        return 1;
    }

    // The raw state byte must be converted to the right enum value
    if(out_test_7.data.heartbeat.node_state != NODE_STATE_BOOT){
        printf("Engine heartbeat node_state decoded is wrong\n");
        return 1;
    }

    // The counter must be copied as is, including the maximum value
    if(out_test_7.data.heartbeat.counter != 255){
        printf("Engine heartbeat counter decoded is wrong\n");
        return 1;
    }

    printf("Engine heartbeat decode test: OK\n");

    // ============================================================
    // Test 7: parser decode, valid heartbeat (DASH_HB, FAULT state)
    // ============================================================

    // Raw frame: byte 0 = node_state (0 = FAULT), byte 1 = counter (0, after the wrap)
    uint8_t dash_hb_test[2] = {0x00, 0x00};
    parsed_frame_t out_test_8 = {0};

    // Fill the type with a wrong value so a decoder that writes nothing cannot pass
    out_test_8.type = FRAME_UNKNOWN;

    // A valid heartbeat must be decoded successfully, even in FAULT state
    if(parser_decode(DASH_HB_ID, DASH_HB_DLC, dash_hb_test, &out_test_8) == false){
        printf("Decode dashboard heartbeat failed\n");
        return 1;
    }

    // The parser must tag the frame with the right type
    if(out_test_8.type != FRAME_DASH_HB){
        printf("Dashboard heartbeat type decoded is wrong\n");
        return 1;
    }

    // The raw state byte must be converted to the right enum value
    if(out_test_8.data.heartbeat.node_state != NODE_STATE_FAULT){
        printf("Dashboard heartbeat node_state decoded is wrong\n");
        return 1;
    }

    // The counter must be copied as is
    if(out_test_8.data.heartbeat.counter != 0){
        printf("Dashboard heartbeat counter decoded is wrong\n");
        return 1;
    }

    printf("Dashboard heartbeat decode test: OK\n");

    // ============================================================
    // Test 8: parser decode, invalid heartbeat node_state (all or nothing)
    // ============================================================

    // ID and DLC are correct, but byte 0 = 0x05 is not a valid node_state (0, 1 or 2)
    uint8_t brake_hb_bad_state[2] = {0x05, 0x07};
    parsed_frame_t out_test_9 = {0};

    // Fill the output with known values to prove it is not touched on failure
    out_test_9.type = FRAME_UNKNOWN;
    out_test_9.data.heartbeat.node_state = NODE_STATE_OK;
    out_test_9.data.heartbeat.counter = 99;

    // The frame must be rejected: the raw byte is checked before the enum conversion
    if(parser_decode(BRAKE_HB_ID, BRAKE_HB_DLC, brake_hb_bad_state, &out_test_9) == true){
        printf("Invalid node_state accepted\n");
        return 1;
    }

    // The output must be unchanged
    if(out_test_9.type != FRAME_UNKNOWN){
        printf("Output type modified on failure\n");
        return 1;
    }
    if(out_test_9.data.heartbeat.node_state != NODE_STATE_OK){
        printf("Output node_state modified on failure\n");
        return 1;
    }
    if(out_test_9.data.heartbeat.counter != 99){
        printf("Output counter modified on failure\n");
        return 1;
    }

    printf("Invalid heartbeat decode test: OK\n");

    // ============================================================
    // Test 9: parser decode, brake data limits and raw byte validation
    // ============================================================

    // Case 1: brake_pressed = 2 is not a valid value (only 0 or 1): must be rejected
    uint8_t brake_bad_pressed[2] = {2, 50};
    parsed_frame_t out_test_10 = {0};

    // Fill the output with known values to prove it is not touched on failure
    out_test_10.type = FRAME_UNKNOWN;
    out_test_10.data.brake.brake_pressed = false;
    out_test_10.data.brake.pedal_position = 42;

    if(parser_decode(BRAKE_DATA_ID, BRAKE_DATA_DLC, brake_bad_pressed, &out_test_10) == true){
        printf("Invalid brake_pressed accepted\n");
        return 1;
    }
    if(out_test_10.type != FRAME_UNKNOWN){
        printf("Output type modified on failure (brake_pressed)\n");
        return 1;
    }
    if(out_test_10.data.brake.brake_pressed != false){
        printf("Output brake_pressed modified on failure\n");
        return 1;
    }
    if(out_test_10.data.brake.pedal_position != 42){
        printf("Output pedal_position modified on failure (brake_pressed case)\n");
        return 1;
    }

    // Case 2 : pedal_position = 100 is the upper limit: must be accepted
    uint8_t brake_max_pedal[2] = {1, 100};
    parsed_frame_t out_test_11 = {0};

    if(parser_decode(BRAKE_DATA_ID, BRAKE_DATA_DLC, brake_max_pedal, &out_test_11) == false){
        printf("Pedal position 100 rejected\n");
        return 1;
    }
    if(out_test_11.type != FRAME_BRAKE_DATA){
        printf("Brake frame type decoded is wrong (limit case)\n");
        return 1;
    }
    if(out_test_11.data.brake.brake_pressed != true){
        printf("brake_pressed decoded is wrong (limit case)\n");
        return 1;
    }
    if(out_test_11.data.brake.pedal_position != 100){
        printf("pedal_position decoded is wrong (limit case)\n");
        return 1;
    }

    // Case 3: pedal_position = 101 is the first invalid value: must be rejected
    uint8_t brake_over_pedal[2] = {1, 101};
    parsed_frame_t out_test_12 = {0};

    out_test_12.type = FRAME_UNKNOWN;
    out_test_12.data.brake.brake_pressed = false;
    out_test_12.data.brake.pedal_position = 42;

    if(parser_decode(BRAKE_DATA_ID, BRAKE_DATA_DLC, brake_over_pedal, &out_test_12) == true){
        printf("Pedal position 101 accepted\n");
        return 1;
    }
    if(out_test_12.type != FRAME_UNKNOWN){
        printf("Output type modified on failure (pedal 101)\n");
        return 1;
    }
    if(out_test_12.data.brake.brake_pressed != false){
        printf("Output brake_pressed modified on failure (pedal 101)\n");
        return 1;
    }
    if(out_test_12.data.brake.pedal_position != 42){
        printf("Output pedal_position modified on failure (pedal 101)\n");
        return 1;
    }

    printf("Brake limits decode test: OK\n");

    return 0;
}