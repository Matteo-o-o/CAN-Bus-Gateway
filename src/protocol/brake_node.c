#include "brake_node.h"
#include "parser.h"
#include <stddef.h>

bool brake_node_init(brake_node_t *brake_node, uint32_t now){
    if(brake_node == NULL){
        return false;
    }

    brake_node->counter = 0;
    brake_node->last_data_tx_ms = now;
    brake_node->last_hb_tx_ms = now;
    brake_node->brake_data.brake_pressed = false;
    brake_node->brake_data.pedal_position = 0;
    brake_node->node_state = NODE_STATE_BOOT;

    return true;
}

bool brake_node_step(brake_node_t *brake_node, uint32_t now, brake_node_send_fn_t callback, void *ctx){
    if(brake_node == NULL || callback == NULL){
        return false;
    }

    bool result = true;
    if(now - brake_node->last_data_tx_ms >= BRAKE_DATA_PERIOD_MS){
        brake_node->last_data_tx_ms = now;

        uint8_t frame[2];
        if(brake_encode(&brake_node->brake_data,frame) == false){
            result = false;
        }
        else if(callback(BRAKE_DATA_ID,BRAKE_DATA_DLC,frame,ctx) == false){
            result = false;
        }
    }

    if(now - brake_node->last_hb_tx_ms >= BRAKE_HB_PERIOD_MS){

        uint8_t frame_hb[2];
        heartbeat_data_t heartbeat_brake = {.counter = brake_node->counter,.node_state = brake_node->node_state};
        brake_node->counter ++;
        brake_node->last_hb_tx_ms = now;

        if(heartbeat_encode(&heartbeat_brake,frame_hb) == false){
            result = false;
        }
        else if(callback(BRAKE_HB_ID,BRAKE_HB_DLC,frame_hb,ctx) == false){
            result = false;
        }
    }

    return result;

}

