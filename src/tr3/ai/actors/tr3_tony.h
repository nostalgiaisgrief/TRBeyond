/* Owned TonyBossControl 46ba60: state decisions, independent of presentation. */
#ifndef TR3_TONY_H
#define TR3_TONY_H
#include <stdint.h>
typedef struct {int16_t x,y,z,pad;uint8_t fade[4];uint32_t colour;} Tr3TonyShield;
typedef struct {int16_t on,life,speed,radius,xrot,zrot;int x,y,z;uint8_t vertices[128];} Tr3TonyRing;
typedef struct {int explode,dropped,dead,rings,phase,artefact;Tr3TonyShield shield[40];Tr3TonyRing ring[6];int radius[5],height[5];} Tr3Tony;
typedef struct {int state,goal,stage,alternate,max_turn,health,frame,in_range,phase,explode,head,pitch;unsigned fire;} Tr3TonyDecision;
static inline void tr3_tony_decide(Tr3TonyDecision *t){
 t->fire=0;if(t->stage!=2)t->health=100;
 if(!t->stage && t->in_range)t->stage=1;
 switch(t->state){
 case 0:t->max_turn=0;if(t->goal!=1 && t->stage)t->goal=1;break;
 case 1:t->max_turn=t->frame>16?364:0;break;
 case 2:t->max_turn=364;if(!t->explode){
  if(t->goal!=5 && t->stage!=2){t->goal=5;t->max_turn=0;}
  if(t->goal!=4 && t->stage==2 && !(t->phase&255) && !t->alternate){t->goal=4;t->alternate=1;}
  if(t->goal!=3 && t->goal!=4 && t->stage==2 && !(t->phase&255) && t->alternate==1){t->goal=3;t->alternate=0;}
 }break;
 case 3:t->max_turn=182;if(t->frame==28)t->fire=4;break;
 case 4:t->max_turn=0;if(t->frame==40)t->fire=3;break;
 case 5:t->max_turn=0;if(t->frame==56){t->stage=2;t->explode=1;}break;
 }
 if(t->state<2 || t->state>4)t->head=t->pitch=0;
}
#endif
