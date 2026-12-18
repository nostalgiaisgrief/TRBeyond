#include "../effects/tr3_city_sparks.h"
/* ElectricFence 40eca0. The original explicitly suppresses contact damage
   and uses the shallow spark band in campaign level 12 (City). */
static void world_city_fence(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(!world_active(p) || abs(h->x-p->x)>20480 || abs(h->z-p->z)>20480)return;
 int x=0,z=0,horizontal=0,cx=0,cz=0,rx=0,rz=0;
 switch((int16_t)p->yaw){
 case -32768:x=p->x-1504;z=p->z-256;horizontal=1;cx=p->x-512;cz=p->z-512;rx=1056;rz=128;break;
 case -16384:x=p->x-256;z=p->z-480;cx=p->x-512;cz=p->z+512;rx=128;rz=1056;break;
 case 0:x=p->x-480;z=p->z+256;horizontal=1;cx=p->x+512;cz=p->z+512;rx=1056;rz=128;break;
 case 16384:x=p->x+256;z=p->z-1504;cx=p->x+512;cz=p->z-512;rx=128;rz=1056;break;
 }
 if(!(tr3_nav_random(&w->control_random)&63)){
  int count=(tr3_nav_random(&w->control_random)&3)+3,offset=tr3_nav_random(&w->control_random)&2047;if(horizontal)x+=offset;else z+=offset;
  int y=p->y-(tr3_nav_random(&w->control_random)&(w->campaign_level==12?31:2047));if(w->campaign_level!=12)y-=tr3_nav_random(&w->control_random)&1023;
  for(int i=0;i<count;i++){Tr3Spark s;tr3_city_spark(&s,&w->control_random,x,y,z,0);gun_spark(h,&s);int shift=(tr3_nav_random(&w->control_random)&7)-4;if(horizontal)x+=shift;else z+=shift;y+=(tr3_nav_random(&w->control_random)&7)-4;}
 }
 if(w->campaign_level==12 || (w->campaign_reserved&0x20000) || h->x<cx-rx || h->x>cx+rx || h->z<cz-rz || h->z>cz+rz || h->y>p->y+32 || h->y<p->y-3072)return;
 int count=(tr3_nav_random(&w->control_random)&15)+3;
 for(int n=0;n<count;n++){
  int sx=x,sz=z;if(horizontal)sx=h->x+(tr3_nav_random(&w->control_random)&511)-256;else sz=h->z+(tr3_nav_random(&w->control_random)&511)-256;
  int y=h->y-tr3_nav_random(&w->control_random)%768,number=(tr3_nav_random(&w->control_random)&3)+6;
  for(int i=0;i<number;i++){Tr3Spark s;tr3_city_spark(&s,&w->control_random,sx,y,sz,1);gun_spark(h,&s);int shift=(tr3_nav_random(&w->control_random)&7)-4;if(horizontal)sx+=shift;else sz+=shift;y+=(tr3_nav_random(&w->control_random)&7)-4;}
 }
 /* Preserve Lara electric across saves; compy uses bits 0..16 in its levels. */
 w->campaign_reserved|=0x20000;h->health=0;
}
/* Smashable electrical box 48ea30. Keep the original's unusual shift of
   (world coordinate + trig*420), rather than correcting its effect position. */
static void world_city_box(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;const uint8_t *m=tr3_model(h->level,p->object);if(!m)return;
 if(p->health<=0 && p->animation==tr3_u16(m+16)){
  p->animation++;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);
  int x=(p->x+420*sine(p->yaw+32768))>>14,z=(p->z+420*sine(p->yaw+49152))>>14;
  tr3_home_explosion(h,x,p->y-768,z,2,0,0,p->room);
  world_shiva_smoke(h,x,p->y-768,z,0);
  if(w->campaign_level==12){
   Tr3Home at=*h;at.x=p->x;at.y=p->y;at.z=p->z;at.room=p->room;
   int room=p->room;creature_sector(h,&room,p->x,p->y,p->z);world_triggers_kind(&at,room,1);
   for(unsigned i=0;i<w->count;i++)if(w->items[i].object==57){w->items[i].item_flags[2]=1;break;}
  }
 }
 world_animate(h->level,p);
}
