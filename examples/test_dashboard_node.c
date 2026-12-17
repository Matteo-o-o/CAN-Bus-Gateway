#include "dashboard_node.h"
#include "parser.h"
#include <stddef.h>
#include <stdio.h>

typedef struct{
    uint32_t frame_count;
    uint32_t last_id;
    uint8_t last_dlc;
    uint8_t last_data[8];
}fake_bus_t;

// Fake send that records the last frame and always succeeds
static bool fake_send(uint32_t id, uint8_t dlc, const uint8_t *data, void *ctx){
    if(ctx == NULL || data == NULL){
        return false;
    }

    if(dlc > 8){
        return false;
    }

    fake_bus_t *bus = (fake_bus_t *)ctx;

    bus->frame_count++;
    bus->last_id = id;
    bus->last_dlc = dlc;

    for(uint8_t i = 0; i < dlc; i++){
        bus->last_data[i] = data[i];
    }

    return true;
}

// Fake send that counts the attempt, then always fails
static bool fail_send(uint32_t id, uint8_t dlc, const uint8_t *data, void *ctx){
    (void)id;
    (void)dlc;
    (void)data;

    if(ctx == NULL){
        return false;
    }

    fake_bus_t *bus = (fake_bus_t *)ctx;
    bus->frame_count++;

    return false;
}

