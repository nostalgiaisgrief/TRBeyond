#include "actors/tr3_mines_brute.h"
#include "actors/tr3_mines_mutant.h"
#include "actors/tr3_mines_worker.h"
#include "../effects/tr3_mines_particles.h"
static void world_mines_spark(Tr3Home *h,int x,int y,int z,int vx,int vy,int vz,int fx,int pilot){
 HomeWorld *w=h->level->home_world;int sprite=0;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)sprite=tr3_i16(q+6);}Tr3Spark s;tr3_mines_flame_spark(&s,&w->control_random,x,y,z,vx,vy,vz,fx,sprite,pilot);if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
static void world_mines_impact(Tr3Home *h,const Tr3GunShell *b,int steam){
 if(abs(h->x-b->x)>16384 || abs(h->z-b->z)>16384)return;HomeWorld *w=h->level->home_world;int sprite=0;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)sprite=tr3_i16(q+6);}Tr3Spark s;tr3_mines_impact_spark(&s,&w->control_random,b->x,b->y,b->z,sprite,steam);if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
static void world_mines_flame(Tr3Home *h,Tr3HomeItem *p,int speed){
 HomeWorld *w=h->level->home_world;int id=tr3_effect_slot_create(&w->effects);if(id<0)return;
 int point[3],far[3],angles[2];creature_point(h,p,7,0,340,64,point);creature_point(h,p,7,0,680,64,far);gun_angles(far[0]-point[0],far[1]-point[1],far[2]-point[2],angles);
 Tr3GunShell *b=w->shells+id;memset(b,0,sizeof *b);w->effects.object[id]=b->object=307;b->x=point[0];b->y=point[1];b->z=point[2];b->room=p->room;b->pitch=angles[1];b->yaw=angles[0];b->speed=(int16_t)(speed*4);b->bounces=20;
 world_mines_spark(h,0,0,0,0,0,0,id,0);
 for(int i=0;i<3;i++){int v=i==2?speed*2:tr3_nav_random(&w->control_random)%(speed*4)+32,horizontal=(v*sine(b->pitch+16384))>>14;int vx=(horizontal*sine(b->yaw))>>14,vy=-((v*sine(b->pitch))>>14),vz=(horizontal*sine(b->yaw+16384))>>14;world_mines_spark(h,b->x,b->y,b->z,vx*32,vy*32,vz*32,i==2?-2:-1,0);}
}
void tr3_home_mines_point(Tr3Home *h,unsigned index,int out[3]){HomeWorld *w=h->level->home_world;creature_point(h,w->items+index,7,0,340,64,out);}
/* ControlFlameThrower 424660, damaging (flag1=0) branch. */
static void world_mines_flame_tick(Tr3Home *h,int id){
 HomeWorld *w=h->level->home_world;Tr3GunShell *b=w->shells+id;int dead=!--b->bounces;
 if(!dead){int horizontal=(b->speed*sine(b->pitch+16384))>>14;b->z+=(horizontal*sine(b->yaw+16384))>>14;b->x+=(horizontal*sine(b->yaw))>>14;b->y-=(b->speed*sine(b->pitch))>>14;int room=b->room;Sector s=creature_sector(h,&room,b->x,b->y,b->z);
  if(h->level->rooms[room].flags&1){if(tr3_nav_random(&w->control_random)&1)world_mines_impact(h,b,1);dead=1;}
  else if(b->y>=s.floor || b->y<=s.ceiling){world_mines_impact(h,b,0);int light[]={b->x,b->y,b->z,24,31,24,tr3_nav_random(&w->control_random)&7};if(h->light_sink)h->light_sink(h->sound_user,light);dead=1;}
  else{b->room=room;int dx=b->x-h->x,dy=b->y-h->y,dz=b->z-h->z;if(abs(dx)<=350 && abs(dz)<=350 && abs(dy)<=3072 && dx*dx+dz*dz<=122500 && dy>=tr3_home_frame_bound(h,4) && dy<=tr3_home_frame_bound(h,6)+100){h->health=(int16_t)(h->health-3);h->hit=1;if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_LARA_BURN,id,&w->control_random);}}
 }
 if(dead){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_GAS_REMOVE,id,&w->control_random);tr3_effect_slot_kill(&w->effects,id);}
}
/* Mutant 462ea0 and worker 430db0 share generic creature navigation, but
   retain their separate target selection, states, emissions and death paths. */
