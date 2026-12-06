#include "tr3_antarctica_emitter.h"
static void world_antarctica_spark(Tr3Home *h,int x,int y,int z,int vx,int vy,int vz,int fx){
 HomeWorld *w=h->level->home_world;int sprite=0;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)sprite=tr3_i16(q+6);}
 Tr3Spark s;tr3_antarctica_emitter_spark(&s,&w->control_random,x,y,z,vx,vy,vz,fx,sprite);if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
/* Emitter 4140a0 creates a saved FX record, then four gas particles. */
static void world_antarctica_emit(Tr3Home *h,Tr3HomeItem *p,int speed){
 HomeWorld *w=h->level->home_world;int id=tr3_effect_slot_create(&w->effects);if(id<0)return;
 int point[3],far[3],angles[2];creature_point(h,p,10,0,48,140,point);creature_point(h,p,10,0,96,1120,far);gun_angles(far[0]-point[0],far[1]-point[1],far[2]-point[2],angles);
 Tr3GunShell *b=w->shells+id;memset(b,0,sizeof *b);w->effects.object[id]=b->object=307;b->x=point[0];b->y=point[1];b->z=point[2];b->room=p->room;b->pitch=angles[1];b->yaw=angles[0];b->speed=(int16_t)(speed*4);b->bounces=20;b->direction=1;
 world_antarctica_spark(h,0,0,0,0,0,0,id);
 for(int i=0;i<3;i++){int v=i==2?speed*2:tr3_nav_random(&w->control_random)%(speed*4)+32,horizontal=(v*sine(b->pitch+16384))>>14;
  int vx=(horizontal*sine(b->yaw))>>14,vy=-((v*sine(b->pitch))>>14),vz=(horizontal*sine(b->yaw+16384))>>14;
  world_antarctica_spark(h,b->x,b->y,b->z,vx*32,vy*32,vz*32,i==2?-2:-1);
 }
}
/* Animated emitter controller 413ff0. The owned executable sets FX flag1=1. */
static void world_antarctica_emitter(Tr3Home *h,Tr3HomeItem *p){
 if(p->status!=1)return;const uint8_t *a=h->level->animations.data+32*p->animation;int first=tr3_i16(a+16),last=tr3_i16(a+18);
 if(p->frame>=first+1 && p->frame<=last-8){int speed=p->frame-first+1;if(speed>24){speed=last-p->frame-8;if(!speed)speed=1;else if(speed>24)speed=(tr3_nav_random(&((HomeWorld*)h->level->home_world)->control_random)&15)+8;}world_antarctica_emit(h,p,speed?speed:1);}
 world_animate(h->level,p);
}
