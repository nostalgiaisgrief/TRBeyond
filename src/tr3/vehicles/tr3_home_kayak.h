#include "tr3_kayak.h"
#include "../effects/tr3_kayak_particles.h"
const Tr3KayakWakes *tr3_home_kayak_wakes(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w?&w->kayak_wakes:NULL;}
static void world_flare_spawn(Tr3Home *h,int thrown);
/* Per-boat persistent state lives in the existing saved item record:
   item_flags = velocity, turn, bow fall, left fall; age = right fall;
   timer = water height; open = stationary/forward/wet/mesh flags;
   required = paddle counter; goal = rider's required exit state.
   Previous pose is local to each dynamics tick. */
static int kayak_height(const Tr3Home *h,const Tr3VehiclePose *p,int side,int forward,int out[3]){
 int s=sine(p->yaw),c=sine(p->yaw+16384);out[0]=p->x+((c*side+s*forward)>>14);out[2]=p->z+((c*forward-s*side)>>14);out[1]=p->y+((side*sine(p->roll))>>14)-((forward*sine(p->pitch))>>14);
 Tr3Home probe=*h;probe.room=p->room;probe.x=out[0];probe.y=out[1];probe.z=out[2];Sector floor=actor_sector(&probe,out[0],out[1],out[2]);if(floor.room>=0)probe.room=floor.room;int water=water_height(&probe);if(water!=-32512)return water-5;return floor.floor==-32512?-32512:floor.floor-5;
}
/* Kayak DoShift 43c960 differs from the quad routine: its same-axis
   branches zero the old sample's corresponding coordinate. */
