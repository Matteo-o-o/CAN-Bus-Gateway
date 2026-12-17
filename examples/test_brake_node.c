#include "brake_node.h"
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

    brake_node_t node;
    fake_bus_t bus = {0};

    if(brake_node_init(&node, 0) == false){
        printf("Test 1 : brake node init failed\n");
        return 1;
    }

    if(brake_node_step(&node, 5, fake_send, &bus) == false){
        printf("Test 1 : step at 5 ms returned false\n");
        return 1;
    }

    if(bus.frame_count != 0){
        printf("Test 1 : frame sent before the first period\n");
        return 1;
    }

    printf("No frame before the first period : ok \n");

    // ============================================================
    // Test 2: first data frame is sent at 10 ms
    // ============================================================

    if(brake_node_step(&node, 10, fake_send, &bus) == false){
        printf("Test 2 : step at 10 ms returned false\n");
        return 1;
    }

    if(bus.frame_count != 1){
        printf("Test 2 : frame count is not 1 after the first period\n");
        return 1;
    }

    if(bus.last_id != BRAKE_DATA_ID){
        printf("Test 2 : last id is not brake data id\n");
        return 1;
    }

    if(bus.last_dlc != BRAKE_DATA_DLC){
        printf("Test 2 : last dlc is not brake data dlc\n");
        return 1;
    }

    if(bus.last_data[0] != 0){
        printf("Test 2 : byte 0 brake_pressed is wrong\n");
        return 1;
    }

    if(bus.last_data[1] != 0){
        printf("Test 2 : byte 1 pedal position is wrong\n");
        return 1;
    }

    printf("First data frame is sent at 10 ms : ok \n");

    // ============================================================
    // Test 3: data frame carries the brake state
    // ============================================================

    brake_node_t node3;
    fake_bus_t bus3 = {0};

    if(brake_node_init(&node3, 0) == false){
        printf("Test 3 : brake node init failed )\n");
        return 1;
    }

    node3.brake_data.brake_pressed = true;
    node3.brake_data.pedal_position = 75;

    if(brake_node_step(&node3, 10, fake_send, &bus3) == false){
        printf("Test 3 : step at 10 ms returned false\n");
        return 1;
    }

    if(bus3.last_data[0] != 1){
        printf("Test 3 : byte 0 should be 1(true) when the brake is pressed\n");
        return 1;
    }

    if(bus3.last_data[1] != 75){
        printf("Test 3 : byte 1 should be the pedal position 75\n");
        return 1;
    }

    printf("Data frame carries the brake state : ok \n");

    // ============================================================
    // Test 4: first heartbeat is sent at 1000 ms with counter 0
    // ============================================================

    if(brake_node_step(&node, 1000, fake_send, &bus) == false){
        printf("Test 4 : step at 1000 ms returned false\n");
        return 1;
    }

    // 1 data frame at 10 ms + 1 data frame and 1 heartbeat at 1000 ms = 3
    if(bus.frame_count != 3){
        printf("Test 4 : frame count is not 3 after step at 1000 ms\n");
        return 1;
    }

    if(bus.last_id != BRAKE_HB_ID){
        printf("Test 4 : last id is not brake heartbeat id\n");
        return 1;
    }

    if(bus.last_dlc != BRAKE_HB_DLC){
        printf("Test 4 : last dlc is not brake heartbeat dlc\n");
        return 1;
    }

    if(bus.last_data[0] != NODE_STATE_BOOT){
        printf("Test 4 : heartbeat node state is not BOOT\n");
        return 1;
    }

    if(bus.last_data[1] != 0){
        printf("Test 4 : first heartbeat counter is not 0\n");
        return 1;
    }

    printf("First heartbeat is sent at 1000 ms with counter 0 : ok \n");

    // ============================================================
    // Test 5: second heartbeat is sent at 2000 ms with counter 1
    // ============================================================

    if(brake_node_step(&node, 2000, fake_send, &bus) == false){
        printf("Test 5 : step at 2000 ms returned false\n");
        return 1;
    }

    // 3 frames so far + 1 data frame and 1 heartbeat at 2000 ms = 5
    if(bus.frame_count != 5){
        printf("Test 5 : frame count is not 5 after step at 2000 ms\n");
        return 1;
    }

    if(bus.last_id != BRAKE_HB_ID){
        printf("Test 5 : last id is not brake heartbeat id (2000 ms)\n");
        return 1;
    }

    if(bus.last_data[1] != 1){
        printf("Test 5 : second heartbeat counter is not 1\n");
        return 1;
    }

    printf("Second heartbeat is sent at 2000 ms with counter 1 : ok \n");

    // ============================================================
    // Test 6: NULL node and NULL callback must return false
    // ============================================================

    brake_node_t node6;
    fake_bus_t bus6 = {0};

    if(brake_node_init(&node6, 0) == false){
        printf("Test 6 : brake node init failed\n");
        return 1;
    }

    if(brake_node_step(NULL, 100, fake_send, &bus6) == true){
        printf("Test 6 : NULL node should return false\n");
        return 1;
    }

    if(brake_node_step(&node6, 100, NULL, &bus6) == true){
        printf("Test 6 : NULL callback should return false\n");
        return 1;
    }

    if(bus6.frame_count != 0){
        printf("Test 6 : no frame should be sent for NULL node or NULL callback\n");
        return 1;
    }

    printf("NULL node and NULL callback return false : ok \n");

    // ============================================================
    // Test 7: failing callback must not silence the heartbeat
    // ============================================================

    brake_node_t node7;
    fake_bus_t bus7 = {0};

    if(brake_node_init(&node7, 0) == false){
        printf("Test 7 : brake node init failed\n");
        return 1;
    }

    if(brake_node_step(&node7, 1000, fail_send, &bus7) == true){
        printf("Test 7 : step should return false when send fails\n");
        return 1;
    }

    // Data AND heartbeat were both attempted
    if(bus7.frame_count != 2){
        printf("Test 7 : heartbeat was not attempted after the data failure\n");
        return 1;
    }

    // Counter advanced even though the send failed
    if(node7.counter != 1){
        printf("Test 7 : counter should be 1 after a failed heartbeat\n");
        return 1;
    }

    // Bus repaired: the receiver sees counter 1 (gap = lost frame)
    if(brake_node_step(&node7, 2000, fake_send, &bus7) == false){
        printf("Test 7 : step at 2000 ms should succeed\n");
        return 1;
    }

    if(bus7.last_id != BRAKE_HB_ID){
        printf("Test 7 : last frame is not a heartbeat\n");
        return 1;
    }

    if(bus7.last_data[1] != 1){
        printf("Test 7 : heartbeat counter should be 1 after the failure\n");
        return 1;
    }

    printf("Failing callback does not silence the heartbeat : ok \n");

    // ============================================================
    // Test 8: time counter wraparound must not break the period
    // ============================================================

    brake_node_t node8;
    fake_bus_t bus8 = {0};

    // Start 5 ms before the uint32_t counter wraps to 0
    uint32_t start8 = 0xFFFFFFFFU - 5U;

    if(brake_node_init(&node8, start8) == false){
        printf("Test 8 : brake node init failed \n");
        return 1;
    }

    // 20 ms elapsed: now has wrapped, now - start is still 20
    if(brake_node_step(&node8, start8 + 20U, fake_send, &bus8) == false){
        printf("Test 8 : step after wraparound returned false\n");
        return 1;
    }

    if(bus8.frame_count != 1){
        printf("Test 8 : data frame not sent after wraparound\n");
        return 1;
    }

    if(bus8.last_id != BRAKE_DATA_ID){
        printf("Test 8 : last frame after wraparound is not brake data\n");
        return 1;
    }

    printf("Time counter wraparound : ok \n");

    return 0;
}