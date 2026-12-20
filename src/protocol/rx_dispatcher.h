#ifndef RX_DISPATCHER_H
#define RX_DISPATCHER_H

#include <stdint.h>
#include <stdbool.h>
#include "heartbeat.h"
#include "parser.h"


typedef void (*rx_data_fn_t)(const parsed_frame_t *parsed_frame,void *ctx);

// Decode a raw frame and, if it is a heartbeat, update the matching neighbor. Returns true if the frame was decoded, even when it is ignored on purpose
// Returns false if the frame is invalid or if a pointer is NULL
bool rx_dispatcher_process_frame(neighbor_table_t *neighbor_table,uint32_t id, uint8_t dlc ,const uint8_t *data, uint32_t now,rx_data_fn_t data_callback,void *ctx);

#endif // RX_DISPATCHER_H