static void world_mines_ranged(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;Tr3HomeItem *p=w->items+index;int worker=p->object==50;const uint8_t *model=tr3_model(h->level,p->object);if(!model || (!c->enabled && !creature_enable_jungle(h,c,0)))return;if(p->status==3)p->status=1;
 int turn=0,head=0,torso=0,pitch=0,base=tr3_u16(model+16);
 if(worker){int light[7],r=tr3_nav_random(&w->control_random),shoot=p->state==6 || p->state==11;creature_point(h,p,7,0,340,64,light);light[3]=(r&3)+(shoot?10:6);light[4]=(shoot?31:24)-((r>>4)&3);light[5]=(shoot?24:16)-((r>>6)&3);light[6]=r&(shoot?7:3);if(h->light_sink)h->light_sink(h->sound_user,light);if(!shoot && abs(h->x-p->x)<=16384 && abs(h->z-p->z)<=16384)world_mines_spark(h,0,0,0,0,0,0,index,1);}
 else if(p->item_flags[3]>80)p->health=0; /* Original item_flags[0], kept apart from joint rotations. */
 if(p->health<=0){
  int death=worker?7:3;if(p->state!=death){p->animation=base+(worker?19:5);p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=death;if(!worker)c->flags=0;}
  else if(!worker){const uint8_t *a=h->level->animations.data+32*p->animation;int first=tr3_i16(a+16),last=tr3_i16(a+18);
   if(p->item_flags[3]>80){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_MINES_BURN,index,&w->control_random);int amount=p->frame-first;if(amount>16){amount=last-p->frame;if(amount>16)amount=16;}int r=tr3_nav_random(&w->control_random),light[]={p->x,p->y,p->z,12,((31-((r>>4)&3))*amount)>>4,((24-((r>>6)&7))*amount)>>4,((r&7)*amount)>>4};if(h->light_sink)h->light_sink(h->sound_user,light);}
   else if(p->frame>=first+1 && p->frame<=last-8){int speed=p->frame-first+1;if(speed>24){speed=last-p->frame-8;if(!speed)speed=1;if(speed>24)speed=(tr3_nav_random(&w->control_random)&15)+8;}world_antarctica_emit(h,p,speed);}
  }
 }else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int present=1;
  if(c->ai)monkey_target(h,c);
  else if(worker && (c->hurt || w->campaign_level==19))c->enemy=-1;
  else{c->enemy=-1;present=!worker;int dx=h->x-p->x,dz=h->z-p->z,best=worker?INT32_MAX:(int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz);
   for(int i=0;i<5;i++){int slot=w->lot_slots[i]-1;if(slot<0)continue;int n=w->creatures[slot].index;if(n<0 || n==index)continue;Tr3HomeItem *q=w->items+n;if(q->health<=0 || (worker?(q->object==0 || q->object==40 || q->object==50):(q->object!=0 && q->object!=50)))continue;dx=q->x-p->x;dz=q->z-p->z;int d=(int32_t)((uint32_t)dx*dx+(uint32_t)dz*dz);if(d<best){c->enemy=n;present=1;if(worker)best=d;}}
  }
  Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;lara.room=h->room;Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw,dx=q->x-p->x+((14*q->speed*sine(move))>>14),dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz,dy=p->y-q->y,ax=abs(dx),az=abs(dz);
  if(q==&lara && (h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85))dy-=384;
  int vertical=(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy),eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  if(worker && q==&lara && !c->hurt && w->campaign_level!=19)present=0;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,present?&e:NULL,&c->mood,zone,ez,&w->control_random,c->target,!worker && q==&lara && h->poison>=256,worker?0:zone==ez,c->alerted,distance,0);
  int before_yaw=p->yaw;turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  int lx=h->x-p->x,lz=h->z-p->z,ld=q==&lara?distance:(int32_t)((uint32_t)lx*lx+(uint32_t)lz*lz),la=q==&lara?angle:(int16_t)(tr3_angle(lz,lx)-before_yaw);
  if(p->hit || ((!worker || w->campaign_level==19) && (ld<0x100000 || london_lara_visible(h,p,la,ld)))){if(worker && !c->alerted)world_sound(h,300,p->room,p->x,p->y,p->z,0);creature_alert_same_type(w,p->object);}
  int targetable=mercenary_targetable(h,p,q,ahead,distance,present);
  if(worker){Tr3MinesWorker d={.state=p->state,.goal=p->goal,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ai=c->ai,.ahead=ahead,.distance=distance,.angle=angle,.pitch=(int16_t)(vertical-(q!=&lara?2048:0)),.lara_angle=la,.targetable=targetable,.enemy_lara=q==&lara,.hurt=c->hurt,.level=w->campaign_level,.guard=c->head,.random=w->control_random};tr3_mines_worker_decide(&d);p->goal=d.goal;c->flags=d.flags;c->max_turn=d.max_turn;c->head=d.guard;w->control_random=d.random;head=d.head;torso=d.torso;pitch=d.pitch_out;
   if(d.reset){p->animation=base+12;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=1;}
   if(d.flame){world_mines_flame(h,p,d.flame);if(d.burn && present && q->object==42)q->item_flags[3]=(int16_t)(q->item_flags[3]+1);world_sound(h,204,p->room,p->x,p->y,p->z,0);}
  }else{Tr3MinesMutant d={.state=p->state,.goal=p->goal,.required=p->required,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ai=c->ai,.ahead=ahead,.distance=distance,.angle=angle,.pitch=vertical,.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.targetable=targetable,.guard=c->head,.random=w->control_random};tr3_mines_mutant_decide(&d);p->goal=d.goal;c->flags=d.flags;c->max_turn=d.max_turn;c->head=d.guard;w->control_random=d.random;head=d.head;torso=d.torso;pitch=d.pitch_out;p->yaw=(int16_t)(p->yaw+d.yaw_delta);if(d.gas){world_antarctica_emit(h,p,d.gas);if(q!=&lara)q->hit=1;}}
 }
 int roll=(int16_t)-p->roll;p->roll=(int16_t)(p->roll+bounded(roll,-546,546));coastal_joint_step(p->item_flags,worker?torso:pitch);coastal_joint_step(p->item_flags+1,worker?pitch:torso);coastal_joint_step(p->item_flags+2,head);creature_move(h,c,turn);
}
/* Brute controller 434e60. Shared navigation uses the owned generic creature routines. */
static void world_mines_brute(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,46);if(!model || (!c->enabled && !creature_enable_jungle(h,c,0)))return;if(p->status==3)p->status=1;
 int turn=0,head=0,torso=0,pitch=0;
 if(p->health<=0){if(p->state!=11){p->animation=tr3_u16(model+16)+18;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=11;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);if(c->ai)monkey_target(h,c);else c->enemy=-1;
  Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;lara.room=h->room;Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw,dx=q->x-p->x+((14*q->speed*sine(move))>>14),dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz,dy=p->y-q->y,ax=abs(dx),az=abs(dz);
  if(q==&lara && (h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85))dy-=384;
  int vertical=(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy),eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,0,1,c->alerted,distance,0);
  int before_yaw=p->yaw;turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  int lx=h->x-p->x,lz=h->z-p->z,ld=q==&lara?distance:(int32_t)((uint32_t)lx*lx+(uint32_t)lz*lz),la=q==&lara?angle:(int16_t)(tr3_angle(lz,lx)-before_yaw);
  if(ld<0x100000 || p->hit || london_lara_visible(h,p,la,ld))creature_alert_same_type(w,p->object);
  Tr3MinesBrute d={.state=p->state,.goal=p->goal,.required=p->required,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ai=c->ai,.ahead=ahead,.bite=creature_bite(ahead,q->health,p->y,q->y),.distance=distance,.angle=angle,.pitch=vertical,.targeted=w->pistols.target==index,.lara_speed=h->speed,.touch=p->touch,.last_frame=p->frame==tr3_i16(h->level->animations.data+32*p->animation+18),.guard=c->head,.random=w->control_random};
  tr3_mines_brute_decide(&d);p->goal=d.goal;c->flags=d.flags;c->max_turn=d.max_turn;c->head=d.guard;w->control_random=d.random;head=d.head;torso=d.torso;pitch=d.pitch_out;
  if(d.damage){h->health=(int16_t)(h->health-d.damage);h->hit=1;creature_blood(h,p,d.blood,19,-13,3);}
 }
 int roll=(int16_t)-p->roll;p->roll=(int16_t)(p->roll+bounded(roll,-546,546));coastal_joint_step(p->item_flags,pitch);coastal_joint_step(p->item_flags+1,torso);coastal_joint_step(p->item_flags+2,head);creature_move(h,c,turn);
}
