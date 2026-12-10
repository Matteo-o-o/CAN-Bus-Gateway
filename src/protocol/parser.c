#include "parser.h"
#include <stddef.h>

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

bool parser_decode(uint32_t id,uint8_t dlc,const uint8_t *data,parsed_frame_t *out){
    if(out == NULL || data == NULL){
        return false;
    }

    frame_type_t frame_type;
    if((frame_type = parser_get_type(id,dlc)) == FRAME_UNKNOWN){
        return false;
    }

    parsed_frame_t result;
    
    switch (frame_type)
    {
    case FRAME_BRAKE_DATA:
        if(brake_decode(data, &result.data.brake) == false){
            return false;
        }   
        result.type = frame_type;
        break;
    case FRAME_ENGINE_DATA:
        if(engine_decode(data,&result.data.engine) == false){
            return false;
        }
        result.type = frame_type;
        break;
    case FRAME_BRAKE_HB:
    case FRAME_ENGINE_HB:
    case FRAME_DASH_HB:
        if(heartbeat_decode(data,&result.data.heartbeat) == false){
            return false;
        }
        result.type = frame_type;
        break;

    default:
        return false;
    }
    *out = result;
    return true;
}
