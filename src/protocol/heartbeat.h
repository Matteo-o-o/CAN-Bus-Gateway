#ifndef HEARTBEAT_H
#define HEARTBEAT_H

#include <stdint.h>
#include <stdbool.h>

#define HEARTBEAT_TIMEOUT_MS 3000

typedef enum{
    NODE_STATE_FAULT = 0,
    NODE_STATE_OK = 1,
    NODE_STATE_BOOT = 2
}node_state_t;

typedef struct{
    node_state_t node_state;
    uint8_t counter;
}heartbeat_data_t;

typedef struct{
    uint32_t last_rx_ms;
    node_state_t last_state;
    uint8_t last_counter;
    bool alive;
    bool stuck;
}heartbeat_monitor_t;

typedef enum{
    NEIGHBOR_LOST= 0,
    NEIGHBOR_ALIVE=1,
    NEIGHBOR_STUCK=2
}neighbor_state_t;

// Encode heartbeat data into 2 bytes (byte 0: node_state, byte 1: counter)
bool heartbeat_encode(const heartbeat_data_t *in, uint8_t out[2]);

// Decode 2 bytes into heartbeat data
bool heartbeat_decode(const uint8_t in[2], heartbeat_data_t *out);

// Initialize the heartbeat monitor 
bool heartbeat_monitor_init(heartbeat_monitor_t *monitor,uint32_t now);

// Update the heartbeat monitor
bool heartbeat_monitor_update(heartbeat_monitor_t *monitor,const heartbeat_data_t *data,uint32_t now);

// Check if the neighbor is still alive
bool heartbeat_monitor_check(heartbeat_monitor_t *monitor,uint32_t now);

// Check is the heartbeat is stuck
bool heartbeat_monitor_is_stuck(const heartbeat_monitor_t *monitor,uint8_t counter);

// Get a state of a neighbor 
neighbor_state_t heartbeat_monitor_get_state(heartbeat_monitor_t *monitor,uint32_t now);


#endif // HEARTBEAT_H