int main(void){

    // ============================================================
    // Test 1: no frame before the first period
    // ============================================================

    dashboard_node_t node;
    fake_bus_t bus = {0};

    if(dashboard_node_init(&node, 0) == false){
        printf("Test 1 : dashboard node init failed\n");
        return 1;
    }

    if(dashboard_node_step(&node, 500, fake_send, &bus) == false){
        printf("Test 1 : step at 500 ms returned false\n");
        return 1;
    }

    if(bus.frame_count != 0){
        printf("Test 1 : frame sent before the first period\n");
        return 1;
    }

    printf("No frame before the first period : ok \n");

    // ============================================================
    // Test 2: first heartbeat is sent at 1000 ms with counter 0
    // ============================================================

    if(dashboard_node_step(&node, 1000, fake_send, &bus) == false){
        printf("Test 2 : step at 1000 ms returned false\n");
        return 1;
    }

    if(bus.frame_count != 1){
        printf("Test 2 : frame count is not 1 after step at 1000 ms\n");
        return 1;
    }

    if(bus.last_id != DASH_HB_ID){
        printf("Test 2 : last id is not dashboard heartbeat id\n");
        return 1;
    }

    if(bus.last_dlc != DASH_HB_DLC){
        printf("Test 2 : last dlc is not dashboard heartbeat dlc\n");
        return 1;
    }

    if(bus.last_data[0] != NODE_STATE_BOOT){
        printf("Test 2 : heartbeat node state is not BOOT\n");
        return 1;
    }

    if(bus.last_data[1] != 0){
        printf("Test 2 : first heartbeat counter is not 0\n");
        return 1;
    }

    printf("First heartbeat is sent at 1000 ms with counter 0 : ok \n");

    // ============================================================
    // Test 3: second heartbeat is sent at 2000 ms with counter 1
    // ============================================================

    if(dashboard_node_step(&node, 2000, fake_send, &bus) == false){
        printf("Test 3 : step at 2000 ms returned false\n");
        return 1;
    }

    if(bus.frame_count != 2){
        printf("Test 3 : frame count is not 2 after step at 2000 ms\n");
        return 1;
    }

    if(bus.last_data[1] != 1){
        printf("Test 3 : second heartbeat counter is not 1\n");
        return 1;
    }

    printf("Second heartbeat is sent at 2000 ms with counter 1 : ok \n");

    // ============================================================
    // Test 4: NULL node and NULL callback must return false
    // ============================================================

    dashboard_node_t node4;
    fake_bus_t bus4 = {0};
    uint8_t dummy[2] = {0, 0};

    if(dashboard_node_init(&node4, 0) == false){
        printf("Test 4 : dashboard node init failed\n");
        return 1;
    }

    if(dashboard_node_step(NULL, 1000, fake_send, &bus4) == true){
        printf("Test 4 : NULL node should return false\n");
        return 1;
    }

    if(dashboard_node_step(&node4, 1000, NULL, &bus4) == true){
        printf("Test 4 : NULL callback should return false\n");
        return 1;
    }

    if(dashboard_node_on_frame(NULL, ENGINE_HB_ID, ENGINE_HB_DLC, dummy, 0) == true){
        printf("Test 4 : on_frame with a NULL node should return false\n");
        return 1;
    }

    if(bus4.frame_count != 0){
        printf("Test 4 : no frame should be sent for NULL node or NULL callback\n");
        return 1;
    }

    printf("NULL node and NULL callback return false : ok \n");

    // ============================================================
    // Test 5: failing callback must not stop the counter
    // ============================================================

    dashboard_node_t node5;
    fake_bus_t bus5 = {0};

    if(dashboard_node_init(&node5, 0) == false){
        printf("Test 5 : dashboard node init failed\n");
        return 1;
    }

    if(dashboard_node_step(&node5, 1000, fail_send, &bus5) == true){
        printf("Test 5 : step should return false when send fails\n");
        return 1;
    }

    if(bus5.frame_count != 1){
        printf("Test 5 : heartbeat was not attempted\n");
        return 1;
    }

    // Counter advanced even though the send failed
    if(node5.counter != 1){
        printf("Test 5 : counter should be 1 after a failed heartbeat\n");
        return 1;
    }

    // Bus repaired: the receiver sees counter 1 (gap = lost frame)
    if(dashboard_node_step(&node5, 2000, fake_send, &bus5) == false){
        printf("Test 5 : step at 2000 ms should succeed\n");
        return 1;
    }

    if(bus5.last_data[1] != 1){
        printf("Test 5 : heartbeat counter should be 1 after the failure\n");
        return 1;
    }

    printf("Failing callback does not stop the counter : ok \n");

    // ============================================================
    // Test 6: engine heartbeat received makes the neighbor ALIVE
    // ============================================================

    dashboard_node_t node6;

    if(dashboard_node_init(&node6, 0) == false){
        printf("Test 6 : dashboard node init failed\n");
        return 1;
    }

    // Engine heartbeat: node_state 1 (OK), counter 1
    uint8_t engine_hb[2] = {1, 1};

    if(dashboard_node_on_frame(&node6, ENGINE_HB_ID, ENGINE_HB_DLC, engine_hb, 500) == false){
        printf("Test 6 : on_frame rejected a valid engine heartbeat\n");
        return 1;
    }

    if(heartbeat_table_get_state(&node6.neighbors, ENGINE_HB_ID, 600) != NEIGHBOR_ALIVE){
        printf("Test 6 : engine neighbor should be ALIVE after its heartbeat\n");
        return 1;
    }

    printf("Engine heartbeat makes the neighbor ALIVE : ok \n");

    // ============================================================
    // Test 7: silent neighbor is LOST after the timeout
    // ============================================================

    // Last heartbeat at 500 ms, now 3600 ms: 3100 ms of silence (>= 3000)
    if(heartbeat_table_get_state(&node6.neighbors, ENGINE_HB_ID, 3600) != NEIGHBOR_LOST){
        printf("Test 7 : engine neighbor should be LOST after the timeout\n");
        return 1;
    }

    printf("Silent neighbor is LOST after the timeout : ok \n");

    // ============================================================
    // Test 8: invalid frame must return false
    // ============================================================

    // 0x7FF is not a known frame id
    if(dashboard_node_on_frame(&node6, 0x7FF, 2, engine_hb, 3700) == true){
        printf("Test 8 : on_frame should reject an unknown id\n");
        return 1;
    }

    printf("Invalid frame is rejected : ok \n");

    return 0;
}