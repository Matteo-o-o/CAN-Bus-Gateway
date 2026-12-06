#include "can_driver.h"
#include <sys/socket.h>
#include <linux/can.h>
#include <net/if.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>

static int can_socket = -1; // Socket file descriptor, -1 when not open


can_status_t can_init(const char *ifname, uint32_t bitrate){
    (void)bitrate; // unused here

    can_socket = socket(PF_CAN,SOCK_RAW,CAN_RAW); // PF_CAN : Protocol Family CAN, SOCK_RAW : raw socket, frame as is, CAN_RAW : raw CAN Protocol
    if(can_socket==-1){
        return CAN_ERR_IO;
    }

    unsigned int ifindex = if_nametoindex(ifname);
    if(ifindex==0){
        close(can_socket);
        can_socket =-1;
        return CAN_ERR_IO;
    }

    struct sockaddr_can addr = {
        .can_family = AF_CAN,
        .can_ifindex = (int)ifindex,
    };

    if(bind(can_socket,(struct sockaddr *)&addr,sizeof(addr))== -1){
        perror("bind");
        close(can_socket);
        can_socket =-1;
        return CAN_ERR_IO;
    }

    int flags = fcntl(can_socket, F_GETFL); // read current options
    if (flags == -1) {
        perror("fcntl F_GETFL");
        close(can_socket);
        can_socket = -1;
        return CAN_ERR_IO;
    }
    if (fcntl(can_socket, F_SETFL, flags | O_NONBLOCK) == -1) {  // add O_NONBLOCK
        perror("fcntl F_SETFL");
        close(can_socket);
        can_socket = -1;
        return CAN_ERR_IO;
    }

    return CAN_OK;
   
}

can_status_t can_send(const can_frame_t *frame){
    if(can_socket==-1){
        return CAN_ERR_IO;
    }
    if(frame==NULL){
        return CAN_ERR_PARAM;
    }
    if(frame->dlc > CAN_MAX_DLC){
        return CAN_ERR_PARAM;
    }
    if(!frame->ide){
        if(frame->id > CAN_ID_MAX_STANDARD){
            return CAN_ERR_PARAM;
        }
    }
    else{
        if(frame->id > CAN_ID_MAX_EXTENDED){
            return CAN_ERR_PARAM;
        }
    }

    struct can_frame tx = {0};

    tx.can_id = frame->id;

    if(frame->ide){
        tx.can_id |= CAN_EFF_FLAG;  // Extended frame -> set bit 31 (CAN_EFF_FLAG)
    }
    if(frame->rtr){
        tx.can_id |= CAN_RTR_FLAG; // Remote request -> set bit 30 (CAN_RTR_FLAG)
    }
    tx.can_dlc = frame->dlc;

    for(int i=0; i<frame->dlc ;i++){
        tx.data[i] = frame->data[i];
    }

    if(write(can_socket,&tx,sizeof(tx)) != (ssize_t)sizeof(tx)){
        if(errno == EAGAIN || errno == ENOBUFS){
            return CAN_ERR_TX_FULL;
        }
        else return CAN_ERR_IO;
    }
    return CAN_OK;
}

can_status_t can_recv(can_frame_t *frame){
    
    if(can_socket==-1){
        return CAN_ERR_IO;
    }

    if(frame == NULL){
        return CAN_ERR_PARAM;
    }
    
    struct can_frame rx;

    if(read(can_socket,&rx,sizeof(rx)) != (ssize_t)sizeof(rx)){
        if(errno == EAGAIN){
            return CAN_NO_FRAME;
        }
        else return CAN_ERR_IO;
    }

    if(rx.can_dlc > CAN_MAX_DLC){
        return CAN_ERR_IO;
    }

    if((rx.can_id & CAN_EFF_FLAG) == CAN_EFF_FLAG){ // Extended frame (bit 31 = 1)
        frame->ide = true;
        frame->id = (rx.can_id & CAN_EFF_MASK);


    }
    else {
        frame->ide = false;
        frame->id = (rx.can_id & CAN_SFF_MASK);


    }

    if((rx.can_id & CAN_RTR_FLAG) == CAN_RTR_FLAG){
        frame->rtr = true;
    }
    else frame->rtr = false;

    frame->dlc = rx.can_dlc;

    for(int i = 0 ; i<frame->dlc;i++){
        frame->data[i] = rx.data[i];
    }

    return(CAN_OK);

    
}

can_status_t can_get_errors(can_errors_t *errors){
    if(can_socket == -1){
        return CAN_ERR_IO;
    }
    if(errors == NULL){
        return CAN_ERR_PARAM;
    }

    errors->rec = 0 ;                               // Vcan0 is virtual , no error counter
    errors->tec = 0;
    errors->state = CAN_STATE_ERROR_ACTIVE;

    return CAN_OK;
}


static can_rx_callback_t rx_callback = NULL;
static void *rx_ctx = NULL;

can_status_t can_set_rx_callback(can_rx_callback_t callback, void *ctx){
    rx_callback = callback;
    rx_ctx = ctx;

    return CAN_OK;
}

can_status_t can_poll(void){
    if(rx_callback == NULL){
        return CAN_OK;
    }

    if(can_socket == -1){
        return CAN_ERR_IO;
    }

    can_frame_t rx;
    can_status_t status;

    while((status = (can_recv(&rx))) == CAN_OK){
        rx_callback(&rx,rx_ctx);

    }

    if(status == CAN_NO_FRAME){
        return CAN_OK;
    }
    return status;
}

uint32_t port_millis(void){
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC,&ts);
    uint32_t time = ts.tv_sec*1000 + ts.tv_nsec/1000000;
    return time;
}
