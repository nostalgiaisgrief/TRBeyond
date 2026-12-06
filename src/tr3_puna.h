#ifndef TR3_PUNA_H
#define TR3_PUNA_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static inline int tr3_puna_random(uint32_t *s){*s=*s*0x41c64e6du+12345;return (*s>>10)&32767;}
typedef struct {int charge,wobble,started,attack,shots,lizard,shield,shield_hit,turn_sound,target[3],lights[3][3],lizard_index,lizard_room;int16_t noise[32][6];int beam_count,beam_segments[20],beam[20][25][2][3];uint32_t beam_colour[20][25][2]; } Tr3Puna;
/* Owned 470fcc..471250. Inputs are the original AI angle and Lara joint 0,
   not the centre of Lara's collision cylinder. */
typedef struct {
 int state,goal,max_turn,yaw,angle,ahead,lara_health,lara_x,lara_z;
 int charge,attack,shots,started,lizard,shield,shield_hit;
 int target[3],lara_joint[3],head;
} Tr3PunaDecision;
static inline void tr3_puna_decide(Tr3PunaDecision *p){
 if(p->state==2){p->max_turn=0;p->charge+=p->charge<64?2:3;p->head=0;return;}
 if(p->state==1){p->max_turn=0;p->charge+=3;p->attack=0;p->head=0;return;}
 if(p->state)return;
 p->charge=0;if(p->goal!=1 && p->goal!=2)p->shield=1;
 p->head=p->lizard && p->ahead?p->angle:0;
 p->max_turn=p->started && !p->lizard?546:0;
 if(p->goal!=1 && p->angle> -128 && p->angle<128 && p->lara_health>0 && p->shots<4 && !p->lizard && !p->shield_hit){
  for(int i=0;i<3;i++)p->target[i]=p->lara_joint[i];
  p->goal=1;p->max_turn=0;p->shots++;p->shield=0;return;
 }
 if(p->goal==2 || p->shots<4 || p->lara_health<=0)return;
 p->max_turn=0;
 if(!p->attack){
  int32_t x=p->lara_x-61952,z1=p->lara_z-62976,z2=p->lara_z-52736;
  int32_t d1=(int32_t)((uint32_t)x*x+(uint32_t)z1*z1),d2=(int32_t)((uint32_t)x*x+(uint32_t)z2*z2);
  p->attack=d1<=d2?2:1;
 }
 int angle=p->attack==1?57344:40960,delta=angle-(uint16_t)p->yaw;
 if(delta> -182 && delta<182){
  p->yaw=(int16_t)angle;
  if(!p->shield_hit){p->goal=2;p->target[0]=61952;p->target[1]=-5376;p->target[2]=p->attack==1?62976:52736;p->max_turn=0;p->shots=0;p->shield=0;}
 }else p->yaw=(int16_t)(p->yaw+(delta>>4));
}
/* LaraOnLOS 44f580: tests the two major-axis bounding planes, with
   the original quadrant-based X/Z bounds exchange and strict Y limits. */
static inline int tr3_puna_ray(const int from[3],const int to[3],const int lara[3],int yaw,const int bounds[6]){
 int dx=to[0]-from[0],dy=to[1]-from[1],dz=to[2]-from[2],swap=((yaw+8192)&16384)!=0;
 int xb=swap?4:0,zb=swap?0:4,axis=abs(dz)>abs(dx)?2:0,other=axis?0:2,major=axis?dz:dx,minor=axis?dx:dz,flags=0;
 if(!major)return 0;
 for(int i=0;i<2;i++){int d=lara[axis]-from[axis]+bounds[(axis?zb:xb)+i];if((d^major)<0)continue;
  int y=(int32_t)((uint32_t)d*dy)/major;if(y<=lara[1]-from[1]+bounds[2] || y>=lara[1]-from[1]+bounds[3])continue;
  int q=(int32_t)((uint32_t)d*minor)/major,low=lara[other]-from[other]+bounds[axis?xb:zb],high=lara[other]-from[other]+bounds[(axis?xb:zb)+1];
  if(q<low)flags|=1;else if(q>high)flags|=2;else return 1;
 }return flags==3;
}
static inline void tr3_puna_noise(int16_t points[32][6],uint32_t *seed){
 for(int i=0;i<32;i++){int16_t *p=points[i];int bits=tr3_puna_random(seed),reset=(abs(p[0])>256 && abs(p[1])>256 && abs(p[2])>256);
  for(int k=0;k<3;k++)if(p[k]>384 || p[k]<-128)reset=1;if(reset)memset(p,0,12);
  for(int k=0;k<3;k++){int v=p[k+3];if(!v){v=(tr3_puna_random(seed)&3)+1;if(bits&(1<<k))v=-v;}else v+=v<0?-(k==2?1:2):(k==2?1:2);p[k+3]=(int16_t)v;p[k]=(int16_t)(p[k]+v);}
 }
}
#endif
