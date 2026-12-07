#ifndef HEARTBEAT_H
#define HEARTBEAT_H

#include <stdint.h>
#include <stdbool.h>

typedef enum{
    NODE_STATE_FAULT = 0,
    NODE_STATE_OK = 1,
    NODE_STATE_BOOT = 2,
}node_state_t;

typedef struct{
    node_state_t node_state;
    uint8_t counter;
}heartbeat_data_t;

// Encode heartbeat data into 2 bytes (byte 0: node_state, byte 1: counter)
bool heartbeat_encode(const heartbeat_data_t *in, uint8_t out[2]);

// Decode 2 bytes into heartbeat data
bool heartbeat_decode(const uint8_t in[2], heartbeat_data_t *out);


#endif // HEARTBEAT