#include "heartbeat.h"
#include <stdio.h>
#include <stdint.h>

int main(void){


    // ENCODE 
    heartbeat_data_t heartbeat_data_test = {.node_state = NODE_STATE_OK,.counter=255};
    
    uint8_t frame[2];

    if(!heartbeat_encode(&heartbeat_data_test,frame)){
        printf("Heartbeat encode fail\n");
        return 1;
    }

    printf("Node state : %02X\n",frame[0]);
    printf("Counter : %u\n",frame[1]);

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


    // Monitor test with simulated time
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

    // Stuck node test: is_stuck must be called before update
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
    printf("Stuck test: OK\n");
        


    return 0;
}