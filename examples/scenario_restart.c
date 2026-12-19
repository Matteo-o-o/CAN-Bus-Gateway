#include "dashboard_node.h"
#include "engine_node.h"
#include "brake_node.h"
#include "parser.h"
#include <stddef.h>
#include <stdio.h>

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

    bus->frame_counter++;
    return dashboard_node_on_frame(bus->dashboard_node, id, dlc, data, bus->now);
}

int main(void){
    dashboard_node_t dashboard_node;
    engine_node_t engine_node;
    brake_node_t brake_node;
    sim_bus_t sim_bus = {0};

    sim_bus.dashboard_node = &dashboard_node;

    if(dashboard_node_init(&dashboard_node, 0) == false){
        printf("Dashboard node failed to initialize\n");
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

    for(uint32_t timer = 0; timer <= 7000; timer++){
        sim_bus.now = timer;

        // The engine restarts at 5000 ms: counter back to 0, state BOOT
        if(timer == 5000){
            if(engine_node_init(&engine_node, timer) == false){
                printf("Engine node failed to restart\n");
                return 1;
            }
        }

        if(dashboard_node_step(&dashboard_node, timer, sim_send, &sim_bus) == false){
            printf("Dashboard node step failed at %u ms\n", (unsigned)timer);
            return 1;
        }

        // The engine is silent between 2001 ms and 4999 ms
        if(timer <= 2000 || timer >= 5000){
            if(engine_node_step(&engine_node, timer, sim_send, &sim_bus) == false){
                printf("Engine node step failed at %u ms\n", (unsigned)timer);
                return 1;
            }
        }

        if(brake_node_step(&brake_node, timer, sim_send, &sim_bus) == false){
            printf("Brake node step failed at %u ms\n", (unsigned)timer);
            return 1;
        }

        // Last engine heartbeat at 2000 ms: 2500 ms of silence at 4500 ms is not enough
        // to be LOST (timeout 3000), so we check at 5000 - 1 after the timeout instead
        if(timer == 5500){
            neighbor_state_t state_during_silence = heartbeat_table_get_state(&dashboard_node.neighbors, ENGINE_HB_ID, timer);

            if(state_during_silence != NEIGHBOR_LOST){
                printf("engine neighbor should be lost before the restart (state %d)\n", (int)state_during_silence);
                return 1;
            }
        }
    }

    neighbor_state_t engine_state = heartbeat_table_get_state(&dashboard_node.neighbors, ENGINE_HB_ID, 7000);

    if(engine_state != NEIGHBOR_ALIVE){
        printf("engine neighbor should be alive after the restart (state %d)\n", (int)engine_state);
        return 1;
    }

    neighbor_state_t brake_state = heartbeat_table_get_state(&dashboard_node.neighbors, BRAKE_HB_ID, 7000);

    if(brake_state != NEIGHBOR_ALIVE){
        printf("brake neighbor should be alive (state %d)\n", (int)brake_state);
        return 1;
    }

    printf("Restart scenario : ok\n");

    return 0;
}