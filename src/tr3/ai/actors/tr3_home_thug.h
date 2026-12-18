#include "tr3_thug.h"
#include "../../effects/tr3_thug_flame.h"
void tr3_home_thug_point(Tr3Home *h,unsigned index,int out[3]){
 HomeWorld *w=h->level->home_world;if(!w || index>=w->count){memset(out,0,3*sizeof *out);return;}creature_point(h,w->items+index,13,16,48,320,out);
}
/* Original item_flags[2] occupies age here; item_flags hold the rendered joints. */
static void world_thug_flame(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;int index=(int)(p-w->items);
 if(abs(h->x-p->x)<=16384 && abs(h->z-p->z)<=16384){Tr3Spark s;thug_flame_particle(&s,&w->control_random,index,0);for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296){s.sprite=(uint8_t)tr3_u16(q+6);break;}}gun_spark(h,&s);}
 int r=tr3_nav_random(&w->control_random),light[7];creature_point(h,p,13,16+(r&15)-8,48+((r>>4)&15)-8,320+((r>>8)&15)-8,light);
 light[3]=13;light[4]=31-((r>>4)&3);light[5]=24-((r>>6)&3);light[6]=r&7;if(h->light_sink)h->light_sink(h->sound_user,light);
}
static void world_thug_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,53);if(!model || (!c->enabled && !creature_enable_jungle(h,c,0)))return;
 if(p->status==3)p->status=1;int turn=0,head=0,pitch=0,tilt=0,torso=0;
 if(p->age)world_thug_flame(h,p);
 if(p->health<=0){if(p->state!=11){p->animation=tr3_u16(model+16)+26;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=11;c->lot.step=256;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);if(c->ai)monkey_target(h,c);else c->enemy=-1;
  Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;lara.room=h->room;Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw;
  int dx=q->x-p->x+((14*q->speed*sine(move))>>14),dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  int dy=p->y-q->y,ax=abs(dx),az=abs(dz);if(q==&lara && (h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85))dy-=384;
  head=ahead?angle:0;pitch=ahead?(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy):0;
  int eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,(!c->alerted && q==&lara)?NULL:&e,&c->mood,zone,ez,&w->control_random,c->target,0,1,c->alerted,distance,0);
  turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  int lx=h->x-p->x,lz=h->z-p->z,ld=q==&lara?distance:(int32_t)((uint32_t)lx*lx+(uint32_t)lz*lz);
  int la=q==&lara?angle:(int16_t)(tr3_angle(lz,lx)-p->yaw);
  if(p->hit || ((ld<0x100000 || london_lara_visible(h,p,la,ld)) && abs(h->y-p->y)<1280 && w->campaign_level!=11 && !(c->ai&16))){if(!c->alerted)world_sound(h,299,p->room,p->x,p->y,p->z,0);creature_alert_same_type(w,p->object);}
  Tr3Thug d={.state=p->state,.goal=p->goal,.required=p->required,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ai=c->ai,.alerted=c->alerted,.reached=c->reached,.ahead=ahead,.bite=creature_bite(ahead,q->health,p->y,q->y),.distance=distance,.lara_distance=ld,.lara_angle=la,.angle=angle,.pitch=pitch,.turn=turn,.touch=p->touch,.hit=p->hit,.targeted=w->pistols.target==index,.guard=c->head,.random=w->control_random};
  tr3_thug_decide(&d);p->goal=d.goal;p->required=d.required;c->flags=d.flags;c->max_turn=d.max_turn;c->head=d.guard;w->control_random=d.random;head=d.head;pitch=d.torso_pitch;torso=d.torso_yaw;tilt=d.tilt;
  if(d.damage){h->health=(int16_t)(h->health-d.damage);h->hit=1;creature_blood(h,p,13,16,48,320);world_sound(h,70,p->room,p->x,p->y,p->z,0);if(p->age==1){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_LARA_BURN,index,&w->control_random);}else if(p->age)p->age=(int16_t)(p->age-1);}
 }
 int roll=(int16_t)(tilt*4-p->roll);p->roll=(int16_t)(p->roll+bounded(roll,-546,546));coastal_joint_step(p->item_flags,torso);coastal_joint_step(p->item_flags+1,pitch);coastal_joint_step(p->item_flags+2,head);
 int base=tr3_u16(model+16);
 if(p->state<11){
  int x=p->x>>10,z=p->z>>10,y=p->y,room=p->room;creature_move(h,c,turn);
  int vault=p->floor>y+896?-4:p->y>y-384?0:p->y>y-640?2:p->y>y-896?3:4;
  if(vault){int nx=p->x>>10,nz=p->z>>10;if(z==nz){if(x==nx)vault=0;else if(x<nx){p->yaw=16384;p->x=(nx<<10)-260;}else{p->yaw=-16384;p->x=(x<<10)+260;}}else if(x==nx){if(z<nz){p->yaw=0;p->z=(nz<<10)-260;}else{p->yaw=-32768;p->z=(z<<10)+260;}}
   if(vault){p->floor=p->y=y;p->room=room;world_link_room(w,p);int offset=vault==-4?30:vault==2?28:vault==3?29:vault==4?27:0;if(offset){c->max_turn=0;p->animation=base+offset;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=vault==-4?15:vault==2?13:vault==3?14:12;}}
  }
 }else{c->max_turn=0;creature_move(h,c,turn);}
}
