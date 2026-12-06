#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

#define CAN_MAX_DLC 8U
#define CAN_ID_MAX_STANDARD 0x7FFUL        // 11 bits
#define CAN_ID_MAX_EXTENDED 0x1FFFFFFFUL   // 29 bits

typedef struct {
    uint32_t id;
    bool ide;   // false -> 11 bits and true -> 29 bits
    bool rtr;
    uint8_t dlc;
    uint8_t data[CAN_MAX_DLC];
}can_frame_t;

typedef enum{
    CAN_STATE_ERROR_ACTIVE,
    CAN_STATE_ERROR_PASSIVE,
    CAN_STATE_BUS_OFF

}can_node_state_t;

typedef struct {
    uint16_t tec;            // Transmit Error Counter, bus-off above 255
    uint16_t rec;            // Receive Error Counter
    can_node_state_t state;  // node state
} can_errors_t;

typedef enum {
    CAN_OK = 0,        // success
    CAN_NO_FRAME,      // can_recv(): nothing to read
    CAN_ERR_PARAM,     // invalid argument: NULL pointer, DLC > 8, ID too large
    CAN_ERR_TX_FULL,   // transmit queue full, retry later
    CAN_ERR_BUS_OFF,   // node removed from the bus, cannot transmit
    CAN_ERR_IO         // backend failure (socket, SPI, hardware)
} can_status_t;

// Returns the name of status code as a string
const char* can_status_str(can_status_t status);

// Called by can_poll() for each received frame
// The frame is only valid during the call: copy it to keep it
typedef void (*can_rx_callback_t)(const can_frame_t *frame, void *ctx);

// ifname: interface name ("vcan0"), ignored by an MCU backend
// bitrate: in bit/s, ignored by SocketCAN (configured by the system)
can_status_t can_init(const char *ifname, uint32_t bitrate);

// Sending function, Non-blocking
can_status_t can_send(const can_frame_t *frame);

// Receive function, Non-blocking: returns CAN_NO_FRAME if nothing has arrived
can_status_t can_recv(can_frame_t *frame);

can_status_t can_get_errors(can_errors_t *errors);

// callback = NULL disables the callback. ctx is passed back unchanged.
can_status_t can_set_rx_callback(can_rx_callback_t callback, void *ctx);

// Reads pending frames and calls the callback. Non-blocking
// Use either can_recv(), or callback + can_poll(), not both
can_status_t can_poll(void);

// Elapsed time in milliseconds, Wraps around to zero after about 49.7 days
uint32_t port_millis(void);

#endif /* CAN_DRIVER_H */
