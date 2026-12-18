/* Owned PS1 SEWER slot-1 module and footprint draw 75f38.
   Lifetimes advance on the 30 Hz simulation clock, never per modern draw. */
#ifndef TR3_PS1_EXTRA_EFFECTS_H
#define TR3_PS1_EXTRA_EFFECTS_H
#include "tr3_rain.h"
#include "tr3_ps1_particle_trig.h"
typedef struct {int32_t x,y,z;int16_t yaw;uint16_t life;} Tr3Footprint;
static int tr3_ps1_extra_rain_level(int level){return level==3 || level==12 || level==20;}
static int tr3_ps1_debris_level(int level){return level==7 || level==10 || level==11;}
static void tr3_ps1_debris_tick(Tr3RainDrop particles[256],uint32_t *seed,const int lara[3],Tr3RainOutside outside,void *user,int *room){
 int born=0;
 for(int i=0;i<256;i++){
  Tr3RainDrop *p=particles+i;
  if(!p->x && born<16){
   born++;int y=lara[1]+(int)(tr3_rain_random(seed)&2047)-1024;
   int radius=tr3_rain_random(seed)&4095,angle=tr3_rain_random(seed)&8190;
   p->x=lara[0]+((tr3_ps1_particle_trig[angle]*radius)>>12);p->y=(int32_t)((uint32_t)y*4u)|(p->y&3);p->z=lara[2]+((tr3_ps1_particle_trig[angle+1]*radius)>>12);
   if(outside(user,p->x,p->y>>2,p->z,room)!=2){p->x=0;continue;}
   p->y|=2;p->life=(uint8_t)((tr3_rain_random(seed)&7)+16);
   p->vx=(int8_t)(tr3_rain_random(seed)&3);if(p->vx==2)p->vx=-1;
   p->vy=(uint8_t)(((tr3_rain_random(seed)&7)+8)*8);
   p->vz=(int8_t)(tr3_rain_random(seed)&3);if(p->vz==2)p->vz=-1;
  }
  p->x+=p->vx;p->y=(int32_t)((uint32_t)((p->y>>2)+(p->vy>>6))*4u)|(p->y&3);p->z+=p->vz;
  if(!p->life){p->x=0;continue;}p->life--;if((p->vy&7)<7)p->vy++;
 }
}
/* Original PS1 rain uses an unpacked Y coordinate (PC rain packs Y << 2). */
static void tr3_ps1_rain_tick(Tr3RainDrop drops[256],uint32_t *seed,const int lara[3],const int camera[3],const int wind[2],Tr3RainOutside outside,void *user,int *room){
 int born=0;
 for(int i=0;i<256;i++){
  Tr3RainDrop *p=drops+i;
  if(!p->x && born<8){
   born++;int y=lara[1]-1024-(int)(tr3_rain_random(seed)&2047),radius=tr3_rain_random(seed)&4095,angle=tr3_rain_random(seed)&8190;
   p->x=lara[0]+((tr3_ps1_particle_trig[angle]*radius)>>12);p->y=y;p->z=lara[2]+((tr3_ps1_particle_trig[angle+1]*radius)>>12);
   if(outside(user,p->x,p->y,p->z,room)<0){p->x=0;continue;}
   p->vx=(int8_t)((tr3_rain_random(seed)&7)-4);p->vy=(uint8_t)((tr3_rain_random(seed)&7)+16);p->vz=(int8_t)((tr3_rain_random(seed)&7)-4);p->life=(uint8_t)(88-2*p->vy);
  }
  if(!p->x)continue;
  int result=outside(user,p->x,p->y,p->z,room);
  if(result==-2 || result==-4 || result==2 || p->life>240 || abs(camera[0]-p->x)>6000 || abs(camera[2]-p->z)>6000){p->x=0;continue;}
  p->x+=p->vx+4*wind[0];p->y+=p->vy*8;p->z+=p->vz+4*wind[1];
  unsigned r=tr3_rain_random(seed);int a=r&3,b=(r>>2)&3;
  if(a!=3){int v=p->vx+a-1;p->vx=(int8_t)(v< -4?-4:v>4?4:v);}
  if(b!=3){int v=p->vz+b-1;p->vz=(int8_t)(v< -4?-4:v>4?4:v);}
  p->life=(uint8_t)(p->life-2);if(p->life>240)p->x=0;
 }
}
static int tr3_ps1_debris_colour(const Tr3RainDrop *p){return (p->vy&7)<7?(p->vy&7)*8:p->life>=19?64:p->life*4;}
static void tr3_ps1_footprint_add(Tr3Footprint marks[32],unsigned *cursor,const int point[3],int yaw){
 marks[*cursor&31]=(Tr3Footprint){point[0],point[1],point[2],(int16_t)yaw,512};*cursor=(*cursor+1)&31;
}
static void tr3_ps1_footprints_tick(Tr3Footprint marks[32]){for(int i=0;i<32;i++)if(marks[i].life)marks[i].life--;}
static int tr3_ps1_footprint_colour(const Tr3Footprint *p){return p->life>=29?112:p->life*4;}
#endif
