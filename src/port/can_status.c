#include "can_driver.h"

const char *can_status_str(can_status_t status)
{
    switch (status) {
    case CAN_OK:          return "CAN_OK";
    case CAN_NO_FRAME:    return "CAN_NO_FRAME";
    case CAN_ERR_PARAM:   return "CAN_ERR_PARAM";
    case CAN_ERR_TX_FULL: return "CAN_ERR_TX_FULL";
    case CAN_ERR_BUS_OFF: return "CAN_ERR_BUS_OFF";
    case CAN_ERR_IO:      return "CAN_ERR_IO";
    }
    return "CAN_UNKNOWN"; // out-of-range value
}