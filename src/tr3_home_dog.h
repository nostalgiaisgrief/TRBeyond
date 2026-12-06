#include "tr3_dog.h"
static void world_dog_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,p->object);if(!model || (!c->enabled && !creature_enable_jungle(h,c,0)))return;
 if(p->status==3)p->status=1;int turn=0,head=0,pitch=0;
 if(p->health<=0){if(p->state!=11){const int deaths[]={20,21,22,20};p->animation=tr3_u16(model+16)+deaths[tr3_nav_random(&w->control_random)&3];p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=11;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);if(c->ai)monkey_target(h,c);else c->enemy=-1;
  Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;lara.room=h->room;Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw;
  int dx=q->x-p->x+((14*q->speed*sine(move))>>14)-((300*sine(p->yaw))>>14),dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14)-((300*sine(p->yaw+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  int dy=p->y-q->y,ax=abs(dx),az=abs(dz);if(q==&lara && (h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85))dy-=384;
  head=ahead?angle:0;pitch=ahead?(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy):0;
  int eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,0,1,c->alerted,distance,0);
  if(!c->mood)c->max_turn>>=1;turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  int lx=h->x-p->x,lz=h->z-p->z,ld=q==&lara?distance:(int32_t)((uint32_t)lx*lx+(uint32_t)lz*lz);
  if(c->hurt || (ld<0x900000 && !(c->ai&8))){creature_alert_same_type(w,p->object);c->ai&=~8;}
  Tr3Dog d={.state=p->state,.goal=p->goal,.required=p->required,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ai=c->ai,.ahead=ahead,.bite=creature_bite(ahead,q->health,p->y,q->y),.distance=distance,.touch=p->touch,.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.hit=p->hit,.targeted=w->pistols.target==index,.head=head,.pitch=pitch,.guard=c->head,.random=w->control_random};
  tr3_dog_decide(&d);p->goal=d.goal;p->required=d.required;c->flags=d.flags;c->max_turn=d.max_turn;c->head=d.guard;w->control_random=d.random;head=d.head;pitch=d.pitch;
  if(d.damage){creature_blood(h,p,3,0,0,100);h->health=(int16_t)(h->health-d.damage);h->hit=1;}
 }
 int roll=(int16_t)-p->roll;p->roll=(int16_t)(p->roll+bounded(roll,-546,546));coastal_joint_step(p->item_flags,head);coastal_joint_step(p->item_flags+1,pitch);creature_move(h,c,turn);
}
