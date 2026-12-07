#include <stddef.h>
#include "brake.h"

bool brake_encode(const brake_data_t *in, uint8_t out[2])
{
    if (in == NULL || out == NULL) {
        return false;
    }
    if (in->pedal_position > BRAKE_PEDAL_MAX) {
        return false;
    }

    out[0] = in->brake_pressed ? 1U : 0U;
    out[1] = in->pedal_position;
    return true;
}

bool brake_decode(const uint8_t in[2], brake_data_t *out)
{
    if (in == NULL || out == NULL) {
        return false;
    }
    // Byte 0 must be exactly 0 or 1
    if (in[0] > 1U) {
        return false;
    }
    if (in[1] > BRAKE_PEDAL_MAX) {
        return false;
    }

    out->brake_pressed = (in[0] == 1U);
    out->pedal_position = in[1];
    return true;
}