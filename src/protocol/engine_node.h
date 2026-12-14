#ifndef ENGINE_NODE_H
#define ENGINE_NODE_H

#include <stdint.h>
#include <stdbool.h>
#include "heartbeat.h"
#include "engine.h"

#define ENGINE_DATA_PERIOD_MS 100
#define ENGINE_HB_PERIOD_MS 1000




typedef struct{
    uint32_t last_data_tx_ms;
    uint32_t last_hb_tx_ms;
    uint8_t counter;
    node_state_t node_state;
    engine_data_t engine_data;
}engine_node_t;

// Initialize engine node , return false if the pointer is NULL
bool engine_node_init(engine_node_t *engine_node,uint32_t now);

// Callback used to send one CAN frame. Returns true if the frame was sent, ctx is an opaque pointer given by the caller and passed back unchanged
typedef bool(*engine_node_send_fn_t)(uint32_t id,uint8_t dlc,const uint8_t *data,void *ctx);

// Advance the engine node: send ENGINE_DATA every 100 ms and ENGINE_HB every 1000 ms, Returns false if a pointer is NULL or if a send fails, true otherwise
bool engine_node_step(engine_node_t *engine_node,uint32_t now,engine_node_send_fn_t callback,void *ctx);

#endif // ENGINE_NODE_H