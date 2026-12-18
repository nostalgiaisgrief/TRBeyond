#include "../ai/actors/tr3_tinnos_wasp.h"
#include "../ai/actors/tr3_tinnos_warrior.h"
#include "../effects/tr3_tinnos_particles.h"
/* The original uses three reusable AI_MODIFY wasps shared by all nests. */
static void world_tinnos_nest(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(!p->active || p->health<=0 || p->timer<=0)return;Tr3HomeItem *cache=NULL;for(unsigned i=0;i<w->count;i++)if(w->items[i].object==47){cache=w->items+i;break;}if(!cache)return;
 if(!cache->item_flags[1]){int found=0;for(unsigned i=0;i<w->count && found<3;i++){HomeCreature *c=monkey_creature(w,i);if(w->items[i].object==44 && c && c->ai==8){cache->item_flags[++found]=i+1;w->items[i].status=3;world_deactivate(w,w->items+i);c->enabled=0;}}return;}
 int available=0;for(int j=1;j<=3;j++){int n=cache->item_flags[j]-1;if(n<0 || (unsigned)n>=w->count)return;if(w->items[n].status!=1)available=1;}if(!available)return;
 int dx=h->x-p->x,dz=h->z-p->z;if(abs(dx)>32000 || abs(dz)>32000 || dx*dx+dz*dz>0x9000000)return;
 if(p->item_flags[0]>0){p->item_flags[0]--;return;}p->item_flags[0]=255;p->timer=(int16_t)(p->timer-30);
 int index=-1;for(int j=1;j<=3;j++){int n=cache->item_flags[j]-1;HomeCreature *c=monkey_creature(w,n);/* 431db9 reads the packed status relative to the emitter, not the item base. */unsigned check=(unsigned)(p-w->items)+n;if(c && !c->enabled && (check>=w->count || w->items[check].status!=1)){index=n;break;}}if(index<0)return;
 Tr3HomeItem *q=w->items+index;HomeCreature *c=monkey_creature(w,index);q->x=p->x;q->y=p->y;q->z=p->z;q->pitch=p->pitch;q->yaw=p->yaw;q->roll=p->roll;q->animation=tr3_u16(tr3_model(h->level,44)+16);const uint8_t *a=h->level->animations.data+32*q->animation;q->frame=tr3_i16(a+16);q->state=q->goal=tr3_i16(a+6);q->required=0;q->flags&=0x7efc;q->status=1;q->health=24;q->touch=0;q->room=p->room;c->enabled=0;world_deactivate(w,q);world_activate(w,q);world_link_room(w,q);creature_enable_jungle(h,c,1);
}
static int tinnos_sprite(const Tr3Level *l){for(unsigned i=0;i<l->sequences.count;i++)if(tr3_u32(l->sequences.data+8*i)==296)return tr3_i16(l->sequences.data+8*i+6);return 0;}
static void world_tinnos_dragon(Tr3Home *h,Tr3HomeItem *p){
 if(!world_active(p))return;HomeWorld *w=h->level->home_world;
 if(!p->state)p->goal=1;
 else{int red=(tr3_nav_random(&w->control_random)&7)+24,green=(tr3_nav_random(&w->control_random)&3)+12,point[3];creature_point(h,p,7,0,p->state==1?128:0,0,point);
  if(p->state==1){p->item_flags[0]=p->health;p->item_flags[1]=p->item_flags[2]=p->item_flags[3]=0;}
  else{
   if(!p->item_flags[2]){world_sound(h,204,p->room,p->x,p->y,p->z,0);if(p->item_flags[1]<2048)p->item_flags[1]+=64;if(p->item_flags[3]<2048)p->item_flags[3]+=32;}
   else{if(p->item_flags[1])p->item_flags[1]-=64;if(p->item_flags[3]){p->item_flags[3]-=32;if(p->item_flags[3]<0)p->item_flags[3]=0;}}
   if(p->item_flags[0])p->item_flags[0]=(int16_t)(p->item_flags[0]-1);
   if(((w->statistics.ticks*4)&4) && abs(h->x-point[0])<=16384 && abs(h->z-point[2])<=16384){Tr3Spark spark;tr3_tinnos_dragon_spark(&spark,&w->control_random,point,(int16_t)(p->yaw+16384),p->item_flags[1],tinnos_sprite(h->level));if(h->spark_sink)h->spark_sink(h->sound_user,&spark,1);}
   if(!p->item_flags[0] && !p->item_flags[2] && p->frame==tr3_i16(h->level->animations.data+32*p->animation+16)){p->item_flags[2]=1;p->goal=1;}
   int light[]={point[0],point[1],point[2],8+(p->item_flags[1]>>7),red,green,0};if(h->light_sink)h->light_sink(h->sound_user,light);
   int xmin,xmax,zmin,zmax;if(!p->yaw || p->yaw==-32768){xmin=point[0]-(p->yaw?p->item_flags[3]:0);xmax=point[0]+(p->yaw?0:p->item_flags[3]);zmin=point[2]-512;zmax=point[2]+512;}else{xmin=point[0]-512;xmax=point[0]+512;zmin=point[2]-(p->yaw==16384?p->item_flags[3]:0);zmax=point[2]+(p->yaw==16384?0:p->item_flags[3]);}
   if(!h->burning && h->x>xmin && h->x<xmax && h->y>p->y-1024 && h->y<p->y+256 && h->z>zmin && h->z<zmax && h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_LARA_BURN,(int)(p-w->items),&w->control_random);
  }
  if(p->state==1){int light[]={point[0],point[1],point[2],8+(p->state==1?0:p->item_flags[1]>>7),red,green,0};if(h->light_sink)h->light_sink(h->sound_user,light);}
 }
 world_animate(h->level,p);
}
static void tinnos_spark(Tr3Home *h,int kind,int slot,int mode,int vy){
 HomeWorld *w=h->level->home_world;int x=kind==2?w->shells[slot].x:w->items[slot].x,z=kind==2?w->shells[slot].z:w->items[slot].z;if(abs(h->x-x)>16384 || abs(h->z-z)>16384)return;
 Tr3Spark s;tr3_tinnos_spark(&s,&w->control_random,kind,slot,tinnos_sprite(h->level),mode,vy);if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
void tr3_home_tinnos_point(Tr3Home *h,unsigned index,int out[3]){HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+index;if(p->object==44)creature_point(h,p,10,0,0,0,out);else creature_point(h,p,13,-32,-16,-192,out);}
static void tinnos_bolt_create(Tr3Home *h,Tr3HomeItem *p,const int *position,int room){
 HomeWorld *w=h->level->home_world;int point[3],angles[2],speed;
 if(p){creature_point(h,p,13,-32,-16,-192,point);speed=(tr3_nav_random(&w->control_random)&7)+8;gun_angles(h->x-point[0],h->y-point[1]-256,h->z-point[2],angles);angles[0]=p->yaw;}
 else{memcpy(point,position,sizeof point);speed=(tr3_nav_random(&w->control_random)&15)+16;angles[0]=(int16_t)(tr3_nav_random(&w->control_random)*2);angles[1]=8192;}
 int id=tr3_effect_slot_create(&w->effects);if(id<0)return;Tr3GunShell *b=w->shells+id;memset(b,0,sizeof *b);w->effects.object[id]=b->object=368;b->x=point[0];b->y=point[1];b->z=point[2];b->room=room;b->yaw=angles[0];b->pitch=angles[1];b->speed=speed;b->direction=!p;
}
/* ControlClawMutantPlasmaBall 41bed0. Original changes room to Lara's room
   when its terrain sample crosses a portal; preserve that executable behaviour. */
static void world_tinnos_bolt(Tr3Home *h,int id){
 HomeWorld *w=h->level->home_world;Tr3GunShell *b=w->shells+id;int old[]={b->x,b->y,b->z};
 if(!b->direction && b->speed<384)b->speed=(int16_t)(b->speed+(b->speed>>3)+4);
 if(b->direction==1){b->fall++;if(b->speed>8)b->speed-=2;if(b->pitch> -15360)b->pitch-=256;}
 int horizontal=(b->speed*sine(b->pitch+16384))>>14;b->z+=(horizontal*sine(b->yaw+16384))>>14;b->x+=(horizontal*sine(b->yaw))>>14;b->y+=b->fall-((b->speed*sine(b->pitch))>>14);
 if((w->statistics.ticks*4)&4)tinnos_spark(h,2,id,b->direction,b->direction?abs(old[1]-b->y)*8:0);
 int room=b->room;Sector s=creature_sector(h,&room,b->x,b->y,b->z);
 int impact=b->y>=s.floor || b->y<s.ceiling,wet=h->level->rooms[room].flags&1,dx=b->x-h->x,dy=b->y-h->y,dz=b->z-h->z;
 int hit=!impact && !wet && !b->direction && abs(dx)<=200 && abs(dz)<=200 && abs(dy)<=3072 && dx*dx+dz*dz<=40000 && dy>=tr3_home_frame_bound(h,4) && dy<=tr3_home_frame_bound(h,6)+100;
 if(impact || hit){if(!b->direction){int n=(tr3_nav_random(&w->control_random)&(hit?1:3))+(hit?3:5);int point[]={hit?b->x:old[0],hit?b->y:old[1],hit?b->z:old[2]},original_room=b->room;for(int j=0;j<n;j++)tinnos_bolt_create(h,NULL,point,original_room);}if(hit){h->health=(int16_t)(h->health-200);h->hit=1;}}
 if(impact || wet || hit){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_GAS_REMOVE,id,&w->control_random);tr3_effect_slot_kill(&w->effects,id);return;}
 if(room!=b->room)b->room=h->room;int r=tr3_nav_random(&w->control_random),light[]={b->x,b->y,b->z,b->direction?7:13,r&7,24-((r>>6)&3),31-((r>>4)&3)};if(h->light_sink)h->light_sink(h->sound_user,light);
}
static void world_tinnos_wasp(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;Tr3HomeItem *p=w->items+index;const uint8_t *m=tr3_model(h->level,44);if(!m || (!c->enabled && !creature_enable_jungle(h,c,0)))return;if(p->status==3)p->status=1;int turn=0;
 if(p->health<=0){if(p->state==5){if(p->y>p->floor){p->gravity=0;p->y=p->floor;p->fall=0;p->goal=6;}p->pitch=0;}else if(p->state==6){p->pitch=0;p->y=p->floor;}else{p->animation=tr3_u16(m+16)+5;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->gravity=1;p->state=5;p->speed=p->pitch=0;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);int eb=creature_box(h->level,h->room,h->x,h->z),ez=8192;if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  int move=h->motion_valid?h->motion_angle:h->yaw,dx=h->x-p->x+((14*h->speed*sine(move))>>14),dz=h->z-p->z+((14*h->speed*sine(move+16384))>>14),angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={h->x,h->y,h->z,h->yaw,eb,h->health,0};Tr3HomeItem lara=creature_lara_item(h);tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,8192,ez,&w->control_random,c->target,0,1,c->alerted,distance,h->water?0:creature_frame_top(h->level,&lara));turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  Tr3TinnosWasp d={.state=p->state,.goal=p->goal,.required=p->required,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ai=c->ai,.ahead=angle> -16384 && angle<16384,.distance=distance,.touch=p->touch,.hit=p->hit,.alerted=c->alerted,.y=p->y,.floor=p->floor,.random=w->control_random};tr3_tinnos_wasp_decide(&d);p->goal=d.goal;p->required=d.required;c->flags=d.flags;c->max_turn=d.max_turn;p->y=d.y;w->control_random=d.random;if(d.damage){h->health=(int16_t)(h->health-d.damage);h->hit=1;creature_blood(h,p,12,0,0,0);}
 }
 int light[7];creature_point(h,p,10,0,0,0,light);light[3]=10;light[4]=light[6]=0;light[5]=abs(sine(p->age*1024)>>9);if(light[5]>31)light[5]=31;if(h->light_sink)h->light_sink(h->sound_user,light);p->age=(p->age+1)&63;tinnos_spark(h,0,index,0,0);tinnos_spark(h,0,index,0,0);creature_move(h,c,turn);if(p->status==2){p->health=-16384;p->flags|=0x100;}
}

