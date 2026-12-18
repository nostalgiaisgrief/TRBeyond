#ifndef TR3_DEATH_H
#define TR3_DEATH_H
/* Owned TOMBPC.DAT opcode 17 and LaraControl 44cd81. */
static inline int tr3_death_height(int level){return level==9?1792:level==12?5120:level==20?10000:0;}
static inline int tr3_death_floor(int floor,int height){return height && floor==height?16384:floor;}
/* ControlPhase 420066: input is ignored through tick 60. */
static inline int tr3_death_ready(int ticks,unsigned input){return ticks>300 || (ticks>60 && input);}
/* LaraControl 44cd3a: hidden/disintegrated Lara advances twice as fast. */
static inline int tr3_death_tick(int ticks,int health,int y,int height,int removed){
 if(health<=0)return ticks+1+!!removed;
 return height && y>=height?270:0;
}
#endif
