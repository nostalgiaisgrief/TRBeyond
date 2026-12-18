#include "tr3_lizard.h"
#include "../../effects/tr3_lizard_gas.h"
static void world_lizard_spark(Tr3Home *h,int x,int y,int z,int vx,int vy,int vz,int fx){
 HomeWorld *w=h->level->home_world;int sprite=0;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)sprite=tr3_i16(q+6);}
 Tr3Spark s;tr3_lizard_gas_spark(&s,&w->control_random,x,y,z,vx,vy,vz,fx,sprite);if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
/* GasThrower 4503e0 creates a saved FX record, then four gas particles. */
static void world_lizard_gas(Tr3Home *h,Tr3HomeItem *p,int speed){
 HomeWorld *w=h->level->home_world;int id=tr3_effect_slot_create(&w->effects);if(id<0)return;
 int point[3],far[3],angles[2];creature_point(h,p,9,0,-64,56,point);creature_point(h,p,9,0,-512,224,far);gun_angles(far[0]-point[0],far[1]-point[1],far[2]-point[2],angles);
 Tr3GunShell *b=w->shells+id;memset(b,0,sizeof *b);w->effects.object[id]=b->object=307;b->x=point[0];b->y=point[1];b->z=point[2];b->room=p->room;b->pitch=angles[1];b->yaw=angles[0];b->speed=(int16_t)(speed*4);b->bounces=20;b->direction=1;
 world_lizard_spark(h,0,0,0,0,0,0,id);
 for(int i=0;i<3;i++){int v=i==2?speed*2:tr3_nav_random(&w->control_random)%(speed*4)+32,horizontal=(v*sine(b->pitch+16384))>>14;
  int vx=(horizontal*sine(b->yaw))>>14,vy=-((v*sine(b->pitch))>>14),vz=(horizontal*sine(b->yaw+16384))>>14;
  world_lizard_spark(h,b->x,b->y,b->z,vx*32,vy*32,vz*32,i==2?-2:-1);
 }
}
/* ControlFlameThrower 424660, poison variant (flag1=1). */
static void world_lizard_gas_tick(Tr3Home *h,int id){
 HomeWorld *w=h->level->home_world;Tr3GunShell *b=w->shells+id;int dead=!--b->bounces;
 if(!dead){int horizontal=(b->speed*sine(b->pitch+16384))>>14;b->z+=(horizontal*sine(b->yaw+16384))>>14;b->x+=(horizontal*sine(b->yaw))>>14;b->y-=(b->speed*sine(b->pitch))>>14;
  int room=b->room;Sector s=creature_sector(h,&room,b->x,b->y,b->z);dead=b->y>=s.floor || b->y<=s.ceiling;
  if(!dead){b->room=room;int dx=b->x-h->x,dy=b->y-h->y,dz=b->z-h->z;if(abs(dx)<=350 && abs(dz)<=350 && abs(dy)<=3072 && dx*dx+dz*dz<=122500 && dy>=tr3_home_frame_bound(h,4) && dy<=tr3_home_frame_bound(h,6)+100)h->poison=(int16_t)(h->poison+4);}
 }
 if(dead){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_GAS_REMOVE,id,&w->control_random);tr3_effect_slot_kill(&w->effects,id);}
}
static void world_lizard_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;
 Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,35);if(!model)return;int base=tr3_u16(model+16);
 if(!c->enabled && !creature_enable_jungle(h,c,0))return;if(p->status==3)p->status=1;
 int turn=0,head=0,tilt=0;
 if(p->health<=0){if(p->state!=11){p->animation=base+26;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=11;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z);
  int zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  int blocked=(unsigned)eb<h->level->boxes.count && (tr3_u16(h->level->boxes.data+8*eb+6)&32768);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},enemy={h->x,h->y,h->z,h->yaw,eb,h->health,0};
  int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&enemy,&c->mood,zone,ez,&w->control_random,c->target,0,1,c->alerted,0,0);
  if(blocked)c->mood=1;turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  const uint8_t *b=world_item_frame(h->level,p);Tr3HomeItem lara=creature_lara_item(h);const uint8_t *lb=world_item_frame(h->level,&lara);
  int from[]={p->x,p->y+((3*tr3_i16(b+4)+tr3_i16(b+6))>>2),p->z},to[]={h->x,h->y+((3*tr3_i16(lb+4)+tr3_i16(lb+6))>>2),h->z};
  int targetable=h->health>0 && ahead && distance<0x4000000 && gun_los(h,from,to,p->room,h->room);
  Tr3Lizard t={.state=p->state,.goal=p->goal,.required=p->required,.max_turn=c->max_turn,.flags=c->flags,.mood=c->mood,.ahead=ahead,.bite=ahead && h->health>0 && abs(h->y-p->y)<=512,.distance=distance,.angle=angle,.animation=p->animation-base,.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.touch=p->touch,.poison=h->poison,.blocked=blocked,.targetable=targetable,.turn=turn,.random=w->control_random};
  tr3_lizard_decide(&t);p->goal=t.goal;p->required=t.required;c->max_turn=t.max_turn;c->flags=t.flags;w->control_random=t.random;head=t.head;tilt=t.tilt;p->yaw=(int16_t)(p->yaw+t.yaw_delta);
  if(t.damage){h->health=(int16_t)(h->health-t.damage);h->hit=1;creature_blood(h,p,t.blood==2?5:10,0,t.blood==2?0:-120,t.blood==2?0:120);}
  if(t.gas)world_lizard_gas(h,p,t.gas);
 }
 if(p->state==11 && w->puna.lizard && p->frame-tr3_i16(h->level->animations.data+32*p->animation+16)==50){world_explode_meshes(h,p,~0u,0);p->health=-16384;p->status=3;p->flags|=0x100;world_deactivate(w,p);c->enabled=0;w->puna.lizard=0;return;}
 int d=(int16_t)(tilt*4-p->roll);p->roll=(int16_t)(p->roll+bounded(d,-546,546));coastal_joint_step(&p->item_flags[0],0);coastal_joint_step(&c->head,head);
 if(p->state<11){
  int x=p->x>>10,z=p->z>>10,y=p->y,room=p->room;creature_move(h,c,turn);
  int vault=p->floor>y+896?-4:p->y>y-384?0:p->y>y-640?2:p->y>y-896?3:4;
  if(vault){int nx=p->x>>10,nz=p->z>>10;if(z==nz){if(x==nx)vault=0;else if(x<nx){p->yaw=16384;p->x=(nx<<10)-260;}else{p->yaw=-16384;p->x=(x<<10)+260;}}else if(x==nx){if(z<nz){p->yaw=0;p->z=(nz<<10)-260;}else{p->yaw=-32768;p->z=(z<<10)+260;}}
   if(vault){p->floor=p->y=y;p->room=room;world_link_room(w,p);int offset=vault==-4?30:vault==2?28:vault==3?29:vault==4?27:0;if(offset){c->max_turn=0;p->animation=base+offset;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=vault==-4?15:vault==2?13:vault==3?14:12;}}
  }
 }else creature_move(h,c,turn);
}
