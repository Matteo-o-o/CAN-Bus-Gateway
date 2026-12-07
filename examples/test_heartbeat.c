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
        


    return 0;
}