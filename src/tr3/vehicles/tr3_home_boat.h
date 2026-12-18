#include "tr3_boat.h"
#include "../effects/tr3_boat_particles.h"
/* Saved per-boat fields: item_flags turn/left fall/right fall/extra rotation,
   age=bank tilt, timer=water height, open=engine pitch, required=propeller angle. */
static int boat_height(const Tr3Home *h,const Tr3VehiclePose *v,int forward,int side,int out[3]){
 int s=sine(v->yaw),c=sine(v->yaw+16384);out[0]=v->x+((s*forward+c*side)>>14);out[2]=v->z+((c*forward-s*side)>>14);out[1]=v->y+((side*sine(v->roll))>>14)-((forward*sine(v->pitch))>>14);
 Tr3Home at=*h;at.room=v->room;at.x=out[0];at.y=out[1];at.z=out[2];Sector ground=actor_sector(&at,at.x,at.y,at.z);at.room=ground.room;int water=water_height(&at);return water!=-32512?water-5:ground.floor!=-32512?ground.floor-5:-32512;
}
static int boat_dynamics(Tr3Home *h,Tr3HomeItem *p,int ridden){
 Tr3VehiclePose v={p->x,p->y,p->z,p->pitch,p->yaw,(int16_t)(p->roll-p->age),p->room};int old[5][3],now[3];const int front[]={-750,-750,750,750,1000},side[]={-300,300,-300,300,0};
 for(int i=0;i<5;i++){int floor=boat_height(h,&v,front[i],side[i],old[i]);if(old[i][1]>floor)old[i][1]=floor;}
 int ox=v.x,oz=v.z;v.yaw=(int16_t)(v.yaw+p->item_flags[0]+p->item_flags[3]);p->age=(int16_t)(p->item_flags[0]*6);
 v.x+=(p->speed*sine(v.yaw))>>14;v.z+=(p->speed*sine(v.yaw+16384))>>14;p->required=(int16_t)(p->required+(p->speed>=0?p->speed*546+364:6006));
 int slide=(30*sine(v.roll))>>14;if(!slide && v.roll)slide=v.roll>0?1:-1;v.x+=(slide*sine(v.yaw+16384))>>14;v.z-=(slide*sine(v.yaw))>>14;
 int pitch=(10*sine(v.pitch))>>14;if(!pitch && v.pitch)pitch=v.pitch>0?1:-1;v.x-=(pitch*sine(v.yaw))>>14;v.z-=(pitch*sine(v.yaw+16384))>>14;
 int intended_x=v.x,intended_z=v.z,extra=0;
 for(int i=0;i<5;i++){if(i==4 && pitch)continue;int floor=boat_height(h,&v,front[i],side[i],now);if(floor<old[i][1]-128){int shift=quad_shift(h,&v,now,old[i]);if(i<4)extra+=shift;}}
 Tr3Home at=*h;at.room=v.room;at.x=v.x;at.y=v.y;at.z=v.z;Sector ground=actor_sector(&at,v.x,v.y,v.z);at.room=ground.room;int water=water_height(&at);if((water==-32512?ground.floor:water)<v.y-128){int pos[]={v.x,v.y,v.z},before[]={ox,v.y,oz};quad_shift(h,&v,pos,before);}
 p->item_flags[3]=(int16_t)extra;int hit=quad_hit(&v,intended_x,intended_z);
 if(pitch || hit){int speed=(((v.x-ox)*sine(v.yaw))+((v.z-oz)*sine(v.yaw+16384)))>>14;
  if(ridden && p->speed>115 && speed<p->speed-10){h->health=(int16_t)(h->health-p->speed);h->hit=1;world_sound(h,31,h->room,h->x,h->y,h->z,0);speed>>=1;p->speed>>=1;}
  if(pitch?p->speed<=120:p->speed>0?speed<p->speed:p->speed<0 && speed>p->speed)p->speed=speed;if(p->speed< -20)p->speed=-20;
 }
 p->x=v.x;p->z=v.z;p->yaw=v.yaw;p->roll=v.roll;return hit;
}
static int boat_exit(const Tr3Home *h,const Tr3HomeItem *p,int angle){
 /* Original tests the sign of yaw+/-90, not the sign of the requested side. */
 int yaw=(int16_t)(p->yaw+(angle<0?-16384:16384)),x=p->x+((1024*sine(yaw))>>14),z=p->z+((1024*sine(yaw+16384))>>14);Tr3Home at=*h;at.room=p->room;Sector s=actor_sector(&at,x,p->y,z);
 return s.floor-p->y>=-512 && s.type!=2 && s.type!=3 && s.ceiling-p->y<=-762 && s.floor-s.ceiling>=762;
}
static void boat_particle(Tr3Home *h,const int point[3],int speed,int yaw,int spray){
 HomeWorld *w=h->level->home_world;int sprite=0;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)sprite=tr3_i16(q+6);}Tr3Spark s;tr3_boat_spark(&s,&w->control_random,point[0],point[1],point[2],speed,yaw,spray,sprite,sine);if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
