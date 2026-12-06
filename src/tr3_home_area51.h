/* Owned moving laser 40f190/40f460. Coordinates are packed in 512-unit cells. */
static int area51_pack(int x,int z){return (int16_t)(((x>>9)&255)|((z>>9)&255)<<8);}
static void world_area51_laser_init(Tr3HomeItem *p){
 p->item_flags[0]=area51_pack(p->x,p->z);p->item_flags[1]=area51_pack(p->x+((sine(p->yaw)*2560)>>14),p->z+((sine(p->yaw+16384)*2560)>>14));p->item_flags[2]=1;
}
static void area51_laser_motion(Tr3HomeItem *p){
 int target=p->item_flags[1],direction=p->item_flags[2];
 if(abs(((target&255)<<9)-p->x)<768 && abs(((target&0xff00)<<1)-p->z)<768){
  int origin=p->item_flags[0];p->item_flags[1]=area51_pack(((origin&255)<<9)-((sine(p->yaw)*direction*2560)>>14),((origin&0xff00)<<1)-((sine(p->yaw+16384)*direction*2560)>>14));p->timer=32;
 }
 int speed=(int16_t)p->item_flags[3];
 if(p->timer){if(!speed){p->timer=(int16_t)(p->timer-1);if(!p->timer)p->item_flags[2]=-direction;}else if(direction==1?speed<=4:speed>=-4)speed=0;else speed-=speed>>2;}
 else{speed+=direction==1?5:-5;speed=bounded(speed,-512,512);}
 p->item_flags[3]=speed;p->z+=(sine(p->yaw+16384)*speed)>>16;p->x+=(sine(p->yaw)*speed)>>16;
}
static void world_area51_laser(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;p->state=0;int radius=(tr3_nav_random(&w->control_random)&1)+8,red=(tr3_nav_random(&w->control_random)&3)+24,green=tr3_nav_random(&w->control_random)&3,blue=tr3_nav_random(&w->control_random)&1;
 int light[]={p->x,p->y-64,p->z,radius,red,green,blue};if(h->light_sink)h->light_sink(h->sound_user,light);
 p->open=~(tr3_nav_random(&w->control_random)&20);area51_laser_motion(p);int room=p->room;creature_sector(h,&room,p->x,p->y,p->z);p->room=room;world_link_room(w,p);
 if(creature_bounds(h,p,64)){h->health=(int16_t)(h->health-25);int yaw=tr3_nav_random(&w->control_random)*2;tr3_nav_random(&w->control_random);int y=p->y-(tr3_nav_random(&w->control_random)&255)-32;
  for(int i=0;i<3;i++){int point[3];point[2]=h->z+256-((tr3_nav_random(&w->draw_random)*512)>>15);point[1]=y;point[0]=h->x+256-((tr3_nav_random(&w->draw_random)*512)>>15);Tr3Spark sparks[13];int n=(tr3_nav_random(&w->draw_random)&7)+6;winston_blood_count(sparks,&w->draw_random,point,yaw,n,0);for(int j=0;j<n;j++)gun_spark(h,sparks+j);}
 }
 world_animate(h->level,p);
}
/* Amber pulse 459c00. */
static void world_area51_pulse(Tr3Home *h,Tr3HomeItem *p){
 if(!world_active(p))return;p->item_flags[0]=(int16_t)(p->item_flags[0]+728);int brightness=abs(tr3_visual_trig[2*((p->item_flags[0]>>4)&4095)]>>7);if(brightness>31)brightness=31;else if(brightness<8){brightness=8;p->item_flags[0]=(int16_t)(p->item_flags[0]+2048);}
 int light[]={p->x,p->y,p->z,brightness,31,12,0};if(h->light_sink)h->light_sink(h->sound_user,light);
}
#include "tr3_area51_particles.h"
static void area51_exhaust(Tr3Home *h,int x,int y,int z,int speed,int fire,int burst,int slot){
 HomeWorld *w=h->level->home_world;Tr3Spark spark;int point[]={x,y,z};tr3_area51_exhaust(&spark,&w->control_random,point,speed,fire,burst,slot);
 for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *s=h->level->sequences.data+8*i;if(tr3_u32(s)==296){spark.sprite=(uint8_t)tr3_i16(s+6);break;}}
 if(burst && slot>=0){spark.pad[0]=0xa5;spark.pad[1]=(uint8_t)slot;}gun_spark(h,&spark);
}
static void area51_light(Tr3Home *h,int x,int y,int z,int radius,int red,int green,int blue){int light[]={x,y,z,radius,red,green,blue};if(h->light_sink)h->light_sink(h->sound_user,light);}
/* Missile/plume 40f4e0; uses animation state fields as original launch counters. */
static void world_area51_missile(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(!world_active(p))return;int ceiling=h->level->room_count>52?h->level->rooms[52].bottom:p->y;
 if(p->object==312){
  if(p->required<512){p->required=(int16_t)(p->required+8);if(p->required>=512){p->required+=2048;p->goal=64;world_sound(h,106,-1,0,0,0,0);}else{world_sound(h,12,-1,0,0,0,0);p->state=p->goal=0;}}
  else if(p->state){world_sound(h,257,-1,0,0,0,0);p->required=(int16_t)(p->required+32);if(p->required>16000){p->status=3;world_deactivate(w,p);return;}
   int red=(tr3_nav_random(&w->control_random)&3)+28,green=(tr3_nav_random(&w->control_random)&7)+12,blue=tr3_nav_random(&w->control_random)&3,scale=16384-p->required;red=red*scale>>12;green=green*scale>>12;blue=blue*scale>>12;
   int y=ceiling-(tr3_nav_random(&w->control_random)&511)-256;area51_light(h,p->x-7680,y,p->z-1024,24,red,green,blue);w->camera_bounce=-(scale>>6);return;
  }else{if(!h->burning){int span=p->goal<8192?p->goal:8192;if(h->x>p->x-span-1536){h->health=0;h->burning=1;}p->goal=(int16_t)(p->goal+80);}p->required=(int16_t)(p->required+32);}
  if(p->required<4608){if(p->goal>768)world_sound(h,257,-1,0,0,0,0);if(p->goal>1024)p->goal=1024;}
  else{world_sound(h,257,-1,0,0,0,0);if(p->required>12288)p->required=12288;
   if(p->goal>22528){for(int i=0;i<96;i++){int x=p->x-(tr3_nav_random(&w->control_random)&4095)-5632,z=p->z+(tr3_nav_random(&w->control_random)&2047)-2048,y=ceiling-(tr3_nav_random(&w->control_random)&2047);area51_exhaust(h,x,y,z,0,i>=64,1,i);}p->state=1;w->camera_bounce=-((16384-p->required)>>6);return;}
   p->fall=(int16_t)(p->fall-1);if(p->fall< -1024)p->fall=-1024;if(p->fall< -72)w->missile_launched=1;p->y+=p->fall>>2;int room=p->room;creature_sector(h,&room,p->x,p->y,p->z);p->room=room;world_link_room(w,p);
  }
  w->camera_bounce=p->required>=8192?-((16384-p->required)>>6):p->required>64?-(p->required>>6):-1;
 }
 if(!(w->tony.phase&12)){int speed=p->required<128?tr3_nav_random(&w->control_random)&31:((tr3_nav_random(&w->control_random)&31)+p->required)*4-512;if(speed>6144)speed=6144;int fire=p->required>=512;area51_exhaust(h,p->x-896,p->y-64,p->z-512,speed,fire,0,-1);area51_exhaust(h,p->x-128,p->y-64,p->z-512,speed,fire,0,-1);area51_exhaust(h,p->x-512,p->y-64,p->z-896,speed,fire,0,-1);area51_exhaust(h,p->x-512,p->y-64,p->z-128,speed,fire,0,-1);}
 if(!p->goal)return;
 int blue=tr3_nav_random(&w->control_random)&3,green=(tr3_nav_random(&w->control_random)&7)+12,red=(tr3_nav_random(&w->control_random)&3)+28;area51_light(h,p->x-512,p->y,p->z-512,31,red,green,blue);
 int span=p->goal<8192?p->goal:8192,x=p->x-(tr3_nav_random(&w->control_random)&2047)-span+512,z=p->z+(tr3_nav_random(&w->control_random)&2047)-2048,mask=p->goal>=1024?2047:255,y=ceiling-(tr3_nav_random(&w->control_random)&mask);
 if(w->tony.phase&4)area51_exhaust(h,x,y,z,0,0,1,-1);
 blue=tr3_nav_random(&w->control_random)&3;green=(tr3_nav_random(&w->control_random)&7)+12;red=(tr3_nav_random(&w->control_random)&3)+28;area51_light(h,p->x-span+512,y,p->z-1024,24,red,green,blue);
 if(w->tony.phase&4){x=p->x-(tr3_nav_random(&w->control_random)&1023)-span-512;z=p->z+(tr3_nav_random(&w->control_random)&2047)-2048;y=ceiling-(tr3_nav_random(&w->control_random)&mask);area51_exhaust(h,x,y,z,0,1,1,-1);}
}
