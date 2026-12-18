#include "tr3_trex.h"
/* Owned TyrannosaurControl 46fd80, GetNearByRooms 41e560 and
   CreatureKill 416840. Nearby rooms are sampled at four corners, in order. */
static void world_trex_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,287);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;int turn=0;
 if(p->health<=0)p->goal=p->state==1?5:1;
 else{
  int rooms[5]={p->room},count=1;static const int corners[4][2]={{1,1},{-1,1},{1,-1},{-1,-1}};
  for(int k=0;k<4;k++){int room=p->room;creature_sector(h,&room,p->x+4096*corners[k][0],p->y,p->z+4096*corners[k][1]);int i=0;while(i<count && rooms[i]!=room)i++;if(i==count)rooms[count++]=room;}
  c->enemy=-2;int best=INT32_MAX;
  for(int ri=0;ri<count;ri++)for(unsigned before=UINT32_MAX;;){
   Tr3HomeItem *q=NULL;for(unsigned i=0;i<w->count;i++){Tr3HomeItem *v=w->items+i;if(v->room==rooms[ri] && v->room_order<before && (!q || v->room_order>q->room_order))q=v;}if(!q)break;before=q->room_order;
   if((q->object!=179 && q->object!=288) || !q->health || q->status!=1)continue;
   int dx=(q->x-p->x)>>6,dy=(q->y-p->y)>>6,dz=(q->z-p->z)>>6,d=dx*dx+dy*dy+dz*dz;if(d<best){best=d;c->enemy=(int)(q-w->items);}
  }
  if(c->hurt || c->enemy==-2)c->enemy=-1;
  Tr3HomeItem lara={.object=0,.x=h->x,.y=h->y,.z=h->z,.yaw=h->yaw,.room=h->room,.health=h->health,.speed=h->speed};Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw;
  int dx=q->x-p->x+((14*q->speed*sine(move))>>14)-((1800*sine(p->yaw))>>14),dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14)-((1800*sine(p->yaw+16384))>>14);
  int yaw=tr3_angle(dz,dx),angle=(int16_t)(yaw-p->yaw),ahead=angle> -16384 && angle<16384,bite=ahead && q->health>0 && abs(q->y-p->y)<=512,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,!p->item_flags[0] && !p->item_flags[1] && q==&lara?-1:0,1,c->alerted,distance,0);
  if(!c->mood)c->max_turn=(int16_t)c->max_turn>>1;turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  if(p->touch)h->health=(int16_t)(h->health-(p->state==3?10:1));
  int facing=(int16_t)(yaw-q->yaw-32768);c->flags=(c->mood!=2 && !ahead && facing> -16384 && facing<16384) || (distance>0x225510 && distance<0x1000000 && bite);
  if(w->gun_type!=9 && (h->state==2 || h->state==71) && h->goal==h->state && !p->hit){if(p->item_flags[0]>0)p->item_flags[0]--;}
  else{p->item_flags[0]=120;p->item_flags[1]=3;}
  int near=abs(q->z-((1800*sine(p->yaw+16384))>>14)-p->z)<0x718e4 && abs(q->y-p->y)<=0x718e4 && abs(q->x-((1800*sine(p->yaw))>>14)-p->x)<0x718e4;
  Tr3Trex t={.state=p->state,.goal=p->goal,.required=p->required,.max_turn=c->max_turn,.flags=c->flags,.mood=c->mood,.ahead=ahead,.bite=bite,.distance=distance,.touch=p->touch,.hit=p->hit,.targeted=w->pistols.target==index,.quiet=p->item_flags[0],.interest=p->item_flags[1],.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.enemy_lara=q==&lara,.enemy_present=1,.enemy_object=q->object,.enemy_near=near,.random=w->control_random};
  tr3_trex_decide(&t);p->goal=t.goal;p->required=t.required;p->item_flags[1]=t.interest;c->max_turn=t.max_turn;w->control_random=t.random;
  if(t.damage){if(q==&lara){h->health=(int16_t)(h->health-t.damage);h->hit=1;}else{q->health=(int16_t)(q->health-t.damage);q->hit=1;}}
  if(t.consume)q->health=0;if(t.blood)creature_blood(h,p,13,0,32,64);
  if(t.kill_lara){
   p->animation=tr3_u16(model+16)+11;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=8;
   const uint8_t *extra=tr3_model(h->level,13);if(extra){set_anim(h,tr3_u16(extra+16),-1);h->state=0;h->goal=6;h->x=p->x;h->y=p->y;h->z=p->z;h->yaw=p->yaw;h->pitch=p->pitch;h->roll=p->roll;h->room=p->room;h->speed=h->fall=h->gravity=0;advance(h);h->health=h->air=-1;h->hands_busy=1;w->shiva_lara_extra=1;w->pistols.status=1;w->gun_type=0;}
  }
 }
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;}
}
