#include "tr3_biggun.h"
static void world_biggun_fire(Tr3Home *h,Tr3HomeItem *p);
static void world_biggun_mount(Tr3Home *h,unsigned keys){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->course.vehicle>=0 || h->health<0 || h->hands_busy || h->gravity || !(keys&TR3_ACTION))return;
 for(unsigned i=0;i<w->count;i++){
  Tr3HomeItem *p=w->items+i;if(p->object!=18 || p->status==3 || p->room!=h->room)continue;
  int dx=h->x-p->x,dz=h->z-p->z;if((int64_t)dx*dx+(int64_t)dz*dz>30000)continue;
  const uint8_t *rider=tr3_model(h->level,11),*gun=tr3_model(h->level,18);if(!rider || !gun)return;
  if(w->gun_type==9){world_flare_spawn(h,0);w->flare.mesh=w->flare.control=0;w->gun_type=w->gun_request=0;}
  w->course.vehicle=(int)i;w->pistols.status=1;h->hands_busy=1;
  h->x=p->x;h->y=p->y;h->z=p->z;h->pitch=p->pitch;h->yaw=p->yaw;h->roll=p->roll;
  set_anim(h,tr3_u16(rider+16),tr3_i16(h->level->animations.data+32*tr3_u16(gun+16)+16));h->state=h->goal=0;
  p->item_flags[0]=30;p->item_flags[3]&=~255;return;
 }
}
static int world_biggun_step(Tr3Home *h,unsigned keys){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->course.vehicle<0)return 0;
 Tr3HomeItem *p=w->items+w->course.vehicle;if(p->object!=18)return 0;
 const uint8_t *rider=tr3_model(h->level,11),*gun=tr3_model(h->level,18);if(!rider || !gun)return 0;
 int rb=tr3_u16(rider+16),gb=tr3_u16(gun+16);
 Tr3BigGun g={p->item_flags[0],p->item_flags[1],p->age,p->item_flags[3]&255,(p->item_flags[3]>>8)&255,h->health,keys,0,0,0};
 tr3_biggun_input(&g,(int)w->statistics.ticks*4);
 if(g.fire)world_biggun_fire(h,p);if(g.sound)world_sound(h,44,p->room,p->x,p->y,p->z,0);
 if(g.dismount){set_anim(h,rb+1,tr3_i16(h->level->animations.data+32*(gb+1)+16));h->state=h->goal=1;g.flags=4;}
 if(h->state==2){set_anim(h,rb+2,tr3_i16(h->level->animations.data+32*(gb+2)+16)+g.elevation);if(g.cooldown)g.cooldown--;g.flags=1;}
 else if(h->state==0 || h->state==1){
  Tr3HomeItem r;quad_rider_copy(h,&r,1);world_animate(h->level,&r);quad_rider_copy(h,&r,0);
 }
 p->animation=h->animation+gb-rb;p->frame=h->frame+tr3_i16(h->level->animations.data+32*p->animation+16)-tr3_i16(anim(h)+16);
 if((g.flags&4) && h->frame==tr3_i16(anim(h)+18)){set_anim(h,11,-1);h->state=h->goal=2;h->hands_busy=0;w->pistols.status=0;w->course.vehicle=-1;}
 p->yaw=h->yaw=(int16_t)(g.turn*45+p->item_flags[2]);p->age=g.velocity;p->item_flags[0]=g.elevation;p->item_flags[1]=g.turn;p->item_flags[3]=g.flags|(g.cooldown<<8);
 int camera_settings[]={0,-2730,1536,10,0};memcpy(h->camera_control,camera_settings,sizeof camera_settings);h->camera_control_valid=1;
 return 1;
}
