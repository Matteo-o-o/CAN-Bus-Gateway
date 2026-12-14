#include "engine_node.h"
#include <stddef.h>
#include "parser.h"

bool engine_node_init(engine_node_t *engine_node,uint32_t now){
    if(engine_node == NULL){
        return false;
    }
    engine_node->counter = 0;
    engine_node->engine_data.coolant_temp = 0;
    engine_node->engine_data.engine_speed = 0;
    engine_node->last_data_tx_ms = now;
    engine_node->last_hb_tx_ms = now;
    engine_node->node_state = NODE_STATE_BOOT;

    return true;
}


bool engine_node_step(engine_node_t *engine_node, uint32_t now, engine_node_send_fn_t callback, void *ctx){
    if(engine_node == NULL || callback == NULL){
        return false;
    }

    bool result = true;

    if((now - engine_node->last_data_tx_ms) >= ENGINE_DATA_PERIOD_MS){
        engine_node->last_data_tx_ms = now;

        uint8_t frame[3];
        if(engine_encode(&engine_node->engine_data, frame) == false){
            result = false;
        }
        else if(callback(ENGINE_DATA_ID, ENGINE_DATA_DLC, frame, ctx) == false){
            result = false;
        }

    }

    if((now - engine_node->last_hb_tx_ms) >= ENGINE_HB_PERIOD_MS){
        engine_node->last_hb_tx_ms = now;

        uint8_t frame_hb[2];
        heartbeat_data_t heartbeate_engine = {.counter = engine_node->counter,.node_state = engine_node->node_state};
        engine_node->counter++;
        if(heartbeat_encode(&heartbeate_engine,frame_hb) == false){
            result = false;
        }
        else if((callback(ENGINE_HB_ID, ENGINE_HB_DLC, frame_hb, ctx) == false)){
            result = false;
        }
    }

    return result;
}

