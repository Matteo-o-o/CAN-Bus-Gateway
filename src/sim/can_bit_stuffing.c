#include "can_bit_stuffing.h"

size_t can_bit_stuff(const uint8_t *in, size_t in_count, uint8_t *out, size_t out_max){
    if(in == NULL || out == NULL){
        return 0;
    }
    if(in_count == 0){
        return 0;
    }

    size_t pos = 0; // next free index in the out frame
    uint8_t last_bit = 0 ;
    uint8_t run_size = 0; 

    for(size_t i = 0; i<in_count ; i++){
        if(pos>=out_max){
            return 0;
        }
        out[pos] = in[i];
        if(in[i] == last_bit && run_size >0){
            run_size++;
        }
        else{
            run_size = 1;
        }
        last_bit = in[i];
        pos++;
        if(run_size == 5){
            if(pos >= out_max){
                return 0;
            }
            out[pos] = (uint8_t)(last_bit ^ 1);
            last_bit = out[pos];
            pos++;
            run_size = 1;
            }

        
    }


    return pos;


}