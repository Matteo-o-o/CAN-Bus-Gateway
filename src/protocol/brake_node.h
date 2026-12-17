#ifndef BRAKE_NODE_H
#define BRAKE_NODE_H

#include <stdint.h>
#include <stdbool.h>
#include "brake.h"
#include "heartbeat.h"

#define BRAKE_DATA_PERIOD_MS 10
#define BRAKE_HB_PERIOD_MS   1000

// Send callback: ctx is opaque, given by the caller and passed back as is
typedef bool (*brake_node_send_fn_t)(uint32_t id, uint8_t dlc, const uint8_t *data, void *ctx);

typedef struct {
    uint32_t last_data_tx_ms;
    uint32_t last_hb_tx_ms;
    uint8_t counter;
    node_state_t node_state;
    brake_data_t brake_data;
} brake_node_t;

bool brake_node_init(brake_node_t *brake_node, uint32_t now);
bool brake_node_step(brake_node_t *brake_node, uint32_t now, brake_node_send_fn_t callback, void *ctx);

#endif