static int kayak_shift(const Tr3Home *h,Tr3VehiclePose *p,const int now[3],int old[3]){
 int nx=now[0]>>10,nz=now[2]>>10,ox=old[0]>>10,oz=old[2]>>10;
 if(nx==ox)old[0]=0;else if(nz==oz)old[2]=0;
 /* The sector indices above must precede the original writes to old[]. */
 if(nx==ox){if(nz==oz){p->x+=old[0]-now[0];p->z+=old[2]-now[2];return 0;}if(nz>oz){p->z-=(now[2]&1023)+1;return now[0]-p->x;}p->z+=1024-(now[2]&1023);return p->x-now[0];}
 if(nz==oz){if(nx>ox){p->x-=(now[0]&1023)+1;return p->z-now[2];}p->x+=1024-(now[0]&1023);return now[2]-p->z;}
 return quad_shift(h,p,now,old);
}
static void kayak_dynamics(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;Tr3VehiclePose v={p->x,p->y,p->z,p->pitch,p->yaw,p->roll,p->room};
 static const int sides[]={0,-96,96,-128,128,-128,128,0},fronts[]={1024,512,512,128,128,-320,-320,-640};
 int old[8][3],start[]={v.x,v.y,v.z};for(int i=0;i<8;i++){int floor=kayak_height(h,&v,sides[i],fronts[i],old[i]);if(old[i][1]>floor)old[i][1]=floor;}
 int bow[3],left[3],right[3],bf=kayak_height(h,&v,0,1024,bow),lf=kayak_height(h,&v,-128,128,left),rf=kayak_height(h,&v,128,128,right);
 v.yaw=(int16_t)(v.yaw+(p->item_flags[1]>>16));v.x+=(p->speed*sine(v.yaw))>>14;v.z+=(p->speed*sine(v.yaw+16384))>>14;
 int pos[]={h->x,h->y,h->z},sink[4],*active=NULL,index=w->current_sink-1;
 if(index>=0 && (unsigned)index<h->level->cameras.count){const uint8_t *a=h->level->cameras.data+16*index;sink[0]=tr3_i32(a);sink[1]=tr3_i32(a+4);sink[2]=tr3_i32(a+8);sink[3]=tr3_i16(a+12);active=sink;}
 tr3_current_move(pos,w->current_velocity,active);v.x+=w->current_velocity[0]>>8;v.z+=w->current_velocity[1]>>8;w->current_sink=0;
 p->item_flags[3]=tr3_kayak_float(lf,p->item_flags[3],left+1);p->age=tr3_kayak_float(rf,p->age,right+1);p->item_flags[2]=tr3_kayak_float(bf,p->item_flags[2],bow+1);p->fall=(int16_t)tr3_kayak_float(p->timer,p->fall,&v.y);
 v.pitch=(int16_t)tr3_angle(1024,v.y-bow[1]);v.roll=(int16_t)tr3_angle(128,((left[1]+right[1])>>1)-left[1]);
 int moved_x=v.x,moved_z=v.z,turn=0;for(int i=7;i>=0;i--){int point[3],floor=kayak_height(h,&v,sides[i],fronts[i],point);if(floor<old[i][1]-64)turn+=kayak_shift(h,&v,point,old[i]);}v.yaw=(int16_t)(v.yaw+turn);
 Tr3Home probe=*h;probe.room=v.room;probe.x=v.x;probe.y=v.y;probe.z=v.z;Sector floor=actor_sector(&probe,v.x,v.y,v.z);if(floor.room>=0)probe.room=floor.room;
 int surface=water_height(&probe);if((surface==-32512?floor.floor:surface)<v.y-64){int point[]={v.x,v.y,v.z};kayak_shift(h,&v,point,start);}
 probe.x=v.x;probe.y=v.y;probe.z=v.z;probe.room=v.room;floor=actor_sector(&probe,v.x,v.y,v.z);if(floor.room>=0)probe.room=floor.room;
 if(water_height(&probe)==-32512 && floor.floor==-32512){
  HomeCameraPoint original={p->x,p->y,p->z,p->room},at=original;
  for(int i=0;i<4;i++){int axis=i&1,sign=i<2?-1:1;HomeCameraPoint edge=at;if(axis)edge.z+=sign*256;else edge.x+=sign*256;
   if(!camera_clear(camera_sector(h,edge),at.y)){int *value=axis?&at.z:&at.x;*value=sign<0?(*value&~1023)+256:(*value|1023)-256;}}
  Sector s=camera_sector(h,at);if(!camera_clear(s,at.y))at=original;else at.room=s.room;
  v.x=at.x;v.y=at.y;v.z=at.z;v.room=at.room;
 }
 if(v.x!=moved_x || v.z!=moved_z){int velocity=(((v.x-start[0])*sine(v.yaw)+(v.z-start[2])*sine(v.yaw+16384))>>14)*256;
  if((p->item_flags[0]>0 && velocity<p->item_flags[0]) || (p->item_flags[0]<0 && velocity>p->item_flags[0]))p->item_flags[0]=velocity;if(p->item_flags[0]< -0x380000)p->item_flags[0]=-0x380000;
 }
 p->x=v.x;p->y=v.y;p->z=v.z;p->pitch=v.pitch;p->yaw=v.yaw;p->roll=v.roll;p->room=v.room;
}
static void world_kayak_mount(Tr3Home *h,unsigned keys){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->course.vehicle>=0 || h->health<0 || !(keys&TR3_ACTION) || h->hands_busy || h->gravity)return;
 const uint8_t *m=tr3_model(h->level,11);if(!m)return;
 for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->object!=14 || p->status==3 || (unsigned)p->room>=h->level->room_count)continue;
  int dx=h->x-p->x,dz=h->z-p->z;if(abs(dx)>360 || abs(dz)>360 || dx*dx+dz*dz>130000)continue;
  Tr3Home probe=*h;probe.room=p->room;Sector s=actor_sector(&probe,p->x,p->y,p->z);if(s.floor<=-32000)continue;
  int angle=(int16_t)(tr3_angle(p->z-h->z,p->x-h->x)-p->yaw),direction=(uint16_t)(h->yaw-p->yaw),side;
  if(angle> -8190 && angle<24570){if(direction<=8190 || direction>=24570)continue;side=-1;}else{if(direction<=40950 || direction>=57330)continue;side=1;}
  if(w->gun_type==9){world_flare_spawn(h,0);w->flare.mesh=w->flare.control=0;w->gun_type=w->gun_request=0;}
  w->course.vehicle=(int)i;w->pistols.status=1;h->water=0;h->hands_busy=1;set_anim(h,tr3_u16(m+16)+(side>0?3:28),-1);h->state=h->goal=4;h->x=p->x;h->y=p->y;h->z=p->z;h->room=p->room;h->yaw=p->yaw;h->pitch=h->roll=h->speed=h->fall=h->gravity=0;
  Tr3HomeItem rider;quad_rider_copy(h,&rider,1);world_animate(h->level,&rider);quad_rider_copy(h,&rider,0);p->timer=p->y;p->open&=0xffffff;return;
 }
}
/* KayakToBaddieCollision 43d5a0 visits this room and its direct portals,
   in item-list order. It damages the rider without pushing the boat. */
