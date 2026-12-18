#ifndef TR3_BATS_H
#define TR3_BATS_H
#include <stdint.h>
#include "../../effects/tr3_particle_trig.h"
typedef struct {int32_t x,y,z;int16_t angle,speed;uint8_t phase,flags,life,pad;} Tr3Bat;
/* TriggerBats 42d570 and UpdateBats 42d3d0. The original replaces its
   entire 32-bat pool on each emitter, rather than allocating individual bats. */
static inline void tr3_bats_create(Tr3Bat bats[32],int x,int y,int z,int angle,uint32_t *seed,int (*random)(uint32_t *)){
 for(int i=0;i<32;i++){Tr3Bat *b=bats+i;b->x=x+(random(seed)&511)-256;b->y=y-(random(seed)&255)+256;b->z=z+(random(seed)&511)-256;
  b->angle=(angle-1024+(random(seed)&127)-64)&4095;b->speed=(random(seed)&31)+64;b->phase=random(seed)&63;b->flags|=1;b->life=(random(seed)&7)+144;}
}
static inline unsigned tr3_bats_tick(Tr3Bat bats[32],unsigned tick,uint32_t *seed,int (*random)(uint32_t *),void (*sound)(void *,const Tr3Bat *),void *user){
 unsigned sounds=0;for(int i=0;i<32;i++){Tr3Bat *b=bats+i;if(!(b->flags&1))continue;
  if(!(i&3) && !(random(seed)&7)){sounds|=1u<<i;if(sound)sound(user,b);}
  b->x-=(b->speed*tr3_particle_trig[2*b->angle+1])>>14;b->y-=random(seed)&3;b->z+=(b->speed*tr3_particle_trig[2*b->angle])>>14;b->phase=(b->phase+11)&63;
  if(b->life<128){b->y-=4+(i>>1);if(!(random(seed)&3)){b->angle=(b->angle+(random(seed)&255)-128)&4095;b->speed=(int16_t)(b->speed+(random(seed)&3));}}
  b->speed=(int16_t)(b->speed+12);if(b->speed>300)b->speed=300;if(b->life && (tick&4) && !--b->life)b->flags=0;
 }return sounds;
}
#endif
