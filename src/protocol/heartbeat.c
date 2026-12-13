#include <stddef.h>
#include "heartbeat.h"

bool heartbeat_encode(const heartbeat_data_t *in, uint8_t out[2])
{
    if (in == NULL || out == NULL) {
        return false;
    }
    // Only the 3 states are allowed
    if (in->node_state > NODE_STATE_BOOT) {
        return false;
    }

    out[0] = (uint8_t)in->node_state;
    out[1] = in->counter;
    return true;
}

bool heartbeat_decode(const uint8_t in[2], heartbeat_data_t *out)
{
    if (in == NULL || out == NULL) {
        return false;
    }
    // Check the raw byte before converting it to the enum
    if (in[0] > (uint8_t)NODE_STATE_BOOT) {
        return false;
    }

    out->node_state = (node_state_t)in[0];
    out->counter = in[1];   // all 256 values are valid
    return true;
}

bool heartbeat_monitor_init(heartbeat_monitor_t *monitor,uint32_t now){
    if(monitor == NULL){
        return false;
    }

    monitor->last_counter = 0;
    monitor->last_rx_ms = now;
    monitor->last_state = NODE_STATE_BOOT;
    monitor->alive = false;
    monitor->stuck = false;

    return true;
}

bool heartbeat_monitor_update(heartbeat_monitor_t *monitor,const heartbeat_data_t *data,uint32_t now){
    if(monitor == NULL || data == NULL){
        return false;
    }
    
    monitor->stuck = heartbeat_monitor_is_stuck(monitor,data->counter);
    monitor->alive = true;
    monitor->last_counter = data->counter;
    monitor->last_rx_ms = now;
    monitor->last_state = data->node_state;
    
    return true;
}

bool heartbeat_monitor_check(heartbeat_monitor_t *monitor,uint32_t now){
    if(monitor == NULL){
        return false;
    }
    if(now - monitor->last_rx_ms >= HEARTBEAT_TIMEOUT_MS){
        monitor->alive = false;
        return false;
    }
    return monitor->alive;
}

bool heartbeat_monitor_is_stuck(const heartbeat_monitor_t *monitor,uint8_t counter){
    if(monitor == NULL){
        return false;
    }
    if(monitor->alive == false){
        return false;
    }
    if((uint8_t)(monitor->last_counter - counter) !=  0){
        return false;
    }
    return true;
}

neighbor_state_t heartbeat_monitor_get_state(heartbeat_monitor_t *monitor,uint32_t now){
    if(monitor == NULL){
        return NEIGHBOR_LOST;
    }

    if(heartbeat_monitor_check(monitor,now)==false){
        return NEIGHBOR_LOST;
    }

    if(monitor->stuck == true){
        return NEIGHBOR_STUCK;
    }

    return NEIGHBOR_ALIVE;
}


bool heartbeat_table_init(neighbor_table_t *neighbor_table){
    if(neighbor_table == NULL){
        return false;
    }
    neighbor_table->count = 0;
    return true;
}

bool heartbeat_table_add_neighbor(neighbor_table_t *neighbor_table,uint32_t id,uint32_t now){
    if(neighbor_table == NULL){
        return false;
    }

    for(uint8_t i = 0 ; i < neighbor_table->count ; i++){
        if(neighbor_table->neighbors[i].id == id ){
            return true;
    }
    }
    if(neighbor_table->count >= HEARTBEAT_NEIGHBORS_MAX){
        return false;
    }
    neighbor_table->neighbors[neighbor_table->count].id = id;
    heartbeat_monitor_init(&neighbor_table->neighbors[neighbor_table->count].monitor,now);
    neighbor_table->count++;

    return true;
}

bool heartbeat_table_update(neighbor_table_t *neighbor_table,uint32_t id,const heartbeat_data_t *data,uint32_t now){
    if(neighbor_table == NULL || data == NULL){
        return false;
    }
    for(uint8_t i = 0 ; i < neighbor_table->count ; i++){
        if(neighbor_table->neighbors[i].id == id){
            return heartbeat_monitor_update(&neighbor_table->neighbors[i].monitor,data,now);
        }
    }
    return false;
}


neighbor_state_t heartbeat_table_get_state(neighbor_table_t *neighbor_table,uint32_t id,uint32_t now){
    if(neighbor_table == NULL){
        return  NEIGHBOR_LOST;
    }
    for(uint8_t i = 0; i < neighbor_table->count ; i++){
        if(neighbor_table->neighbors[i].id == id){
            return heartbeat_monitor_get_state(&neighbor_table->neighbors[i].monitor,now);
        }
    }
    return NEIGHBOR_LOST;
}





