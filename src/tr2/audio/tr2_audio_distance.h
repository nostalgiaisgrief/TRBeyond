#ifndef TR2_AUDIO_DISTANCE_H
#define TR2_AUDIO_DISTANCE_H
#include <stdint.h>
#include <math.h>
/* Tomb2.exe SoundEffect 43f51d..43f5b6: spherical ten-block range,
   integer distance, with the first block at full volume. */
static inline int tr2_audio_distance(double dx,double dy,double dz){
    if(dx < -10240 || dx > 10240 || dy < -10240 || dy > 10240 || dz < -10240 || dz > 10240)return -1;
    uint32_t squared=(uint32_t)(dx*dx+dy*dy+dz*dz);
    if(squared>104857600u)return -1;
    return (int)sqrt((double)squared);
}
/* 43f5e1..43f635: random volume is applied BEFORE quadratic attenuation.
   The multiply/shift by 0x51eb851f implements unsigned division by 1600. */
static inline int tr2_audio_distance_volume(int volume,int distance,int random_volume){
    if(distance<0)return 0;
    volume-=random_volume>>3;
    int falloff=distance>1024?distance-1024:0;
    int gain=65536-falloff*falloff/1600;
    int result=(int)(((int64_t)gain*volume)>>16);
    return result<0?0:result>32767?32767:result;
}
#endif
