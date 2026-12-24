#ifndef DASHBOARD_NODE_H
#define DASHBOARD_NODE_H

#include <stdint.h>
#include <stdbool.h>
#include "heartbeat.h"
#include "engine.h"

#define DASH_HB_PERIOD_MS 1000
#define DASH_OVERHEAT_TEMP_C 110 

// Send callback: ctx is opaque, given by the caller and passed back as is
typedef bool (*dashboard_node_send_fn_t)(uint32_t id, uint8_t dlc, const uint8_t *data, void *ctx);

typedef struct {
    uint32_t last_hb_tx_ms;            // Date of the last heartbeat sent
    uint8_t counter;                   // Heartbeat counter, wraps from 255 to 0
    node_state_t node_state;           // State sent in the heartbeat
    neighbor_table_t neighbors;        // Monitors the engine and brake heartbeats
    engine_data_t last_engine_data;    // Last engine frame received
    bool engine_data_valid;            // True once a first engine frame was received
    bool overheat;                     // True while the coolant temperature is above the threshold
} dashboard_node_t;

// Initialize the node and reset the node and register the neighbors to monitor, Returns false if node is NULL.
bool dashboard_node_init(dashboard_node_t *dashboard_node, uint32_t now);

// Send the heartbeat when its period has elapsed (no data frame on the dashboard).
// Returns false if node or send is NULL, or if the encoding or the send fails.
bool dashboard_node_step(dashboard_node_t *dashboard_node, uint32_t now, dashboard_node_send_fn_t callback, void *ctx);

// Feed one received frame to the neighbor monitors (via the rx dispatcher).
// Returns false if the frame is invalid or a pointer is NULL.
bool dashboard_node_on_frame(dashboard_node_t *dashboard_node, uint32_t id, uint8_t dlc, const uint8_t *data, uint32_t now);

#endif