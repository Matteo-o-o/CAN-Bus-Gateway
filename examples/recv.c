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

    can_frame_t rx;

    printf("Waiting for frames, send one with ; cansend vcan0 123#DEADBEEF  \n");
    while(1){
        can_status_t can_recv_test = can_recv(&rx);
        if(can_recv_test == CAN_OK){
            printf("Frame received : \n");
            printf("ID : ");
            printf("%X\n",rx.id);
            printf("DLC : ");
            printf("%u\n", rx.dlc);
            printf("Data : ");
            for(int i = 0 ; i < rx.dlc; i++){
                printf("%02X",rx.data[i]);
            }
            printf("\n");
        }
        else if(can_recv_test != CAN_NO_FRAME){
            printf("Frame receive fail");
            printf("%s\n",can_status_str(can_recv_test));
            return 1;


        }


    }
    

    return 0;
}