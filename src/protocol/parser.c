#include "parser.h"

frame_type_t parser_get_type(uint32_t id,uint8_t dlc){
    switch (id)
    {
    case BRAKE_DATA_ID:
        if(dlc != BRAKE_DATA_DLC){
            return FRAME_UNKNOWN;
        }
        return FRAME_BRAKE_DATA;
    case BRAKE_HB_ID:
        if(dlc!= BRAKE_HB_DLC){
            return FRAME_UNKNOWN;
        }
        return FRAME_BRAKE_HB;
    case ENGINE_DATA_ID:
        if(dlc != ENGINE_DATA_DLC){
            return FRAME_UNKNOWN;
        }
        return FRAME_ENGINE_DATA;
    case ENGINE_HB_ID:
        if(dlc != ENGINE_HB_DLC){
            return FRAME_UNKNOWN;
        }
        return FRAME_ENGINE_HB;
    case DASH_HB_ID:
        if(dlc != DASH_HB_DLC){
            return FRAME_UNKNOWN;
        }
        return FRAME_DASH_HB;
    }
    return FRAME_UNKNOWN;
}