/* Claw mutant controller 41b4f0. Shared navigation uses the owned generic creature routines. */
static void world_tinnos_warrior(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;HomeCreature *c=monkey_creature(w,index);if(!c)return;Tr3HomeItem *p=w->items+index;const uint8_t *model=tr3_model(h->level,45);if(!model || (!c->enabled && !creature_enable_jungle(h,c,0)))return;if(p->status==3)p->status=1;
 int turn=0,head=0,torso=0,pitch=0;
 if(p->health<=0){if(p->state!=8){p->animation=tr3_u16(model+16)+20;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);p->state=8;}}
 else{
  p->box=creature_box(h->level,p->room,p->x,p->z);if(c->ai)monkey_target(h,c);else c->enemy=-1;
  Tr3HomeItem lara=creature_lara_item(h);lara.health=h->health;lara.speed=h->speed;lara.room=h->room;Tr3HomeItem *q=c->enemy>=0?w->items+c->enemy:&lara;
  int move=q==&lara && h->motion_valid?h->motion_angle:q->yaw,dx=q->x-p->x+((14*q->speed*sine(move))>>14),dz=q->z-p->z+((14*q->speed*sine(move+16384))>>14);
  int angle=(int16_t)(tr3_angle(dz,dx)-p->yaw),ahead=angle> -16384 && angle<16384,distance=abs(dx)>32000 || abs(dz)>32000?INT32_MAX:dx*dx+dz*dz,dy=p->y-q->y,ax=abs(dx),az=abs(dz);
  if(q==&lara && (h->state==71 || h->state==72 || h->state==80 || h->state==81 || h->state==84 || h->state==85))dy-=384;
  int vertical=(int16_t)tr3_angle(ax>az?ax+(az>>1):az+(ax>>1),dy),eb=creature_box(h->level,q->room,q->x,q->z),zone=tr3_nav_zone(h->level,&c->lot,w->flipped,p->box),ez=tr3_nav_zone(h->level,&c->lot,w->flipped,eb);
  if((unsigned)eb<h->level->boxes.count && ((tr3_u16(h->level->boxes.data+8*eb+6)&c->lot.block) || ((unsigned)p->box<h->level->boxes.count && c->nodes[p->box].search==(uint16_t)(c->lot.search|32768))))ez|=0x4000;
  Tr3NavActor a={p->x,p->y,p->z,p->yaw,p->box,p->health,p->hit},e={q->x,q->y,q->z,q->yaw,eb,q->health,q->hit};tr3_creature_mood_full(h->level,&c->lot,c->nodes,w->flipped,&a,&e,&c->mood,zone,ez,&w->control_random,c->target,0,zone==ez,c->alerted,distance,0);
  int before_yaw=p->yaw;turn=tr3_creature_turn(p->x,p->z,&p->yaw,p->speed,c->target[0],c->target[2],c->max_turn);
  int lx=h->x-p->x,lz=h->z-p->z,ld=q==&lara?distance:(int32_t)((uint32_t)lx*lx+(uint32_t)lz*lz),la=q==&lara?angle:(int16_t)(tr3_angle(lz,lx)-before_yaw);
  if(ld<0x100000 || p->hit || london_lara_visible(h,p,la,ld))creature_alert_same_type(w,p->object);
  Tr3TinnosWarrior d={.state=p->state,.goal=p->goal,.required=p->required,.flags=c->flags,.max_turn=c->max_turn,.mood=c->mood,.ai=c->ai,.ahead=ahead,.bite=creature_bite(ahead,q->health,p->y,q->y),.distance=distance,.angle=angle,.pitch=vertical,.lara_speed=h->speed,.touch=p->touch,.guard=c->head,.targetable=mercenary_targetable(h,p,q,ahead,distance,1),.same_zone=zone==ez,.shot=p->item_flags[3],.frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16),.random=w->control_random};
  tr3_tinnos_warrior_decide(&d);p->goal=d.goal;p->required=d.required;c->flags=d.flags;c->max_turn=d.max_turn;c->head=d.guard;w->control_random=d.random;head=d.head;torso=d.torso;pitch=d.pitch_out;p->yaw=(int16_t)(p->yaw+d.yaw_delta);p->item_flags[3]=d.shot;
  if(d.damage){h->health=(int16_t)(h->health-d.damage);h->hit=1;creature_blood(h,p,7,19,-13,3);creature_blood(h,p,4,19,-13,3);}
  if(p->state==10){if(d.frame<28)tinnos_spark(h,1,index,0,0);else if(d.frame==28)tinnos_bolt_create(h,p,NULL,p->room);int amount=d.frame;if(amount>16){amount=44-d.frame;if(amount>16)amount=16;}if(amount>0){int r=tr3_nav_random(&w->control_random),light[7];creature_point(h,p,13,-32,-16,-192,light);light[3]=13;light[4]=((r&7)*amount)>>4;light[5]=((24-((r>>6)&3))*amount)>>4;light[6]=((31-((r>>4)&3))*amount)>>4;if(h->light_sink)h->light_sink(h->sound_user,light);}}

 }
 if(p->health<=0 && p->frame==tr3_i16(h->level->animations.data+32*p->animation+18)-1){
  world_explode_meshes(h,p,~0u,0);p->health=-16384;p->status=3;p->flags|=0x100;world_deactivate(w,p);c->enabled=0;
  tr3_home_explosion(h,p->x,p->y,p->z,3,-2,2,p->room);for(int j=0;j<2;j++)tr3_home_explosion(h,p->x,p->y,p->z,3,-1,2,p->room);world_sound(h,106,p->room,p->x,p->y,p->z,0);return;
 }
 int roll=(int16_t)-p->roll;p->roll=(int16_t)(p->roll+bounded(roll,-546,546));coastal_joint_step(p->item_flags,pitch);coastal_joint_step(p->item_flags+1,torso);coastal_joint_step(p->item_flags+2,head);creature_move(h,c,turn);
}
