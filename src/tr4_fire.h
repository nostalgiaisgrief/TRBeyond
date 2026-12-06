#ifndef TR4_FIRE_H
#define TR4_FIRE_H
#include <stdint.h>
#include <string.h>
/* Byte layout and arithmetic verified against the supplied tomb4.exe. */
typedef struct {int16_t position[3],velocity[3],gravity,rotation;uint16_t flags;uint8_t size_start,size_end,size,friction,pad,sprite;int8_t rotation_add,max_y;uint8_t active,source[3],destination[3],color[3],fade,black,life_start,life;} Tr4FireParticle;
typedef struct {Tr4FireParticle fire_particles[20];int fire_cursor;uint32_t random;} Tr4Fire;
static int tr4_fire_random(Tr4Fire *w){w->random=w->random*0x41c64e6du+0x3039u;return (w->random>>10)&32767;}
/* 4145b6 and 41470e: title trigger-zero fire light parameters. */
static void tr4_fire_light(Tr4Fire *w,int object,int *red,int *green,int *radius){
 *red=(tr4_fire_random(w)&63)+192;*green=(tr4_fire_random(w)&31)+96;
 *radius=object==143?16-(tr4_fire_random(w)&1):10;
}
/* Shared 20-particle fire template: 437e60..4384e8. */
_Static_assert(sizeof(Tr4FireParticle)==40,"fire particle layout");
static Tr4FireParticle *fire_allocate(Tr4Fire *w){
 int at=w->fire_cursor,best=0,life=4095;
 for(int j=0;j<20;j++){
  Tr4FireParticle *p=&w->fire_particles[at];if(!p->active){w->fire_cursor=at+1<20?at+1:1;return p;}
  if(p->life<life){life=p->life;best=at;}at=at==19?1:at+1;
 }w->fire_cursor=best+1<20?best+1:1;return &w->fire_particles[best];
}
static void fire_rotation(Tr4Fire *w,Tr4FireParticle *p){
 if(tr4_fire_random(w)&1){p->flags=16;p->rotation=(int16_t)(tr4_fire_random(w)&4095);int negative=tr4_fire_random(w)&1;p->rotation_add=(int8_t)(negative?-16-(tr4_fire_random(w)&15):16+(tr4_fire_random(w)&15));}
 else p->flags=0;
}
static void fire_smoke(Tr4Fire *w){ /* 438180 */
 Tr4FireParticle *p=fire_allocate(w);p->active=1;memset(p->source,0,3);memset(p->destination,32,3);
 p->fade=(uint8_t)((tr4_fire_random(w)&7)+32);p->black=16;p->life=p->life_start=(uint8_t)((tr4_fire_random(w)&15)+57);
 p->position[0]=(int16_t)((tr4_fire_random(w)&15)-8);p->position[1]=(int16_t)(-256-(tr4_fire_random(w)&127));p->position[2]=(int16_t)((tr4_fire_random(w)&15)-8);
 p->velocity[0]=(int16_t)((tr4_fire_random(w)&255)-128);p->velocity[1]=(int16_t)(-16-(tr4_fire_random(w)&15));p->velocity[2]=(int16_t)((tr4_fire_random(w)&255)-128);p->friction=4;
 fire_rotation(w,p);p->gravity=(int16_t)(-16-(tr4_fire_random(w)&15));p->max_y=(int8_t)(-8-(tr4_fire_random(w)&7));p->size_end=(uint8_t)((tr4_fire_random(w)&127)+128);p->size_start=p->size=p->size_end>>2;
}
static void fire_flame(Tr4Fire *w){ /* 4382c0 */
 Tr4FireParticle *p=fire_allocate(w);p->active=1;p->source[0]=255;p->source[1]=(uint8_t)((tr4_fire_random(w)&31)+48);p->source[2]=48;
 p->destination[0]=(uint8_t)((tr4_fire_random(w)&63)-64);p->destination[1]=(uint8_t)((tr4_fire_random(w)&63)+128);p->destination[2]=32;
 p->fade=(uint8_t)((tr4_fire_random(w)&3)+8);p->black=8;p->life=p->life_start=(uint8_t)((tr4_fire_random(w)&7)+32);
 p->position[0]=(int16_t)((tr4_fire_random(w)&31)*4-64);p->position[1]=0;p->position[2]=(int16_t)((tr4_fire_random(w)&31)*4-64);
 p->velocity[0]=(int16_t)((tr4_fire_random(w)&255)*2-256);p->velocity[1]=(int16_t)(-16-(tr4_fire_random(w)&15));p->velocity[2]=(int16_t)((tr4_fire_random(w)&255)*2-256);p->friction=5;
 p->gravity=(int16_t)(-32-(tr4_fire_random(w)&31));p->max_y=(int8_t)(-16-(tr4_fire_random(w)&7));fire_rotation(w,p);
 p->size_start=p->size=(uint8_t)((tr4_fire_random(w)&31)+128);p->size_end=p->size>>4;
}
static void fire_base(Tr4Fire *w){ /* 438420 */
 Tr4FireParticle *p=&w->fire_particles[0];p->active=1;p->source[0]=p->destination[0]=(uint8_t)((tr4_fire_random(w)&63)-64);p->source[1]=p->destination[1]=(uint8_t)((tr4_fire_random(w)&63)+96);p->source[2]=p->destination[2]=64;
 p->fade=1;p->black=0;p->life=p->life_start=8;p->position[0]=(int16_t)((tr4_fire_random(w)&7)-4);p->position[1]=0;p->position[2]=(int16_t)((tr4_fire_random(w)&7)-4);
 memset(p->velocity,0,sizeof p->velocity);p->gravity=p->flags=0;p->friction=0;p->max_y=0;p->size=p->size_start=p->size_end=(uint8_t)((tr4_fire_random(w)&31)+128);
}
void tr4_fire_tick(Tr4Fire *w,unsigned phase){
 fire_base(w);if(!(phase&15)){fire_flame(w);if(!(phase&31))fire_smoke(w);}
 for(int j=0;j<20;j++){
  Tr4FireParticle *p=&w->fire_particles[j];if(!p->active)continue;p->life--;if(!p->life){p->active=0;continue;}
  int age=p->life_start-p->life;
  if(age<p->fade){int t=(age<<16)/p->fade;for(int k=0;k<3;k++)p->color[k]=(uint8_t)(p->source[k]+(((p->destination[k]-p->source[k])*t)>>16));}
  else if(p->life<p->black){int t=((p->life-p->black)*65536)/p->black+65536;for(int k=0;k<3;k++)p->color[k]=(uint8_t)(p->destination[k]*t>>16);if(p->color[0]<8&&p->color[1]<8&&p->color[2]<8){p->active=0;continue;}}
  else memcpy(p->color,p->destination,3);
  if(p->flags&16)p->rotation=(int16_t)((p->rotation+p->rotation_add)&4095);
  p->sprite=(uint8_t)((p->color[0]<24&&p->color[1]<24&&p->color[2]<24)?2:(p->color[0]<80&&p->color[1]<80&&p->color[2]<80)?1:0);
  int t=(age<<16)/p->life_start;p->velocity[1]=(int16_t)(p->velocity[1]+p->gravity);
  if(p->max_y){int limit=p->max_y*32;if((p->velocity[1]<0&&p->velocity[1]<limit)||(p->velocity[1]>0&&p->velocity[1]>limit))p->velocity[1]=(int16_t)limit;}
  if(p->friction){p->velocity[0]=(int16_t)(p->velocity[0]-(p->velocity[0]>>p->friction));p->velocity[2]=(int16_t)(p->velocity[2]-(p->velocity[2]>>p->friction));}
  for(int k=0;k<3;k++)p->position[k]=(int16_t)(p->position[k]+(p->velocity[k]>>5));p->size=(uint8_t)(p->size_start+(((p->size_end-p->size_start)*t)>>16));
 }
}

#endif
