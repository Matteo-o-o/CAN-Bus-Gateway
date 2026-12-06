#include "can_driver.h"
#include <stdio.h>



int main(void){

    can_status_t can_init_test = can_init("vcan0",500000);
    
    // printf("%d\n", can_init_test);  // 0 = CAN_OK
    if(can_init_test == CAN_OK){
        printf("CAN initialized\n");
    }
    else{
        printf("CAN initialize fail : ");
        printf("%s\n",can_status_str(can_init_test));
        return 1;
        
    }

    can_frame_t test = {0};
    test.id =  0x123;
    test.dlc = 4;
    test.data[0] = 0xAA;
    test.data[3]= 0xBB;

    can_status_t can_send_test = can_send(&test);

    if(can_send_test == CAN_OK){
        printf("Frame sent, check with candump vcan0\n ");
    }
    else{
        printf("Frame sent fail : ");
        printf("%s\n",can_status_str(can_send_test));
        return 1; 
        
    }

    return 0;
}