#include "tr3_raptor.h"
/* RaptorControl 461040: nearest occupied LOT actor, occasional raptor rivalry,
   Lara distance tie preference, then violent CreatureMood and animation. */
static void world_raptor_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,288);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 int turn=0,head=0,tail=0,tilt=0;
 if(p->health<=0){
  if(p->state!=5){p->animation=tr3_u16(model+16)+(tr3_nav_random(&w->control_random)>16384?9:10);p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=5;}
 }else{
  if(c->enemy==-2 || !(tr3_nav_random(&w->control_random)&127)){
   int best=INT32_MAX,chosen=-1;
   for(int i=0;i<5;i++){int n=w->lot_slots[i]-1;if(n<0 || w->creatures[n].index==index)continue;
    int j=w->creatures[n].index;if(j<0)continue;Tr3HomeItem *q=w->items+j;
    int dx=(q->x-p->x)>>6,dy=(q->y-p->y)>>6,dz=(q->z-p->z)>>6,d=dx*dx+dy*dy+dz*dz;
    if(d<best && p->health>0){best=d;chosen=j;}
   }
   if(chosen>=0 && (w->items[chosen].object!=288 || (tr3_nav_random(&w->control_random)<1024 && best<0x400000)))c->enemy=chosen;
   int dx=(h->x-p->x)>>6,dy=(h->y-p->y)>>6,dz=(h->z-p->z)>>6;if(dx*dx+dy*dy+dz*dz<=best)c->enemy=-1;
  }
  p->box=creature_box(h->level,p->room,p->x,p->z);
  /* GetAITarget's pickup-search fallback belongs only to monkeys. */
  if(c->ai&~8)monkey_target(h,c);
  if(c->enemy==-2)c->enemy=-1;
  Tr3HomeItem lara={.object=0,.x=h->x,.y=h->y,.z=h->z,.yaw=h->yaw,.room=h->room,.health=h->health,.speed=h->speed};
  Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw;
  int dx=q->x-p->x+((14*q->speed*sine(move))>>14)-((600*sine(p->yaw))>>14),dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14)-((600*sine(p->yaw+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384;
  int distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  int eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,0,1,c->alerted,0,0);
  if(!c->mood)c->max_turn=(int16_t)c->max_turn>>1;
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);head=ahead?angle>>1:0;tail=-6*turn;
  Tr3Raptor t={.state=p->state,.goal=p->goal,.required=p->required,.max_turn=c->max_turn,.flags=c->flags,.mood=c->mood,.ahead=ahead,.bite=ahead && q->health>0 && abs(q->y-p->y)<=512,.distance=distance,.touch=p->touch,.hit=p->hit,.targeted=w->pistols.target==index,.enemy_lara=q==&lara,.enemy_present=1,.enemy_object=q->object,.enemy_health=q->health,.near_enemy=abs(q->x-p->x)<512 && abs(q->y-p->y)<512 && abs(q->z-p->z)<512,.turn=turn,.random=w->control_random};
  tr3_raptor_decide(&t);p->goal=t.goal;p->required=t.required;c->max_turn=t.max_turn;c->flags=t.flags;w->control_random=t.random;tilt=t.tilt;
  if(t.damage){if(q==&lara){h->health=(int16_t)(h->health-t.damage);h->hit=1;}else{q->health=(int16_t)(q->health-t.damage);q->hit=1;}}
  if(t.blood)creature_blood(h,p,22,0,66,318);
 }
 int delta=(int16_t)(tilt*4-p->roll);p->roll=(int16_t)(p->roll+(delta>546?546:delta< -546?-546:delta));
 delta=(int16_t)(head-c->head);c->head=(int16_t)(c->head+(delta>910?910:delta< -910?-910:delta));c->head=bounded(c->head,-12288,12288);
 delta=(int16_t)(tail-p->item_flags[0]);p->item_flags[0]=(int16_t)(p->item_flags[0]+(delta>910?910:delta< -910?-910:delta));p->item_flags[0]=bounded(p->item_flags[0],-12288,12288);
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;}
}
