#include "engine_node.h"
#include "parser.h"
#include <stddef.h>
#include <stdio.h>

typedef struct{
    uint32_t frame_count;
    uint32_t last_id;
    uint8_t last_dlc;
    uint8_t last_data[8];
}fake_bus_t;

static bool fake_send(uint32_t id,uint8_t dlc, const uint8_t *data, void *ctx){
    if(ctx == NULL || data == NULL){
        return false;
    }

    if(dlc > 8){
        return false;
    }

    fake_bus_t *bus  =(fake_bus_t *)ctx;

    bus->frame_count++;
    bus->last_id = id;
    bus->last_dlc = dlc;

    for(uint8_t i = 0 ; i < dlc ; i++){
        bus->last_data[i]= data[i];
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

    engine_node_t engine_node;
    fake_bus_t bus = {0};

    if(engine_node_init(&engine_node,0) == false){
        printf("Engine node initialize fail (test 1) \n");
        return 1;
    }

    if(engine_node_step(&engine_node,50,fake_send,&bus) == false){
        printf("step at 50ms return false \n");
        return 1;
    }

    if(bus.frame_count != 0){
        printf("frame count updated before the first period \n");
        return 1;
    }

    printf("No frame before the first period : ok \n");

    // ============================================================
    // Test 2: first data frame is sent at 100 ms
    // ============================================================

    if(engine_node_step(&engine_node,100,fake_send,&bus) == false){
        printf("step at 100ms return false \n");
        return 1;
    }

    if(bus.frame_count != 1){
        printf("frame count not updated after the first period \n");
        return 1;
    }

    if(bus.last_id != ENGINE_DATA_ID){
        printf("Last id is not engine data id \n");
        return 1;
    }

    if(bus.last_dlc != ENGINE_DATA_DLC){
        printf("Last dlc is not engine data dlc\n");
        return 1;
    }

    if(bus.last_data[0] != 0){
        printf("bytes 0 speed engine is wrong\n");
        return 1;
    }
    if(bus.last_data[1] != 0){
        printf("bytes 1 speed engine is wrong\n");
        return 1;
    }
    if(bus.last_data[2] != ENGINE_COOLANT_OFFSET){
        printf("bytes 2 coolant temp is wrong\n");
        return 1;
    }

    printf("First data frame is sent at 100 ms : ok \n");


    // ============================================================
    // Test 3: first heartbeat is sent at 1000 ms with counter 0
    // ============================================================

    if(engine_node_step(&engine_node,1000,fake_send,&bus) == false){
        printf("step at 1000ms return false \n");
        return 1;
    }

    // 1 frame of data at 100ms, 1 frame of data at 1000 ms, 1 frame of heartbeat at 1000ms so 3 frame count 
    if(bus.frame_count != 3){
        printf("frame count not updated after 1000ms \n");
        return 1;
    }

    if(bus.last_id != ENGINE_HB_ID){
        printf("Last id is not engine heartbeat id\n");
        return 1;
    }

    if(bus.last_dlc != ENGINE_HB_DLC){
        printf("Last dlc is not engine heartbeat dlc\n");
        return 1;
    }

    // Node state must be NODE_STATE_BOOT
    if(bus.last_data[0] != NODE_STATE_BOOT ){
        printf("bytes 0 wrong node state \n");
        return 1;
    }
    // Last counter 
    if(bus.last_data[1] != 0){
        printf("bytes 1 heartbeat counter is not 0 \n");
        return 1;
    }

    printf("First heartbeat is sent at 1000 ms with counter 0 : ok \n");


    // ============================================================
    // Test 4: second heartbeat is sent at 2000 ms with counter 1
    // ============================================================

    if(engine_node_step(&engine_node, 2000, fake_send, &bus) == false){
        printf("step at 2000 ms returned false\n");
        return 1;
    }

    // Frames count:  1 (100 ms) + 2 (1000 ms) + 2 (2000 ms) = 5
    if(bus.frame_count != 5){
        printf("frame count is not 5 after step at 2000 ms\n");
        return 1;
    }

    if(bus.last_id != ENGINE_HB_ID){
        printf("Last id is not engine heartbeat id\n");
        return 1;
    }

    if(bus.last_data[0] != NODE_STATE_BOOT){
        printf("Node state is not NODE_STATE_BOOT\n");
        return 1;
    }

    // The counter was incremented after the first heartbeat
    if(bus.last_data[1] != 1){
        printf("heartbeat counter is not 1\n");
        return 1;
    }

    printf("Second heartbeat is sent at 2000 ms with counter 1: OK\n");

    // ============================================================
    // Test 5: NULL node and NULL callback must return false
    // ============================================================

    engine_node_t node5;
    fake_bus_t bus5 = {0};

    engine_node_init(&node5, 0);

    if (engine_node_step(NULL, 100, fake_send, &bus5) != false)
    {
        printf("NULL node should return false\n");
        return 1;
    }

    if (engine_node_step(&node5, 100, NULL, &bus5) != false)
    {
        printf("NULL callback should return false\n");
        return 1;
    }

    if (bus5.frame_count != 0)
    {
        printf("no frame should be sent for NULL node or NULL callback\n");
        return 1;
    }

    printf("NULL node and NULL callback must return false : OK\n");


    // ============================================================
    // Test 6: failing callback must not silence the heartbeat
    // ============================================================

    engine_node_t node6;
    fake_bus_t bus6 = {0};

    if(engine_node_init(&node6, 0) == false){
        printf("engine node init failed (test 6)\n");
        return 1;
    }

    if(engine_node_step(&node6, 1000, fail_send, &bus6) == true){
        printf("Step should return false when send fails\n");
        return 1;
    }

    // Data AND heartbeat were both attempted (2 calls)
    if(bus6.frame_count != 2){
        printf("The heartbeat was not update after data failure\n");
        return 1;
    }

    if(node6.counter != 1){
        printf("counter should be 1 after failed heartbeat\n");
        return 1;
    }

    // Next period with a working bus
    if(engine_node_step(&node6, 2000, fake_send, &bus6) == false){
        printf("Step at 2000 ms should succeed\n");
        return 1;
    }

    if(bus6.last_id != ENGINE_HB_ID){
        printf("last frame is not a heartbeat\n");
        return 1;
    }

    if(bus6.last_data[1] != 1){
        printf("heartbeat counter should be 1\n");
        return 1;
    }

    printf("Failing callback does not silence the heartbeat : ok \n");

    // ============================================================
    // Test 7: timer wraparound must not break the periods
    // ============================================================

    engine_node_t node7;
    fake_bus_t bus7 = {0};

    // Start 50 ms before the uint32_t counter wraps to 0
    if(engine_node_init(&node7, 0xFFFFFFFFU - 50U) == false){
        printf("engine node init failed (test 7)\n");
        return 1;
    }

    // 150 ms later, now has wrapped around to 99
    if(engine_node_step(&node7, 99U, fake_send, &bus7) == false){
        printf("step after wraparound returned false\n");
        return 1;
    }

    if(bus7.frame_count != 1){
        printf("data frame missing after wraparound\n");
        return 1;
    }

    if(bus7.last_id != ENGINE_DATA_ID){
        printf("last frame after wraparound is not engine data\n");
        return 1;
    }

    printf("Timer wraparound does not break the periods : ok \n");




    return 0;

}