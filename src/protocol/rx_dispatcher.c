#include "rx_dispatcher.h"
#include "parser.h"
#include <stddef.h>

bool rx_dispatcher_process_frame(neighbor_table_t *neighbor_table,uint32_t id, uint8_t dlc ,const uint8_t *data, uint32_t now,rx_data_fn_t data_callback,void *ctx){
    parsed_frame_t parsed_frame = {0};

    if(neighbor_table == NULL || data == NULL){
        return false;
    }

    if(parser_decode(id,dlc,data,&parsed_frame) == false){
        return false;
    }

    switch (parsed_frame.type)
    {
    case FRAME_BRAKE_DATA:
    case FRAME_ENGINE_DATA:
        if(data_callback != NULL){
            data_callback(&parsed_frame,ctx);
        }
        return true;
    case FRAME_BRAKE_HB:
    case FRAME_DASH_HB:
    case FRAME_ENGINE_HB:
        heartbeat_table_update(neighbor_table,id,&parsed_frame.data.heartbeat,now);
        return true;
    default:
        return true;
        
    }
}