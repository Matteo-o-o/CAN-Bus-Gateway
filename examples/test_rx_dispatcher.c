#include "rx_dispatcher.h"
#include "parser.h"
#include <stdio.h>

typedef struct{
    uint32_t call_count;
    frame_type_t last_type;
}data_spy_t;

// Callback that only records that it was called, and with which frame type
static void spy_callback(const parsed_frame_t *parsed_frame, void *ctx){
    if(parsed_frame == NULL || ctx == NULL){
        return;
    }

    data_spy_t *spy = (data_spy_t *)ctx;

    spy->call_count++;
    spy->last_type = parsed_frame->type;
}


int main(void){

    // ============================================================
    // Test 1: valid heartbeat updates the matching neighbor
    // ============================================================

    neighbor_table_t table;
    heartbeat_table_init(&table);
    heartbeat_table_add_neighbor(&table, ENGINE_HB_ID, 0);

    // Raw frame: node_state = 1 (OK), counter = 15
    uint8_t engine_hb[2] = {0x01, 0x0F};

    // A valid heartbeat must be processed successfully
    if(rx_dispatcher_process_frame(&table, ENGINE_HB_ID, ENGINE_HB_DLC, engine_hb, 100,NULL,NULL) == false){
        printf("Test 1 : Valid heartbeat rejected\n");
        return 1;
    }

    // The monitor of the engine slot must hold the decoded values
    if(table.neighbors[0].monitor.last_counter != 15){
        printf("Test 1 : Counter not updated\n");
        return 1;
    }
    if(table.neighbors[0].monitor.last_state != NODE_STATE_OK){
        printf("Test 1 : State not updated\n");
        return 1;
    }
    if(table.neighbors[0].monitor.last_rx_ms != 100){
        printf("Test 1 : Reception time not updated\n");
        return 1;
    }
    if(heartbeat_table_get_state(&table, ENGINE_HB_ID, 100) != NEIGHBOR_ALIVE){
        printf("Test 1 : Expected alive after heartbeat\n");
        return 1;
    }
    printf("Valid heartbeat test: OK\n");

    // ============================================================
    // Test 2: valid frames that must not change the table
    // ============================================================

    neighbor_table_t table_2;
    heartbeat_table_init(&table_2);
    heartbeat_table_add_neighbor(&table_2, ENGINE_HB_ID, 0);

    // Valid heartbeat from a node that is not in the table: accepted, nothing written
    uint8_t dash_hb[2] = {0x01, 0x03};
    if(rx_dispatcher_process_frame(&table_2, DASH_HB_ID, DASH_HB_DLC, dash_hb, 200,NULL,NULL) == false){
        printf("Test 2 : Heartbeat of an unlistened node reported as an error\n");
        return 1;
    }

    // Valid data frame: accepted, nothing written (3000 rpm, 90 degC)
    uint8_t engine_data[3] = {0xB8, 0x0B, 130};
    if(rx_dispatcher_process_frame(&table_2, ENGINE_DATA_ID, ENGINE_DATA_DLC, engine_data, 200,NULL,NULL) == false){
        printf("Test 2 : Valid data frame reported as an error\n");
        return 1;
    }

    // The engine monitor must still be in its initial state
    if(table_2.neighbors[0].monitor.last_rx_ms != 0){
        printf("Test 2 : Table modified by a frame that is not for it\n");
        return 1;
    }
    if(table_2.neighbors[0].monitor.alive == true){
        printf("Test 2 : Neighbor alive without any heartbeat\n");
        return 1;
    }
    printf("Ignored frames test: OK\n");

    // ============================================================
    // Test 3: invalid input, rejected and table untouched
    // ============================================================

    neighbor_table_t table_c;
    heartbeat_table_init(&table_c);
    heartbeat_table_add_neighbor(&table_c, ENGINE_HB_ID, 0);

    // NULL table
    if(rx_dispatcher_process_frame(NULL, ENGINE_HB_ID, ENGINE_HB_DLC, engine_hb, 100,NULL,NULL) == true){
        printf("Test 3 : NULL table accepted\n");
        return 1;
    }
    // NULL data
    if(rx_dispatcher_process_frame(&table_c, ENGINE_HB_ID, ENGINE_HB_DLC, NULL, 100,NULL,NULL) == true){
        printf("Test 3 : NULL data accepted\n");
        return 1;
    }
    // Unknown ID
    if(rx_dispatcher_process_frame(&table_c, 0x7FF, ENGINE_HB_DLC, engine_hb, 100,NULL,NULL) == true){
        printf("Test 3 : Unknown ID accepted\n");
        return 1;
    }
    // DLC too large for this ID
    if(rx_dispatcher_process_frame(&table_c, ENGINE_HB_ID, ENGINE_HB_DLC + 1, engine_hb, 100,NULL,NULL) == true){
        printf("Test 3 : Wrong DLC accepted\n");
        return 1;
    }
    // Invalid node_state (5): rejected by the decoder before any update
    uint8_t bad_state[2] = {0x05, 0x0F};
    if(rx_dispatcher_process_frame(&table_c, ENGINE_HB_ID, ENGINE_HB_DLC, bad_state, 100,NULL,NULL) == true){
        printf("Test 3 : Invalid node_state accepted\n");
        return 1;
    }

    // None of these calls may have touched the table
    if(table_c.neighbors[0].monitor.last_rx_ms != 0){
        printf("Test 3 : Table modified by an invalid call\n");
        return 1;
    }
    if(table_c.neighbors[0].monitor.alive == true){
        printf("Test 3 : Neighbor alive after invalid calls\n");
        return 1;
    }
    printf("Invalid input test: OK\n");


    // ============================================================
    // Test 4: data frame calls the callback with the decoded frame
    // ============================================================

    neighbor_table_t table_4;
    data_spy_t spy_4 = {0};
    heartbeat_table_init(&table_4);

    if(rx_dispatcher_process_frame(&table_4, ENGINE_DATA_ID, ENGINE_DATA_DLC, engine_data, 300, spy_callback, &spy_4) == false){
        printf("Test 4: Data frame rejected\n");
        return 1;
    }
    if(spy_4.call_count != 1){
        printf("Test 4: Callback not called once for a data frame\n");
        return 1;
    }
    if(spy_4.last_type != FRAME_ENGINE_DATA){
        printf("Test 4: Callback received the wrong frame type\n");
        return 1;
    }
    printf("Data callback called test: OK\n");

    // ============================================================
    // Test 5: heartbeat must not call the data callback
    // ============================================================

    neighbor_table_t table_5;
    data_spy_t spy_5 = {0};
    heartbeat_table_init(&table_5);
    heartbeat_table_add_neighbor(&table_5, ENGINE_HB_ID, 0);

    if(rx_dispatcher_process_frame(&table_5, ENGINE_HB_ID, ENGINE_HB_DLC, engine_hb, 100, spy_callback, &spy_5) == false){
        printf("Test 5: Heartbeat rejected with a callback\n");
        return 1;
    }
    if(spy_5.call_count != 0){
        printf("Test 5: Callback called for a heartbeat\n");
        return 1;
    }
    printf("Heartbeat does not call callback test: OK\n");

    // ============================================================
    // Test 6: invalid frame is rejected and callback not called
    // ============================================================

    neighbor_table_t table_6;
    data_spy_t spy_6 = {0};
    heartbeat_table_init(&table_6);

    if(rx_dispatcher_process_frame(&table_6, 0x7FF, ENGINE_DATA_DLC, engine_data, 100, spy_callback, &spy_6) == true){
        printf("Test 6: Unknown ID accepted with a callback\n");
        return 1;
    }
    if(spy_6.call_count != 0){
        printf("Test 6: Callback called for an invalid frame\n");
        return 1;
    }
    printf("Invalid frame does not call callback test: OK\n");

    // ============================================================
    // Test 7: NULL callback with a data frame must still return true
    // ============================================================

    neighbor_table_t table_7;
    heartbeat_table_init(&table_7);

    if(rx_dispatcher_process_frame(&table_7, ENGINE_DATA_ID, ENGINE_DATA_DLC, engine_data, 100, NULL, NULL) == false){
        printf("Test 7: Data frame with a NULL callback rejected\n");
        return 1;
    }
    printf("NULL callback test: OK\n");

    return 0;
}