/* Owned DoSnow 47aa80, simulation portion 47aafc..47ad45. */
#ifndef TR3_SNOW_H
#define TR3_SNOW_H
#include "tr3_rain.h"
static void tr3_snow_tick(Tr3RainDrop flakes[256],uint32_t *seed,const int lara[3],const int camera[3],const int wind[2],Tr3RainOutside outside,void *user,int *room){
 int born=0;
 for(int i=0;i<256;i++){
  Tr3RainDrop *p=flakes+i;
  if(!p->x && born<8){
   born++;int y=lara[1]-1024-(int)(tr3_rain_random(seed)&2047);
   int radius=tr3_rain_random(seed)&4095,angle=tr3_rain_random(seed)&8190;
   p->x=lara[0]+((tr3_particle_trig[angle]*radius)>>12);p->y=(int32_t)((uint32_t)y*4u)|(p->y&3);p->z=lara[2]+((tr3_particle_trig[angle+1]*radius)>>12);
   if(outside(user,p->x,p->y>>2,p->z,room)<0){p->x=0;continue;}
   p->y&=~2;p->vx=(int8_t)((tr3_rain_random(seed)&7)-4);p->vy=(uint8_t)((tr3_rain_random(seed)%24+8)*8);p->vz=(int8_t)((tr3_rain_random(seed)&7)-4);p->life=(uint8_t)(96-2*p->vy);
  }
  int x=p->x,y=p->y>>2,z=p->z;
  if(!(p->y&2)){
   p->x+=p->vx;p->y+=(p->vy&248);p->z+=p->vz;
   int result=outside(user,p->x,p->y>>2,p->z,room);
   if(result==-3 || result==-4){p->x=0;continue;}
   if(result==-2 || result==2){p->x=x;p->y=(int32_t)((uint32_t)y*4u)|(p->y&1)|2;p->z=z;if(p->life>16)p->life=16;if(p->vy>16)p->vy-=16;}
  }
  if(!p->life){p->x=0;continue;}
  if((abs(camera[0]-p->x)>6000 || abs(camera[2]-p->z)>6000) && p->life>16)p->life=16;
  p->vx+=(p->vx<wind[0]*2)-(p->vx>wind[0]*2);p->vz+=(p->vz<wind[1]*2)-(p->vz>wind[1]*2);
  p->life=(uint8_t)(p->life-2);if((p->vy&7)<7)p->vy++;
 }
}
#endif
