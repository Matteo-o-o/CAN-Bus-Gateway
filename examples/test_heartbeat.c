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
        


    return 0;
}