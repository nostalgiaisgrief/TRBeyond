#include "tr3_rat.h"
static void world_rat_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,23);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;p->status=1;int turn=0,head=0;
 if(p->health<=0){if(p->state!=6){p->animation=tr3_u16(model+16)+9;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=6;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z);
  int zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14)-((50*sine(p->yaw))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14)-((50*sine(p->yaw+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;head=ahead?angle:0;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={h->x,h->y,h->z,h->yaw,eb,h->health,0};
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,0,0,c->alerted,0,0);
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],1092);
  Tr3Rat r={p->state,p->goal,p->required,c->max_turn,c->mood,ahead,distance,p->touch,0,w->control_random};tr3_rat_decide(&r);p->goal=r.goal;p->required=r.required;c->max_turn=r.max_turn;w->control_random=r.random;
  if(r.damage){h->health=(int16_t)(h->health-r.damage);h->hit=1;creature_blood(h,p,2,0,0,57);}
 }
 coastal_joint_step(&c->head,head);creature_move(h,c,turn);
}
