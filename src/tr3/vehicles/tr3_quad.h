#ifndef TR3_QUAD_H
#define TR3_QUAD_H
#include <stdint.h>
#include <stdlib.h>
#include "../math/tr3_angle.h"
/* Owned tomb3.exe 4607a0 (input), 45f720 (vertical suspension).
   Field packing follows the original 40-byte vehicle allocation. */
#pragma pack(push,2)
typedef struct {
    int32_t velocity,unused4,charge,engine;
    int16_t unused16;
    int32_t turn,unused22,unused26;
    int16_t momentum_yaw,unused32;
    int32_t unused34;
    uint8_t flags,unused39;
} Tr3Quad;
#pragma pack(pop)
typedef struct {int armed,charging;} Tr3QuadInput;
static int tr3_quad_suspension(int floor,int speed,int *y){
    if(floor>*y){*y+=speed;if(*y>floor-80){*y=floor;return 0;}return speed+6;}
    int impulse=(floor-*y)*4;if(impulse< -80)impulse=-80;
    speed+=(impulse-speed)>>3;if(*y>floor)*y=floor;return speed;
}
/* Preserve the EXE's overspeed pitch bug (460b92 reads the item pointer).
   Its large result saturates the audible pitch at 0xa000. Represent that
   state with 0xa001: airborne updates retain it, and the next grounded
   update resets it at the original >0x7000 check. No host address enters
   the calculation. User approved preserving this behaviour. */
static int tr3_quad_input(Tr3Quad *q,Tr3QuadInput *s,unsigned keys,int y,int floor,int yaw,int *speed){
    const unsigned handbrake=0x40000000u;int defined=1;
    if(!q->velocity && !(keys&handbrake) && !s->armed)s->armed=1;
    else if(q->velocity)s->armed=0;
    if(!(keys&handbrake))s->charging=0;
    if(!s->charging){if(q->charge>16){q->velocity+=q->charge>>4;q->charge-=q->charge>>3;}else q->charge=0;}
    if(y>=floor-256){
        int v=q->velocity,direction=0,limit=910,step=455;
        if(v>0){
            if((keys&handbrake) && !s->charging && v>0x3000){limit=1456;step=500;}
            direction=keys&4?-1:keys&8?1:0;
        }else if(v<0){
            if((keys&handbrake) && !s->charging && v< -0x2800){limit=1456;step=500;}
            direction=keys&8?-1:keys&4?1:0;
        }
        if(direction){q->turn+=direction*step;if(direction>0 && q->turn>limit)q->turn=limit;if(direction<0 && q->turn< -limit)q->turn=-limit;}
        if(keys&16){
            if((keys&handbrake) && (s->armed || s->charging)){s->charging=1;q->charge-=512;if(q->charge< -0x3000)q->charge=-0x3000;}
            else if(v>0)q->velocity-=640;else if(v> -0x3000)q->velocity-=768;
        }else if(keys&64){
            if((keys&handbrake) && (s->armed || s->charging)){s->charging=1;q->charge+=512;if(q->charge>=0xa000)q->charge=0xa000;}
            else if(v<0x4000)q->velocity+=8+((0x4800-v)>>3);
            else if(v<0x7000)q->velocity+=4+((0x7800-v)>>4);
            else if(v<0xa000)q->velocity+=2+((0xa000-v)>>3);
            else q->velocity=0xa000;
            q->velocity-=abs((int16_t)yaw-q->momentum_yaw)>>6;
        }else if(v>256)q->velocity-=256;else if(v< -256)q->velocity+=256;else q->velocity=0;
        if(s->charging && q->charge && !(keys&0x50)){if(q->charge>8)q->charge-=q->charge>>3;else q->charge=0;}
        *speed=(int16_t)(q->velocity>>8);
        if(q->engine>0x7000)q->engine=-0x2000;
        int target=q->engine;
        if(q->velocity<0)target=abs(q->velocity>>1)+abs(q->charge);
        else if(q->velocity<0x7000)target=(q->velocity*17)/14-0x2000+abs(q->charge);
        else if(q->velocity<=0xa000)target=((q->velocity-0x7000)*19)/6-0x2800+abs(q->charge);
        else {q->engine=0xa001;defined=0;}
        if(defined)q->engine+=(target-q->engine)>>3;
    }else if(q->engine<0xa000)q->engine+=(0xa000-q->engine)>>3;
    return defined;
}
/* GetOnQuadBike 45e9e0: position/yaw gates after the terrain lookup. */
static int tr3_quad_mount(unsigned keys,int flags,int hands,int gravity,int dx,int dy,int dz,int lara_yaw,int bike_yaw,int floor){
    if(!(keys&64) || (flags&256) || hands || gravity || abs(dy)>256 || (int64_t)dx*dx+(int64_t)dz*dz>170000 || floor< -32000)return 0;
    int side=(int16_t)(tr3_angle(-dz,-dx)-bike_yaw);unsigned facing=(uint16_t)(lara_yaw-bike_yaw);
    if(side> -8190 && side<24570)return facing>8190 && facing<24570;
    return facing>40950 && facing<57330;
}
#endif