static void boat_effects(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;Tr3Home at=*h;at.x=p->x;at.y=p->y+128;at.z=p->z;at.room=p->room;Sector ground=actor_sector(&at,at.x,at.y,at.z);at.room=ground.room;int water=water_height(&at),wet=water!=-32512 && water<=p->y+32,exiting=h->state==3 || h->state==4;
 if(!((w->statistics.ticks*4)&15) && wet && !exiting)for(int side=0;side<2;side++){
  Tr3KayakWake *q=&w->kayak_wakes.points[w->kayak_wakes.cursor][side];if(q->life)continue;int offset=side?384:-384,sign=side?1:-1;
  q->x[0]=q->x[1]=p->x+((offset*sine(p->yaw+16384))>>14);q->z[0]=q->z[1]=p->z-((offset*sine(p->yaw))>>14);q->y=p->y+32;q->life=64;
  int a=p->yaw+sign*(p->speed<0?3640:29120),b=p->yaw+sign*(p->speed<0?7280:25480);q->vx[0]=(4*sine(a))>>14;q->vz[0]=(4*sine(a+16384))>>14;q->vx[1]=(10*sine(b))>>14;q->vz[1]=(10*sine(b+16384))>>14;if(side)w->kayak_wakes.cursor=(w->kayak_wakes.cursor+1)&31;
 }
 int point[3];creature_point(h,p,2,0,0,-80,point);at.x=point[0];at.y=point[1];at.z=point[2];at.room=p->room;ground=actor_sector(&at,at.x,at.y,at.z);at.room=ground.room;water=water_height(&at);
 if(p->speed && water!=-32512 && water<point[1]){
  boat_particle(h,point,abs(p->speed),p->yaw+32768,0);
  if(!(tr3_nav_random(&w->control_random)&1)){at.x+=(tr3_nav_random(&w->control_random)&63)-32;at.y+=tr3_nav_random(&w->control_random)&15;at.z+=(tr3_nav_random(&w->control_random)&63)-32;ground=actor_sector(&at,at.x,at.y,at.z);at.room=ground.room;if(h->frame_sink)h->frame_sink(h->sound_user,&at,TR3_FRAME_BOAT_BUBBLE,0,&w->control_random);}
 }else if(point[1]>ground.floor && !(h->level->rooms[at.room].flags&1)){int count=(tr3_nav_random(&w->control_random)&3)+3;for(int i=0;i<count;i++){int yaw=tr3_nav_random(&w->control_random)+p->yaw+16384,speed=((tr3_nav_random(&w->control_random)&15)+96)*16;boat_particle(h,point,speed,yaw,1);}}
 tr3_kayak_wake_tick(&w->kayak_wakes,p->speed && wet && !exiting);
}
/* BoatAnimation 412500: rider decisions, including recovery after landing. */
static void boat_rider_control(Tr3Home *h,Tr3HomeItem *p,unsigned keys,int hit,int base){
 int forced=-1,state=0,blocked=1;
  if(h->health<=0){if(h->state!=8){forced=18;state=8;}}
  else if(p->y<p->timer-128 && p->fall>0){if(h->state!=6){forced=15;state=6;}}
  else if(hit){if(h->state!=5){forced=hit;state=5;}}else blocked=0;
  if(forced>=0){set_anim(h,base+forced,-1);h->state=h->goal=state;}
  else if(!blocked)switch(h->state){case 6:h->goal=2;break;case 1:if((keys&4096) && !p->speed){if((keys&0x808) && boat_exit(h,p,p->yaw+16384))h->goal=3;else if((keys&0x404) && boat_exit(h,p,p->yaw-16384))h->goal=4;}if(p->speed>0)h->goal=2;break;case 2:if(p->speed<=0)h->goal=1;else if(keys&0x808)h->goal=7;else if(keys&0x404)h->goal=9;break;case 7:if(p->speed<=0)h->goal=1;else if(!(keys&0x808))h->goal=2;break;case 9:if(p->speed<=0)h->goal=1;else if(!(keys&0x404))h->goal=2;break;}
}
static void world_boat_tick(Tr3Home *h,Tr3HomeItem *p,unsigned keys,int ridden){
 HomeWorld *w=h->level->home_world;int hit=boat_dynamics(h,p,ridden);Tr3VehiclePose v={p->x,p->y,p->z,p->pitch,p->yaw,p->roll,p->room};int left[3],right[3],lf=boat_height(h,&v,750,-300,left),rf=boat_height(h,&v,750,300,right);Tr3Home at=*h;at.x=p->x;at.y=p->y;at.z=p->z;at.room=p->room;Sector floor=actor_sector(&at,p->x,p->y,p->z);at.room=floor.room;if(ridden){world_triggers_kind(&at,at.room,0);world_triggers_kind(&at,at.room,1);h->switch_track=at.switch_track;}int water=water_height(&at);p->timer=water;
 int damp=1,drive=ridden && h->health>0 && h->state!=0 && h->state!=3 && h->state!=4;
 if(drive)damp=tr3_boat_input(p->item_flags,&p->speed,p->y,water,keys);else if(!ridden || h->health<=0)p->speed=p->speed>1?p->speed-1:0;
 if(damp)p->item_flags[0]+=p->item_flags[0]< -45?45:p->item_flags[0]>45?-45:-p->item_flags[0];
 p->floor=floor.floor-5;p->timer=water==-32512?floor.floor:water-5;
 p->item_flags[1]=tr3_boat_vertical(lf,p->item_flags[1],left+1);p->item_flags[2]=tr3_boat_vertical(rf,p->item_flags[2],right+1);int oldfall=p->fall;p->fall=tr3_boat_vertical(p->timer,p->fall,&p->y);
 if(oldfall-p->fall>32 && !p->fall && water!=-32512){Tr3Home splash=*h;splash.x=p->x;splash.y=water;splash.z=p->z;splash.fall=oldfall-p->fall;if(h->frame_sink)h->frame_sink(h->sound_user,&splash,TR3_FRAME_BOAT_SPLASH,0,&w->control_random);}
 int avg=(left[1]+right[1])/2,pitch=(int16_t)tr3_angle(750,p->y-avg),roll=(int16_t)tr3_angle(300,avg-left[1]);p->pitch=(int16_t)(p->pitch+((pitch-(int16_t)p->pitch)>>1));p->roll=(int16_t)(p->roll+((roll-(int16_t)p->roll)>>1));if(!pitch && abs(p->pitch)<4)p->pitch=0;if(!roll && abs(p->roll)<4)p->roll=0;
 p->room=floor.room;world_link_room(w,p);const uint8_t *rider=tr3_model(h->level,11),*boat=tr3_model(h->level,15);
 if(ridden && rider && boat){int base=tr3_u16(rider+16);boat_rider_control(h,p,keys,hit,base);
  h->x=p->x;h->y=p->y;h->z=p->z;h->room=p->room;h->yaw=p->yaw;h->pitch=p->pitch;h->roll=(int16_t)(p->roll+p->age);h->water=h->gravity=0;h->hands_busy=0;
  Tr3HomeItem pose;quad_rider_copy(h,&pose,1);world_animate(h->level,&pose);quad_rider_copy(h,&pose,0);
  if(h->health>0){p->animation=h->animation-base+tr3_u16(boat+16);p->frame=h->frame-tr3_i16(anim(h)+16)+tr3_i16(h->level->animations.data+32*p->animation+16);}
  int camera[]={0,-3640,2048,10,0};memcpy(h->camera_control,camera,sizeof camera);h->camera_control_valid=1;
  if((h->state==3 || h->state==4) && h->frame==tr3_i16(anim(h)+18)){h->yaw=(int16_t)(h->yaw+(h->state==4?-16384:16384));set_anim(h,77,-1);h->state=h->goal=3;h->gravity=1;h->fall=-40;h->speed=20;h->pitch=h->roll=h->hands_busy=0;w->course.vehicle=-1;int x=h->x+((360*sine(h->yaw))>>14),z=h->z+((360*sine(h->yaw+16384))>>14);h->y-=90;Sector exit=actor_sector(h,x,h->y,z);if(exit.floor>=h->y-256){h->x=x;h->z=z;h->room=exit.room;}p->animation=tr3_u16(boat+16);p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);}
 }
 p->roll=(int16_t)(p->roll+p->age);p->open+=(p->speed-p->open)>>2;unsigned flags=(unsigned)(p->open*25600)+0xd50804u;if(p->speed>8)world_sound(h,197,p->room,p->x,p->y,p->z,flags);else if(drive)world_sound(h,195,p->room,p->x,p->y,p->z,flags);
 boat_effects(h,p);

}
static int world_boat_step(Tr3Home *h,unsigned keys){HomeWorld *w=h->level->home_world;if(!w || w->course.vehicle<0)return 0;Tr3HomeItem *p=w->items+w->course.vehicle;if(p->object!=15)return 0;world_boat_tick(h,p,keys,1);return 1;}
/* GetOnBoat 412040 and BoatCollision 4121b0. */
static int boat_mount_mode(const Tr3Home *h,const Tr3HomeItem *p,unsigned keys){
 if(h->hands_busy)return 0;int along=((h->z-p->z)*sine(-p->yaw+16384)-(h->x-p->x)*sine(-p->yaw))>>14;if(along>512)return 0;int angle=(int16_t)(p->yaw-h->yaw),mode=0;
 if(h->water==2 || h->water==4){if(!(keys&TR3_ACTION) || h->gravity || p->speed)return 0;if(angle>8192 && angle<24576)mode=1;else if(angle> -24576 && angle< -8192)mode=2;}
 else if(!h->water){if(h->fall>0 && h->y+512>p->y)mode=3;else if(!h->fall && angle> -24576 && angle<24576)mode=h->x==p->x && h->y==p->y && h->z==p->z?4:3;}
 return mode;
}
static void world_boat_mount(Tr3Home *h,unsigned keys,int old_x,int old_y,int old_z){
 HomeWorld *w=h->level->home_world;if(!w || h->health<0 || w->course.vehicle>=0)return;const uint8_t *m=tr3_model(h->level,11);if(!m)return;
 HomeContact coll={0};coll.radius=h->water==1?300:100;coll.old[0]=old_x;coll.old[1]=old_y;coll.old[2]=old_z;
 for(unsigned i=0;i<w->count;i++){Tr3HomeItem *p=w->items+i;if(p->object!=15 || p->status==3 || abs(h->x-p->x)>=4096 || abs(h->z-p->z)>=4096 || abs(h->y-p->y)>=4096)continue;
  int nearby=p->room==h->room;const Tr3Room *room=h->level->rooms+h->room;for(unsigned j=0;j<room->portals.count;j++)if(tr3_u16(room->portals.data+32*j)==p->room)nearby=1;
  if(!nearby || !creature_bounds(h,p,coll.radius) || !creature_touch(h,p))continue;int mode=boat_mount_mode(h,p,keys);if(!mode){creature_push_spaz(h,p,&coll,0);continue;}
  w->course.vehicle=(int)i;set_anim(h,tr3_u16(m+16)+(mode==1?8:mode==2?0:mode==3?6:1),-1);h->state=h->goal=0;h->x=p->x;h->y=p->y-5;h->z=p->z;h->room=p->room;h->yaw=p->yaw;h->pitch=h->roll=h->speed=h->fall=h->gravity=h->water=0;h->hands_busy=0;Tr3HomeItem pose;quad_rider_copy(h,&pose,1);world_animate(h->level,&pose);quad_rider_copy(h,&pose,0);p->status=1;world_activate(w,p);h->switch_track=12;return;
 }
}