static void kayak_contacts(Tr3Home *h,const Tr3HomeItem *boat){
 HomeWorld *w=h->level->home_world;if((unsigned)boat->room>=h->level->room_count)return;
 Tr3Home probe=*h;probe.x=boat->x;probe.y=boat->y;probe.z=boat->z;probe.animation=boat->animation;probe.frame=boat->frame;
 const Tr3Room *room=h->level->rooms+boat->room;
 for(unsigned ri=0;ri<=room->portals.count;ri++){
  int number=ri?tr3_u16(room->portals.data+(ri-1)*32):boat->room;
  for(unsigned before=UINT32_MAX;;){
   Tr3HomeItem *p=NULL;for(unsigned i=0;i<w->count;i++){Tr3HomeItem *q=w->items+i;if(q->room==number && q->room_order<before && (!p || q->room_order>p->room_order))p=q;}
   if(!p)break;before=p->room_order;
   if(p->status==3 || !(p->object==87 || p->object==90 || p->object==94 || (p->object==111 && p->state!=1) || (p->object==113 && p->state!=3)))continue;
   if(abs(boat->x-p->x)>=2048 || abs(boat->y-p->y)>=2048 || abs(boat->z-p->z)>=2048 || !creature_bounds(&probe,p,256))continue;
   for(int j=0;j<3;j++){Tr3Spark sparks[13];int point[3];point[2]=h->z+256-((tr3_nav_random(&w->control_random)*512)>>15);point[1]=h->y-((tr3_nav_random(&w->control_random)*512)>>15);point[0]=h->x+256-((tr3_nav_random(&w->control_random)*512)>>15);
    int count=winston_blood(sparks,&w->control_random,point,boat->yaw);if(h->spark_sink)h->spark_sink(h->sound_user,sparks,count);}
   h->health=(int16_t)(h->health-5);
  }
 }
}
/* Failed GetInKayak falls through to ObjectCollision 41ebd0. */
static void world_kayak_collision(Tr3Home *h,unsigned keys,int state,int x,int y,int z){
 world_kayak_mount(h,keys);HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->course.vehicle>=0 || h->health<0)return;
 HomeContact coll={0};coll.radius=h->water==1?300:100;coll.old[0]=x;coll.old[1]=y;coll.old[2]=z;
 const Tr3Room *room=h->level->rooms+h->room;
 for(unsigned ri=0;ri<=room->portals.count;ri++){int number=ri?tr3_u16(room->portals.data+(ri-1)*32):h->room;
  for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->object!=14 || p->room!=number || p->status==3 || abs(h->x-p->x)>=4096 || abs(h->y-p->y)>=4096 || abs(h->z-p->z)>=4096 || !creature_bounds(h,p,coll.radius))continue;
   if(creature_touch(h,p) && creature_push_enabled(state))creature_push_spaz(h,p,&coll,0);
  }
 }
}
static int world_kayak_step(Tr3Home *h,unsigned keys){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->course.vehicle<0)return 0;
 int index=w->course.vehicle;Tr3HomeItem *p=w->items+index;if(p->object!=14)return 0;
 const uint8_t *rider=tr3_model(h->level,11),*boat=tr3_model(h->level,14);if(!rider || !boat)return 0;int rb=tr3_u16(rider+16),gb=tr3_u16(boat+16);
 if(h->health<=0 && h->state!=5){set_anim(h,rb+5,-1);h->state=h->goal=5;}
 Tr3VehiclePose v={p->x,p->y,p->z,p->pitch,p->yaw,p->roll,p->room};int point[3];
 Tr3KayakInput t={.state=h->state,.goal=h->goal,.required=p->goal,.animation=h->animation-rb,.frame=h->frame-tr3_i16(anim(h)+16),.velocity=p->item_flags[0],.turn=p->item_flags[1],.stationary=p->open&255,.forward=(p->open>>8)&255,.stroke=p->required,.flags=(p->open>>24)&255,.current=w->current_sink,.x_current=w->current_velocity[0],.z_current=w->current_velocity[1],.exit_left=p->y<=kayak_height(h,&v,-768,0,point),.exit_right=p->y<=kayak_height(h,&v,768,0,point),.tick=(int)w->statistics.ticks*4,.keys=keys};
 tr3_kayak_input(&t);p->item_flags[0]=t.velocity;p->item_flags[1]=t.turn;p->required=t.stroke;p->open=t.stationary|(t.forward<<8)|(p->open&0xff0000)|(t.flags<<24);p->speed=t.speed;h->goal=t.goal;p->goal=t.required;
 if(t.paddle){
  int s=sine(p->yaw),c=sine(p->yaw+16384);Tr3Home ripple=*h;ripple.x=p->x+((c*t.paddle_x+s*t.paddle_z)>>14);ripple.y=p->y;ripple.z=p->z+((c*t.paddle_z-s*t.paddle_x)>>14);ripple.room=p->room;
  Sector floor=actor_sector(&ripple,ripple.x,ripple.y,ripple.z);if(floor.room>=0)ripple.room=floor.room;
  if(water_height(&ripple)!=-32512){int size=-2-(tr3_nav_random(&w->control_random)&1);if(h->frame_sink)h->frame_sink(h->sound_user,&ripple,TR3_FRAME_KAYAK_PADDLE,size,&w->control_random);}
 }
 if(t.dismount){
  int m[12];tr3_home_visual_joint(h,2,0,m);h->x=(int)(((int64_t)m[1]*350+(int64_t)m[2]*500+m[3])>>14);h->y=(int)(((int64_t)m[5]*350+(int64_t)m[6]*500+m[7])>>14);h->z=(int)(((int64_t)m[9]*350+(int64_t)m[10]*500+m[11])>>14);
  h->pitch=h->roll=0;h->yaw=(int16_t)(p->yaw+t.dismount*16384);set_anim(h,23,-1);h->state=h->goal=9;h->gravity=1;h->fall=0;h->hands_busy=0;w->pistols.status=0;w->course.vehicle=-1;
 }
 int oldfall=p->fall;kayak_dynamics(h,p);
 Tr3Home probe=*h;probe.x=p->x;probe.y=p->y;probe.z=p->z;probe.room=p->room;Sector floor=actor_sector(&probe,p->x,p->y,p->z);if(floor.room>=0)probe.room=floor.room;
 world_triggers(&probe,probe.room);int surface=water_height(&probe);p->timer=surface==-32512?floor.floor:surface-5;p->open=(p->open&~0xff0000)|(surface!=-32512?0x10000:0);
 if(oldfall-p->fall>128 && !p->fall && surface!=-32512){int impact=oldfall-p->fall;if(impact>160)h->health=(int16_t)(h->health+(160-impact)*8);probe.y=surface;probe.fall=impact;if(h->frame_sink)h->frame_sink(h->sound_user,&probe,TR3_FRAME_KAYAK_SPLASH,index,&w->control_random);}
 if(w->course.vehicle>=0){
  p->room=h->room=probe.room;world_link_room(w,p);h->x=p->x;h->y=p->y+32;h->z=p->z;h->pitch=p->pitch;h->yaw=p->yaw;h->roll=p->roll>>1;
  Tr3HomeItem actor;quad_rider_copy(h,&actor,1);world_animate(h->level,&actor);quad_rider_copy(h,&actor,0);
  p->animation=h->animation+gb-rb;p->frame=h->frame+tr3_i16(h->level->animations.data+32*p->animation+16)-tr3_i16(anim(h)+16);
  int settings[]={0,-5460,2048,10,0};memcpy(h->camera_control,settings,sizeof settings);h->camera_control_valid=1;
 }
 if(!((w->statistics.ticks*4)&15) && (p->open&0x10000))for(int side=0;side<2;side++){
  int offset=side?128:-128;Tr3Home at=*h;at.x=p->x+((sine(p->yaw+16384)*offset)>>14);at.y=p->y;at.z=p->z-((sine(p->yaw)*offset)>>14);at.room=p->room;Sector s=actor_sector(&at,at.x,at.y,at.z);if(s.room>=0)at.room=s.room;
  if(water_height(&at)!=-32512)tr3_kayak_wake_create(&w->kayak_wakes,at.x,at.y,at.z,p->yaw,p->speed,side,sine);
 }
 if(((w->statistics.ticks*4)&7) && !(p->open&0x10000) && p->fall<20){
  static const int z[]={900,750,600,450,300,150,0,-150,-300,-450},width[]={32,96,170,220,300,400,400,300,200,64};
  w->kayak_scrape^=1;int sprite=0;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)sprite=tr3_i16(q+6);}
  for(int i=w->kayak_scrape;i<10;i+=2){int x=width[i]>>1;if(!(tr3_nav_random(&w->control_random)&1))x=-x;int point[]={x,50,z[i]};tr3_home_object_point(p,point);Tr3Spark spark;tr3_kayak_mist(&spark,&w->control_random,point,sprite);if(h->spark_sink)h->spark_sink(h->sound_user,&spark,1);}
 }
 tr3_kayak_wake_tick(&w->kayak_wakes,p->speed || w->current_velocity[0] || w->current_velocity[1]);
 kayak_contacts(h,p);
 return w->course.vehicle>=0;
}
