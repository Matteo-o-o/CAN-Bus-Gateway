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

// Simulated bus: counts the frame, then hands it to the dashboard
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

    for(uint32_t t = 0; t <= 5000; t++){
        sim_bus.now = t;

        // The engine heats up at 3000 ms and cools down at 4000 ms
        if(t == 3000){
            engine_node.engine_data.coolant_temp = 120;
        }
        if(t == 4000){
            engine_node.engine_data.coolant_temp = 90;
        }

        if(engine_node_step(&engine_node, t, sim_send, &sim_bus) == false){
            printf("Engine node step failed at %u ms\n", (unsigned)t);
            return 1;
        }

        if(brake_node_step(&brake_node, t, sim_send, &sim_bus) == false){
            printf("Brake node step failed at %u ms\n", (unsigned)t);
            return 1;
        }

        if(dashboard_node_step(&dashboard_node, t, sim_send, &sim_bus) == false){
            printf("Dashboard node step failed at %u ms\n", (unsigned)t);
            return 1;
        }

        // Before the overheat: engine data received, no alert
        if(t == 2500){
            if(dashboard_node.engine_data_valid == false){
                printf("Dashboard should have received engine data at 2500 ms\n");
                return 1;
            }
            if(dashboard_node.overheat == true){
                printf("Overheat should be off at 2500 ms\n");
                return 1;
            }
        }

        // 500 ms after the engine heats up: the alert is on
        if(t == 3500){
            if(dashboard_node.overheat == false){
                printf("Overheat should be on at 3500 ms\n");
                return 1;
            }
            if(dashboard_node.last_engine_data.coolant_temp != 120){
                printf("Dashboard should hold the 120 degrees at 3500 ms\n");
                return 1;
            }
        }

        // 500 ms after the engine cools down: the alert is off again
        if(t == 4500){
            if(dashboard_node.overheat == true){
                printf("Overheat should be off again at 4500 ms\n");
                return 1;
            }
        }
    }

    printf("Overheat scenario : ok\n");

    return 0;
}