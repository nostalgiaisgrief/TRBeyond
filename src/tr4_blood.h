#ifndef TR4_BLOOD_H
#define TR4_BLOOD_H
#include <stdint.h>
/* 438d20, 438d90 and 438f00; original 36-byte blood particle. */
typedef struct {
 int32_t position[3];int16_t velocity[3],gravity,rotation;
 uint8_t size_start,size_end,size,friction;int8_t rotation_add;
 uint8_t active,source,destination,color,fade,black;int8_t life_start,life;uint8_t pad;
} Tr4BloodParticle;
typedef struct {Tr4BloodParticle particles[32];unsigned cursor;} Tr4Blood;
_Static_assert(sizeof(Tr4BloodParticle)==36,"blood particle layout");
static inline int tr4_blood_random(uint32_t *seed){*seed=*seed*0x41c64e6du+0x3039u;return (*seed>>10)&32767;}
static inline Tr4BloodParticle *tr4_blood_allocate(Tr4Blood *b){
 unsigned at=b->cursor,best=0;int life=4095;
 for(int i=0;i<32;i++){
  Tr4BloodParticle *p=b->particles+at;
  if(!p->active){b->cursor=(at+1)&31;return p;}
  if(p->life<life){life=p->life;best=at;}at=(at+1)&31;
 }b->cursor=(best+1)&31;return b->particles+best;
}
static inline void tr4_blood_spawn(Tr4Blood *b,uint32_t *seed,const int16_t *trig,int x,int y,int z,int angle,int count){
 for(int i=0;i<count;i++){
  Tr4BloodParticle *p=tr4_blood_allocate(b);p->active=1;p->source=0;
  p->destination=(uint8_t)((tr4_blood_random(seed)&63)+48);p->fade=4;p->black=8;
  p->life=p->life_start=(int8_t)((tr4_blood_random(seed)&7)+24);
  p->position[0]=x+(tr4_blood_random(seed)&31)-16;
  p->position[1]=y+(tr4_blood_random(seed)&31)-16;
  p->position[2]=z+(tr4_blood_random(seed)&31)-16;
  int direction=tr4_blood_random(seed);if(angle!=-1)direction=(direction&31)+angle-16;direction&=4095;
  int speed=tr4_blood_random(seed)&15;
  p->velocity[2]=(int16_t)((trig[direction*2+1]*speed)>>7);
  p->velocity[0]=(int16_t)((-trig[direction*2]*speed)>>7);
  p->velocity[1]=(int16_t)(-128-(tr4_blood_random(seed)&255));p->friction=4;
  p->rotation=(int16_t)(tr4_blood_random(seed)&4095);
  int negative=tr4_blood_random(seed)&1;
  p->rotation_add=(int8_t)(negative?-64-(tr4_blood_random(seed)&63):64+(tr4_blood_random(seed)&63));
  p->gravity=(int16_t)((tr4_blood_random(seed)&31)+31);
  p->size_start=p->size=(uint8_t)((tr4_blood_random(seed)&7)+8);p->size_end=p->size>>2;
 }
}
static inline void tr4_blood_tick(Tr4Blood *b){
 for(int i=0;i<32;i++){
  Tr4BloodParticle *p=b->particles+i;if(!p->active)continue;
  if(--p->life<=0){p->active=0;continue;}
  int age=p->life_start-p->life;
  if(age<p->fade)p->color=(uint8_t)(p->source+(((age*65536/p->fade)*(p->destination-p->source))>>16));
  else if(p->life<p->black){
   p->color=(uint8_t)((((p->life-p->black)*65536/p->black+65536)*p->destination)>>16);
   if(p->color<8){p->active=0;continue;}
  }else p->color=p->destination;
  p->rotation=(int16_t)((p->rotation+p->rotation_add)&4095);
  p->velocity[1]=(int16_t)(p->velocity[1]+p->gravity);
  if(p->friction&15){p->velocity[0]-=p->velocity[0]>>(p->friction&15);p->velocity[2]-=p->velocity[2]>>(p->friction&15);}
  for(int k=0;k<3;k++)p->position[k]+=p->velocity[k]>>5;
  p->size=(uint8_t)(p->size_start+(((p->size_end-p->size_start)*(age*65536/p->life_start))>>16));
 }
}
/* 46d510: the title's dry-room blood event uses draw RNG for its origin. */
static inline void tr4_blood_title_event(Tr4Blood *b,uint32_t *control,uint32_t *draw,const int16_t *trig,int clip,int frame){
 if(clip!=30||frame<348||frame>358||!(frame&1))return;
 int y=(tr4_blood_random(draw)&511)-768;
 int x=6799-(tr4_blood_random(draw)&255);
 tr4_blood_spawn(b,control,trig,x,y,76209,-1,7);
}
#endif
