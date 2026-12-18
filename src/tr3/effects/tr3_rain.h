/* Owned DoRain 47a4b0: 256 packed records, eight spawn attempts per tick. */
#ifndef TR3_RAIN_H
#define TR3_RAIN_H
#include <stdint.h>
#include <stdlib.h>
#include "tr3_particle_trig.h"
typedef struct {int32_t x,y,z;int8_t vx;uint8_t vy;int8_t vz;uint8_t life;} Tr3RainDrop;
/* Query returns original 1/-2/-3, with 2 for an underwater outside room and
   -4 for an indoor result retaining an underwater last-room reference. */
typedef int (*Tr3RainOutside)(void *,int,int,int,int *);
static unsigned tr3_rain_random(uint32_t *seed){*seed=*seed*0x41c64e6du+12345u;return (*seed>>10)&32767;}
static void tr3_rain_tick(Tr3RainDrop drops[256],uint32_t *seed,const int lara[3],const int camera[3],const int wind[2],Tr3RainOutside outside,void *user,int *last_room){
 int born=0;
 for(int i=0;i<256;i++){
  Tr3RainDrop *p=drops+i;
  if(!p->x && born<8){
   born++;
   int y=lara[1]-1024-(int)(tr3_rain_random(seed)&2047);
   int radius=tr3_rain_random(seed)&4095,angle=tr3_rain_random(seed)&8190;
   p->x=lara[0]+((tr3_particle_trig[angle]*radius)>>12);
   p->y=(int32_t)((uint32_t)y*4u)|(p->y&3);
   p->z=lara[2]+((tr3_particle_trig[angle+1]*radius)>>12);
   if(outside(user,p->x,p->y>>2,p->z,last_room)<0){p->x=0;continue;}
   p->vx=(int8_t)((tr3_rain_random(seed)&7)-4);
   p->vy=(uint8_t)((tr3_rain_random(seed)&7)+16);
   p->vz=(int8_t)((tr3_rain_random(seed)&7)-4);
   p->life=(uint8_t)(88-2*p->vy);
  }
  if(!p->x)continue;
  int result=outside(user,p->x,p->y>>2,p->z,last_room);
  if(result==-2 || result==-4 || result==2 || p->life>240 || abs(camera[0]-p->x)>6000 || abs(camera[2]-p->z)>6000){p->x=0;continue;}
  p->x+=p->vx+4*wind[0];p->y+=(int)p->vy*32;p->z+=p->vz+4*wind[1];
  unsigned r=tr3_rain_random(seed);int a=r&3,b=(r>>2)&3;
  if(a!=3){int v=p->vx+a-1;p->vx=(int8_t)(v< -4?-4:v>4?4:v);}
  if(b!=3){int v=p->vz+b-1;p->vz=(int8_t)(v< -4?-4:v>4?4:v);}
  p->life=(uint8_t)(p->life-2);if(p->life>240)p->x=0;
 }
}
#endif
