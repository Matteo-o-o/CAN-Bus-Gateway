#ifndef DASHBOARD_NODE_H
#define DASHBOARD_NODE_H

#include <stdint.h>
#include <stdbool.h>
#include "heartbeat.h"

#define DASH_HB_PERIOD_MS 1000U

// Send callback: ctx is opaque, given by the caller and passed back as is
typedef bool (*dashboard_node_send_fn_t)(uint32_t id, uint8_t dlc, const uint8_t *data, void *ctx);

typedef struct {
    uint32_t last_hb_tx_ms;     
    uint8_t counter;            
    node_state_t node_state;    
    neighbor_table_t neighbors; 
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