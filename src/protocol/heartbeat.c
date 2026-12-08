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


