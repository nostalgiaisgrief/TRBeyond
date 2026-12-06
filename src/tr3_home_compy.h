#include "tr3_compy.h"
/* Owned CompyControl 41f750. The formerly reserved campaign word stores
   the shared fear counter (low 16 bits) and aggression latch (bit 16), so
   existing save layouts remain readable. Per-compy state uses item flags. */
static void world_compy_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,34);if(!model)return;
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 if(!p->item_flags[1]){
  Tr3HomeItem *marker=NULL;
  for(unsigned i=0;i<w->count;i++){Tr3HomeItem *q=w->items+i;if(q->room==p->room && q->object==354 && (!marker || q->room_order>marker->room_order))marker=q;}
  if(marker)p->item_flags[1]=(int)(marker-w->items);
 }
 int turn=0,head=0,tail=0;
 if(p->health<=0){
  if(p->state!=4){p->animation=tr3_u16(model+16)+6;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=4;}
 }else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z);
  int zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  int move=h->motion_valid?h->motion_angle:h->yaw;
  int dx=h->x-p->x+((14*h->speed*sine(move))>>14)-((50*sine(p->yaw))>>14);
  int dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14)-((50*sine(p->yaw+16384))>>14);
  int yaw=tr3_angle(dz,dx),enemy_facing=(int16_t)(yaw-h->yaw-32768),angle=(int16_t)(yaw-p->yaw);
  int distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  int ahead=angle> -16384 && angle<16384,marker=p->item_flags[1];
  if(!c->mood && marker>0 && (unsigned)marker<w->count){
   Tr3HomeItem *q=w->items+marker;dx=q->x-p->x;dz=q->z-p->z;
   distance=(int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz);angle=(int16_t)(tr3_angle(dz,dx)-p->yaw);ahead=angle> -16384 && angle<16384;
  }
  Tr3CompyPack pack={.fear=(int)(w->campaign_reserved&65535),.aggressive=(w->campaign_reserved>>16)&1,.delay=p->item_flags[0],.mood=c->mood,.age=p->timer,.index=index,.enemy_facing=enemy_facing,.lara_speed=h->speed,.lara_state=h->state,.hit=p->hit,.zones_equal=zone==ez,.random=w->control_random};
  tr3_compy_pack(&pack);p->item_flags[0]=pack.delay;p->timer=pack.age;c->mood=pack.mood;
  w->campaign_reserved=(unsigned)pack.fear|((unsigned)pack.aggressive<<16);w->control_random=pack.random;
  int spread=(index&7)*512-1792;
  if(c->mood==1){c->target[0]=h->x+((1024*sine(p->yaw+spread))>>14);c->target[1]=h->y;c->target[2]=h->z+((1024*sine(p->yaw+spread+16384))>>14);}
  else if(c->mood==2 || c->mood==3){
   c->target[0]=p->x+((1024*sine(angle+spread+32768))>>14);c->target[2]=p->z+((1024*sine(angle+spread+49152))>>14);
   int room=p->room;creature_sector(h,&room,c->target[0],p->y,c->target[2]);int box=creature_box(h->level,room,c->target[0],c->target[2]);
   if((unsigned)box<h->level->boxes.count && abs(tr3_i16(h->level->boxes.data+8*box+4)-p->y)>256){c->mood=0;p->item_flags[0]=pack.fear;}
  }else if(!c->mood && marker>0 && (unsigned)marker<w->count){c->target[0]=w->items[marker].x;c->target[2]=w->items[marker].z;}
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  head=ahead?angle:0;tail=-(angle/4);
  Tr3Compy t={.state=p->state,.goal=p->goal,.max_turn=c->max_turn,.flags=c->flags,.mood=c->mood,.ahead=ahead,.distance=distance,.angle=angle,.marker=marker,.aggressive=pack.aggressive,.touch=p->touch,.random=w->control_random};
  tr3_compy_decide(&t);p->goal=t.goal;c->max_turn=t.max_turn;c->flags=t.flags;w->control_random=t.random;
  if(t.damage){h->health=(int16_t)(h->health-t.damage);h->hit=1;}
  if(t.blood)creature_blood(h,p,2,0,0,0);
 }
 int delta=(int16_t)((turn>>1)*4-p->roll);p->roll=(int16_t)(p->roll+(delta>546?546:delta< -546?-546:delta));
 delta=(int16_t)(head-c->head);c->head=(int16_t)(c->head+(delta>910?910:delta< -910?-910:delta));c->head=bounded(c->head,-12288,12288);
 delta=(int16_t)(tail-p->item_flags[2]);p->item_flags[2]=(int16_t)(p->item_flags[2]+(delta>910?910:delta< -910?-910:delta));p->item_flags[2]=bounded(p->item_flags[2],-12288,12288);
 creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;}
}
