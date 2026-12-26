#ifndef TOMB_FLARE_THROW_H
#define TOMB_FLARE_THROW_H
#include <stdint.h>

/* TR2 and TR3 can start a 31-frame body throw at arm frames 95..109,
   skipping the release at frame 21. Buffer only the held flare's throw. */
static inline int tomb_flare_throw(uint16_t *pending,int pressed,int frame){
    if(!pressed && !*pending)return 0;
    *pending=frame>=95 && frame<110;
    return !*pending;
}
#endif
