#include "tr3_vulture.h"
/* BirdControl 4114e0; vulture object 29, violent=0. */
static void world_vulture_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,p->object);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 int turn=0;
 if(p->health<=0){
  if(p->state==4){if(p->y>p->floor){p->gravity=0;p->y=p->floor;p->fall=0;p->goal=5;}p->pitch=0;}
  else if(p->state==5){p->pitch=0;p->y=p->floor;}
  else{p->animation=tr3_u16(model+16)+(p->object==27?1:8);p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->gravity=1;p->state=4;p->speed=p->pitch=0;}
 }else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z),ez=8192;
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={h->x,h->y,h->z,h->yaw,eb,h->health,0};
  int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  Tr3HomeItem lara={.animation=h->animation,.frame=h->frame};int top=h->water?0:creature_frame_top(h->level,&lara);
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,8192,ez,&w->control_random,c->target,0,0,c->alerted,distance,top);
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],546);
  Tr3Vulture v={p->state,p->goal,p->required,c->flags,c->mood,angle> -16384 && angle<16384,distance,p->touch,p->y,p->floor,0};
  tr3_vulture_decide(&v);p->goal=v.goal;p->required=v.required;c->flags=v.flags;p->y=v.y;
  if(v.damage){h->health=(int16_t)(h->health-v.damage);h->hit=1;if(p->object==27)creature_blood(h,p,14,2,10,60);else creature_blood(h,p,6,15,46,21);}
 }
 creature_move(h,c,turn);
 if(p->status==2){p->health=-16384;p->flags|=0x100;}
}
