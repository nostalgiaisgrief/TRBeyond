/* Owned PC SoundEffect 467840 and backend volume/pan 48d0a0/48d120. */
#ifndef TR3_SOUND_MODEL_H
#define TR3_SOUND_MODEL_H
#include "../math/tr3_angle.h"
#include <math.h>
#include <stdint.h>
typedef struct {int sample,volume,pitch,pan,mode;} Tr3SoundRequest;
static unsigned tr3_sound_random(uint32_t *seed){*seed=*seed*0x41c64e6du+12345u;return (*seed>>10)&32767;}
static int tr3_sound_request(const uint8_t *d,const int *position,const int listener[3],int angle,int underwater,unsigned caller,uint32_t *seed,Tr3SoundRequest *out){
    if(!(caller&2) && (int)(caller&1)!=!!underwater)return 0;
    if(d[4] && (int)(tr3_sound_random(seed)&255)>(int8_t)d[4])return 0;
    unsigned flags=tr3_u16(d+6);int radius=d[3]*1024,distance=0,pan=0;
    uint32_t square=(uint32_t)radius*radius;
    if(position){
        int dx=position[0]-listener[0],dy=position[1]-listener[1],dz=position[2]-listener[2];
        if(abs(dx)>radius || abs(dy)>radius || abs(dz)>radius)return 0;
        uint32_t length=(uint32_t)dx*dx+(uint32_t)dy*dy+(uint32_t)dz*dz;
        if(length>square)return 0;
        if(length>=1048576)distance=(int)sqrt((double)length)-1024;
        if(!(flags&4096))pan=(uint16_t)(tr3_angle(dz,dx)-angle);
    }
    int volume=d[2]*128;
    if(flags&16384)volume-=(int)(tr3_sound_random(seed)*4096)>>15;
    int divisor=(int32_t)square/65536;if(!divisor)return 0;
    volume=(int)(((int64_t)(65536-(uint32_t)(distance*distance)/(unsigned)divisor)*volume)>>16);
    if(volume<=0)return 0;if(volume>32767)volume=32767;
    int pitch=(caller&4?(int)(caller>>8)&0xffffff:65536)+(int8_t)d[5]*512;
    if(flags&8192)pitch+=((int)(tr3_sound_random(seed)*6000)>>14)-6000;
    int sample=tr3_i16(d);if(sample<0)return 0;
    unsigned count=(flags>>2)&15;if(count!=1)sample+=(tr3_sound_random(seed)*count)>>15;
    *out=(Tr3SoundRequest){sample,volume,pitch,pan,flags&3};return 1;
}
static int tr3_sound_pan(int angle){
    int n=(int16_t)(angle+16384);if(n<0)n=-n;if(n==32768)n=32767;
    return (int16_t)(n-16384)>>4;
}
static int tr3_sound_decibels(int volume,int master){
    return (int)(((double)(volume*master)*(double)0.00019074068404734135f-400.)*6.);
}
static float tr3_sound_gain(int hundredths){return (float)pow(10.,hundredths/2000.);}
#endif
