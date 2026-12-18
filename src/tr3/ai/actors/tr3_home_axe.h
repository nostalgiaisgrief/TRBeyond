#include "tr3_tribesman.h"
static void creature_blood(Tr3Home *h,const Tr3HomeItem *p,int joint,int x,int y,int z);
static void world_axe_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,20);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;
 if(p->status==3)p->status=1;
 int turn=0,head=0;p->age=0;
 if(p->health<=0){if(p->state!=9){p->animation=tr3_u16(model+16)+((p->state==1 || p->state==7)?21:20);p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=9;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z);
  int zone=tr3_nav_zone(h->level,&c->lot,((HomeWorld *)h->level->home_world)->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,((HomeWorld *)h->level->home_world)->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={h->x,h->y,h->z,h->yaw,eb,h->health,0};
  int move=h->motion_valid?h->motion_angle:h->yaw;
  int dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384;
  if(ahead)head=angle>>1;
  tr3_creature_mood_policy(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,c->hurt && (int64_t)dx*dx+(int64_t)dz*dz>0x900000 && abs(angle)<12288);
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  Tr3Axe t={.state=p->state,.goal=p->goal,.required=p->item_flags[0],.max_turn=c->max_turn,.flags=c->flags,.mood=c->mood,.targeted=w->pistols.target==index,.ahead=ahead,.bite=ahead && h->health>0 && abs(h->y-p->y)<=512,.distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz,.hit=p->hit,.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.turn=turn,.touch=p->touch,.random=w->control_random};
  tr3_axe_decide(&t);p->goal=t.goal;p->item_flags[0]=t.required;c->max_turn=t.max_turn;c->flags=t.flags;w->control_random=t.random;p->age=t.tilt;
  if(t.damage){h->health=(int16_t)(h->health-t.damage);h->hit=1;for(int i=0;i<t.damage;i+=8)creature_blood(h,p,13,0,16,265);world_sound(h,70,p->room,p->x,p->y,p->z,0);}
 }
 int delta=(int16_t)(p->age*4-p->roll);p->roll=(int16_t)(p->roll+(delta>546?546:delta< -546?-546:delta));
 delta=(int16_t)(head-c->head);c->head=(int16_t)(c->head+(delta>910?910:delta< -910?-910:delta));if(c->head>12288)c->head=12288;if(c->head< -12288)c->head=-12288;
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;}
}
