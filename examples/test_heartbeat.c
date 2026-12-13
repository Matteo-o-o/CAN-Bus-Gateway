#include "heartbeat.h"
#include <stdio.h>
#include <stdint.h>
#include "parser.h" // for ID


// Unit tests for the heartbeat module (simulated time, no CAN bus needed)
int main(void){

    // ============================================================
    // Test 1: encode / decode
    // ============================================================

    // ENCODE 
    heartbeat_data_t heartbeat_data_test = {.node_state = NODE_STATE_OK,.counter=255};
    
    uint8_t frame[2];

    if(!heartbeat_encode(&heartbeat_data_test,frame)){
        printf("Heartbeat encode fail\n");
        return 1;
    }

    printf("Encoded Node state : %02X\n",frame[0]);
    printf("Encoded Counter : %u\n",frame[1]);

    // DECODE

    heartbeat_data_t heartbeat_data_test_2 = {0};

    if (!heartbeat_decode(frame, &heartbeat_data_test_2)) {
        printf("Heartbeat decode fail\n");
        return 1;
    }
    printf("Decoded node_state : %d\n", heartbeat_data_test_2.node_state);
    printf("Decoded counter : %u\n", heartbeat_data_test_2.counter);

    // Invalid node_state (5) must be rejected
    uint8_t bad_frame[2] = {0x05, 0x00};
    if (heartbeat_decode(bad_frame, &heartbeat_data_test_2)) {
        printf("Invalid state accepted\n");
        return 1;
    }
    printf("Invalid state rejected: OK\n");


    // ============================================================
    // Test 2: monitor timeout
    // ============================================================

    heartbeat_monitor_t monitor;
    heartbeat_monitor_t silent;
    heartbeat_data_t rx = {.node_state = NODE_STATE_OK, .counter = 1};

    heartbeat_monitor_init(&monitor, 0);
    heartbeat_monitor_init(&silent, 0);
    heartbeat_monitor_update(&monitor, &rx, 100);

    // 2900 ms since last frame: still alive
    if (!heartbeat_monitor_check(&monitor, 3000)) {
        printf("Monitor lost too early\n");
        return 1;
    }
    // 3000 ms since last frame: timeout
    if (heartbeat_monitor_check(&monitor, 3100)) {
        printf("Timeout not detected\n");
        return 1;
    }
    // A neighbor that never sent anything is never alive
    if (heartbeat_monitor_check(&silent, 100)) {
        printf("Silent node reported alive\n");
        return 1;
    }
    printf("Monitor test: OK\n");

    // ============================================================
    // Test 3: stuck detection (is_stuck must be called before update)
    // ============================================================

    heartbeat_monitor_t stuck_monitor;
    heartbeat_data_t hb = {.node_state = NODE_STATE_OK, .counter = 5};

    heartbeat_monitor_init(&stuck_monitor, 0);

    // First frame: nothing to compare with
    if (heartbeat_monitor_is_stuck(&stuck_monitor, hb.counter)) {
        printf("First frame reported stuck\n");
        return 1;
    }
    heartbeat_monitor_update(&stuck_monitor, &hb, 1000);

    // Same counter again: stuck
    if (!heartbeat_monitor_is_stuck(&stuck_monitor, hb.counter)) {
        printf("Frozen counter not detected\n");
        return 1;
    }
    heartbeat_monitor_update(&stuck_monitor, &hb, 2000);

    // Counter moves again: not stuck
    hb.counter = 6;
    if (heartbeat_monitor_is_stuck(&stuck_monitor, hb.counter)) {
        printf("Moving counter reported stuck\n");
        return 1;
    }

    heartbeat_monitor_update(&stuck_monitor, &hb, 3000);

    // Flag must be cleared
    if (stuck_monitor.stuck == true) {
        printf("Stuck flag not cleared\n");
        return 1;
    }
    printf("Stuck test: OK\n");

    // ============================================================
    // Test 4: neighbor state
    // ============================================================

    heartbeat_monitor_t neighbor;
    heartbeat_data_t nb = {.node_state = NODE_STATE_OK, .counter = 1};

    heartbeat_monitor_init(&neighbor, 0);

    // No frame yet: lost
    if (heartbeat_monitor_get_state(&neighbor, 100) != NEIGHBOR_LOST) {
        printf("Expected lost before first frame\n");
        return 1;
    }

    // First frame: alive
    heartbeat_monitor_update(&neighbor, &nb, 1000);
    if (heartbeat_monitor_get_state(&neighbor, 1100) != NEIGHBOR_ALIVE) {
        printf("Expected alive\n");
        return 1;
    }

    // Same counter again: stuck
    heartbeat_monitor_update(&neighbor, &nb, 2000);
    if (heartbeat_monitor_get_state(&neighbor, 2100) != NEIGHBOR_STUCK) {
        printf("Expected stuck\n");
        return 1;
    }

    // 5000 ms of silence: lost wins over stuck
    if (heartbeat_monitor_get_state(&neighbor, 7000) != NEIGHBOR_LOST) {
        printf("Expected lost after silence\n");
        return 1;
    }

    // Restart with the same counter: alive, not stuck
    heartbeat_monitor_update(&neighbor, &nb, 8000);
    if (heartbeat_monitor_get_state(&neighbor, 8100) != NEIGHBOR_ALIVE) {
        printf("Expected alive after restart\n");
        return 1;
    }
    printf("Neighbor state test: OK\n");

    // ============================================================
    // Test 5: neighbor table
    // ============================================================

    neighbor_table_t table;

    // A fresh table is empty
    heartbeat_table_init(&table);
    if(table.count != 0){
        printf("Table not empty after init\n");
        return 1;
    }

    // First neighbor: added
    if(heartbeat_table_add_neighbor(&table, BRAKE_HB_ID, 0) == false){
        printf("Brake heartbeat not added\n");
        return 1;
    }
    if(table.count != 1){
        printf("Count should be 1 after first add\n");
        return 1;
    }

    // Same neighbor again: returns true, count unchanged
    if(heartbeat_table_add_neighbor(&table, BRAKE_HB_ID, 0) == false){
        printf("Duplicate add should return true\n");
        return 1;
    }
    if(table.count != 1){
        printf("Duplicate add changed count\n");
        return 1;
    }

    // Fill the table with the two other heartbeats
    if(heartbeat_table_add_neighbor(&table, ENGINE_HB_ID, 0) == false){
        printf("Engine heartbeat not added\n");
        return 1;
    }
    if(heartbeat_table_add_neighbor(&table, DASH_HB_ID, 0) == false){
        printf("Dashboard heartbeat not added\n");
        return 1;
    }
    if(table.count != HEARTBEAT_NEIGHBORS_MAX){
        printf("Table should be full\n");
        return 1;
    }

    // Table full: a new ID must be rejected, count unchanged
    if(heartbeat_table_add_neighbor(&table, 0x7FF, 0) == true){
        printf("New ID accepted in a full table\n");
        return 1;
    }
    if(table.count != HEARTBEAT_NEIGHBORS_MAX){
        printf("Rejected add changed count\n");
        return 1;
    }

    printf("Neighbor table test: OK\n");
    
    // ============================================================
    // Test 6: neighbor table update
    // ============================================================

    neighbor_table_t table_2;
    heartbeat_data_t frame_2 = {.node_state = NODE_STATE_OK, .counter = 5};

    heartbeat_table_init(&table_2);
    heartbeat_table_add_neighbor(&table_2, BRAKE_HB_ID, 0);
    heartbeat_table_add_neighbor(&table_2, ENGINE_HB_ID, 0);

    // Known neighbor: the update must succeed
    if(heartbeat_table_update(&table_2, BRAKE_HB_ID, &frame_2, 100) == false){
        printf("Update of a known neighbor failed\n");
        return 1;
    }
    // The monitor of the brake slot must hold the new values
    if(table_2.neighbors[0].monitor.last_counter != 5){
        printf("Counter not updated\n");
        return 1;
    }
    if(table_2.neighbors[0].monitor.last_state != NODE_STATE_OK){
        printf("State not updated\n");
        return 1;
    }
    if(table_2.neighbors[0].monitor.last_rx_ms != 100){
        printf("Reception time not updated\n");
        return 1;
    }
    if(table_2.neighbors[0].monitor.alive == false){
        printf("Neighbor not alive after update\n");
        return 1;
    }

    // Unknown ID: rejected, existing monitors untouched
    if(heartbeat_table_update(&table_2, 0x7FF, &frame_2, 200) == true){
        printf("Unknown ID accepted\n");
        return 1;
    }
    if(table_2.neighbors[1].monitor.alive == true){
        printf("Engine monitor changed by an unknown ID\n");
        return 1;
    }
    if(table_2.neighbors[1].monitor.last_rx_ms != 0){
        printf("Engine reception time changed by an unknown ID\n");
        return 1;
    }
    if(table_2.neighbors[0].monitor.last_rx_ms != 100){
        printf("Brake reception time changed by an unknown ID\n");
        return 1;
    }

    // NULL pointers: rejected
    if(heartbeat_table_update(NULL, BRAKE_HB_ID, &frame_2, 300) == true){
        printf("NULL table accepted\n");
        return 1;
    }
    if(heartbeat_table_update(&table_2, BRAKE_HB_ID, NULL, 300) == true){
        printf("NULL data accepted\n");
        return 1;
    }
    if(table_2.neighbors[0].monitor.last_rx_ms != 100){
        printf("Brake monitor changed by a NULL call\n");
        return 1;
    }

    printf("Neighbor table update test: OK\n");

    // ============================================================
    // Test 7: neighbor table get_state
    // ============================================================

    neighbor_table_t table_3;
    heartbeat_data_t frame_3 = {.node_state = NODE_STATE_OK, .counter = 1};

    heartbeat_table_init(&table_3);
    if(heartbeat_table_add_neighbor(&table_3, ENGINE_HB_ID, 0) == false){
        printf("Engine heartbeat not added\n");
        return 1;
    }

    // Known neighbor, no frame received yet: lost
    if(heartbeat_table_get_state(&table_3, ENGINE_HB_ID, 100) != NEIGHBOR_LOST){
        printf("Expected lost before first frame\n");
        return 1;
    }

    // Frame received at t=100: alive
    if(heartbeat_table_update(&table_3, ENGINE_HB_ID, &frame_3, 100) == false){
        printf("Update of engine heartbeat failed\n");
        return 1;
    }
    if(heartbeat_table_get_state(&table_3, ENGINE_HB_ID, 100) != NEIGHBOR_ALIVE){
        printf("Expected alive after update\n");
        return 1;
    }

    // More than 3000 ms of silence: lost (get_state calls check)
    if(heartbeat_table_get_state(&table_3, ENGINE_HB_ID, 10000) != NEIGHBOR_LOST){
        printf("Expected lost after timeout\n");
        return 1;
    }

    // Unknown ID: lost
    if(heartbeat_table_get_state(&table_3, 0x7FF, 100) != NEIGHBOR_LOST){
        printf("Expected lost for an unknown ID\n");
        return 1;
    }

    // NULL table: lost
    if(heartbeat_table_get_state(NULL, ENGINE_HB_ID, 100) != NEIGHBOR_LOST){
        printf("Expected lost for a NULL table\n");
        return 1;
    }

    printf("Neighbor table get_state test: OK\n");
        

    return 0;
}