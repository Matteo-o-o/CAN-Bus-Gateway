#include "dashboard_node.h"
#include "rx_dispatcher.h"
#include "parser.h"
#include <stddef.h>

bool dashboard_node_init(dashboard_node_t *dashboard_node, uint32_t now){
    if(dashboard_node == NULL){
        return false;
    }

    dashboard_node->counter = 0;
    dashboard_node->last_hb_tx_ms = now;
    dashboard_node->node_state = NODE_STATE_BOOT;
    dashboard_node->engine_data_valid = false;
    dashboard_node->overheat = false;
    dashboard_node->last_engine_data = (engine_data_t){0};

    heartbeat_table_init(&dashboard_node->neighbors);

    if(heartbeat_table_add_neighbor(&dashboard_node->neighbors,ENGINE_HB_ID,now) == false){
        return false;
    }
    if(heartbeat_table_add_neighbor(&dashboard_node->neighbors,BRAKE_HB_ID,now) == false){
        return false;
    }
    return true;
}

bool dashboard_node_step(dashboard_node_t *dashboard_node, uint32_t now, dashboard_node_send_fn_t callback, void *ctx){
    if(dashboard_node == NULL || callback == NULL){
        return false;
    }

    bool result = true;

    if(now - dashboard_node->last_hb_tx_ms >= DASH_HB_PERIOD_MS){
        dashboard_node->last_hb_tx_ms = now;

        uint8_t frame_hb[2];
        heartbeat_data_t heartbeat_dash = {.counter = dashboard_node->counter, .node_state = dashboard_node->node_state};
        dashboard_node->counter++;

        if(heartbeat_encode(&heartbeat_dash,frame_hb) == false){
            result = false;
        }
        else if(callback(DASH_HB_ID,DASH_HB_DLC,frame_hb,ctx) == false){
            result = false;
        }

        return result;
    }

    return result;
}

static void dashboard_on_data(const parsed_frame_t *parsed_frame, void *ctx){
    if(parsed_frame == NULL || ctx == NULL){
        return;
    }

    dashboard_node_t *dashboard = (dashboard_node_t *)ctx;

    if(parsed_frame->type != FRAME_ENGINE_DATA){
        return;
    }

    dashboard->last_engine_data = parsed_frame->data.engine;
    dashboard->engine_data_valid = true;
    dashboard->overheat = (parsed_frame->data.engine.coolant_temp > DASH_OVERHEAT_TEMP_C);

}


bool dashboard_node_on_frame(dashboard_node_t *dashboard_node, uint32_t id, uint8_t dlc, const uint8_t *data, uint32_t now){
    if(dashboard_node == NULL){
        return false;
    }
    return rx_dispatcher_process_frame(&dashboard_node->neighbors,id,dlc,data,now,dashboard_on_data,dashboard_node);
}


