#include "dashboard_node.h"
#include "engine_node.h"
#include "brake_node.h"
#include <stddef.h>
#include <stdio.h>
#include"parser.h"

typedef struct{
    dashboard_node_t *dashboard_node;
    uint32_t now;
    uint32_t frame_counter;
}sim_bus_t;

static bool sim_send(uint32_t id, uint8_t dlc, const uint8_t *data, void *ctx){
    if(ctx == NULL){
        return false;
    }

    sim_bus_t *bus = (sim_bus_t *)ctx; 

    bus->frame_counter ++;
    return dashboard_node_on_frame(bus->dashboard_node,id,dlc,data,bus->now);
}

int main(void){
    dashboard_node_t dashboard_node;
    engine_node_t engine_node;
    brake_node_t brake_node;
    sim_bus_t sim_bus = {0};

    sim_bus.dashboard_node = &dashboard_node;

    if(dashboard_node_init(&dashboard_node,0) == false){
        printf("Dashboard node failed initialize\n");
        return 1;
    }
    if(engine_node_init(&engine_node, 0) == false){
        printf("Engine node failed to initialize\n");
        return 1;
    }
    if(brake_node_init(&brake_node, 0) == false){
        printf("Brake node failed to initialize\n");
        return 1;
    }

    for(uint32_t time = 0 ; time <= 6000 ; time++){
        sim_bus.now = time;

        if(dashboard_node_step(&dashboard_node,sim_bus.now,sim_send,&sim_bus) == false){
            printf("Dashboard node step failed at %u ms\n", sim_bus.now);
            return 1;
        }
        if(time <= 2000){
            if(engine_node_step(&engine_node, sim_bus.now, sim_send, &sim_bus) == false){
                printf("Engine node step failed at %u ms\n", sim_bus.now);
                return 1;
        }
        }
        if(brake_node_step(&brake_node, sim_bus.now, sim_send, &sim_bus) == false){
            printf("Brake node step failed at %u ms\n", sim_bus.now);
            return 1;
        }
    }

    neighbor_state_t engine_state = heartbeat_table_get_state(&dashboard_node.neighbors,ENGINE_HB_ID,6000);

    if(engine_state != NEIGHBOR_LOST){
        printf("engine state should be alive\n");
        return 1;
    }
    neighbor_state_t brake_state = heartbeat_table_get_state(&dashboard_node.neighbors, BRAKE_HB_ID, 6000);

    if(brake_state != NEIGHBOR_ALIVE){
        printf("brake neighbor should be lost\n");
        return 1;
    }

    printf("Scenario with node killed : ok\n");

return 0;   
    
}
