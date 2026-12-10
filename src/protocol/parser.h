#ifndef PARSER_H
#define PARSER_H

#include "brake.h"
#include "engine.h"
#include "heartbeat.h"

#include <stdint.h>
#include <stdbool.h>

#define BRAKE_DATA_ID 0x004
#define BRAKE_HB_ID	0x00C
#define ENGINE_DATA_ID 0x010
#define ENGINE_HB_ID 0x030
#define DASH_HB_ID 0x200

#define BRAKE_DATA_DLC  2U
#define BRAKE_HB_DLC    2U
#define ENGINE_DATA_DLC 3U
#define ENGINE_HB_DLC   2U
#define DASH_HB_DLC     2U

typedef enum{
    FRAME_UNKNOWN= 0,
    FRAME_BRAKE_DATA = 1,
    FRAME_ENGINE_DATA  =2,
    FRAME_BRAKE_HB = 3,
    FRAME_ENGINE_HB= 4,
    FRAME_DASH_HB = 5,
}frame_type_t;

typedef struct{
    frame_type_t type;
    union{
        brake_data_t brake;
        engine_data_t engine;
        heartbeat_data_t heartbeat;
    }data;
}parsed_frame_t;

// Identify a frame from its ID and DLC, Returns FRAME_UNKNOWN if the ID is not in the spec or the DLC is wrong
frame_type_t parser_get_type(uint32_t id,uint8_t dlc);

// Decode raw frame into a parsed_frame_t. Returns false if wrong id, wrong dlc or unusable in or outelse true
bool parser_decode(uint32_t id,uint8_t dlc,const uint8_t *data,parsed_frame_t *out);
#endif // PARSEH_H