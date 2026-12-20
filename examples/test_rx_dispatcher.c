#include "rx_dispatcher.h"
#include "parser.h"
#include <stdio.h>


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
        printf("Valid heartbeat rejected\n");
        return 1;
    }

    // The monitor of the engine slot must hold the decoded values
    if(table.neighbors[0].monitor.last_counter != 15){
        printf("Counter not updated\n");
        return 1;
    }
    if(table.neighbors[0].monitor.last_state != NODE_STATE_OK){
        printf("State not updated\n");
        return 1;
    }
    if(table.neighbors[0].monitor.last_rx_ms != 100){
        printf("Reception time not updated\n");
        return 1;
    }
    if(heartbeat_table_get_state(&table, ENGINE_HB_ID, 100) != NEIGHBOR_ALIVE){
        printf("Expected alive after heartbeat\n");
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
        printf("Heartbeat of an unlistened node reported as an error\n");
        return 1;
    }

    // Valid data frame: accepted, nothing written (3000 rpm, 90 degC)
    uint8_t engine_data[3] = {0xB8, 0x0B, 130};
    if(rx_dispatcher_process_frame(&table_2, ENGINE_DATA_ID, ENGINE_DATA_DLC, engine_data, 200,NULL,NULL) == false){
        printf("Valid data frame reported as an error\n");
        return 1;
    }

    // The engine monitor must still be in its initial state
    if(table_2.neighbors[0].monitor.last_rx_ms != 0){
        printf("Table modified by a frame that is not for it\n");
        return 1;
    }
    if(table_2.neighbors[0].monitor.alive == true){
        printf("Neighbor alive without any heartbeat\n");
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
        printf("NULL table accepted\n");
        return 1;
    }
    // NULL data
    if(rx_dispatcher_process_frame(&table_c, ENGINE_HB_ID, ENGINE_HB_DLC, NULL, 100,NULL,NULL) == true){
        printf("NULL data accepted\n");
        return 1;
    }
    // Unknown ID
    if(rx_dispatcher_process_frame(&table_c, 0x7FF, ENGINE_HB_DLC, engine_hb, 100,NULL,NULL) == true){
        printf("Unknown ID accepted\n");
        return 1;
    }
    // DLC too large for this ID
    if(rx_dispatcher_process_frame(&table_c, ENGINE_HB_ID, ENGINE_HB_DLC + 1, engine_hb, 100,NULL,NULL) == true){
        printf("Wrong DLC accepted\n");
        return 1;
    }
    // Invalid node_state (5): rejected by the decoder before any update
    uint8_t bad_state[2] = {0x05, 0x0F};
    if(rx_dispatcher_process_frame(&table_c, ENGINE_HB_ID, ENGINE_HB_DLC, bad_state, 100,NULL,NULL) == true){
        printf("Invalid node_state accepted\n");
        return 1;
    }

    // None of these calls may have touched the table
    if(table_c.neighbors[0].monitor.last_rx_ms != 0){
        printf("Table modified by an invalid call\n");
        return 1;
    }
    if(table_c.neighbors[0].monitor.alive == true){
        printf("Neighbor alive after invalid calls\n");
        return 1;
    }
    printf("Invalid input test: OK\n");

    return 0;
}