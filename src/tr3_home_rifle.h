#include "tr3_rifle.h"
static void shotgun_fire(Tr3Home *h){
 HomeWorld *w=h->level->home_world;Tr3Pistols *g=&w->pistols;
 int yaw=h->yaw+g->arms[0].yaw,pitch=g->arms[0].pitch,fired=0;
 if(!g->arms[0].lock){yaw+=h->torso_yaw;pitch+=h->torso_pitch;}
 for(int i=0;i<6;i++){
  int dy=((tr3_nav_random(&w->control_random)-16384)*3640)/65536;
  int dp=((tr3_nav_random(&w->control_random)-16384)*3640)/65536;
  fired|=gun_fire(h,(int16_t)(yaw+dy),(int16_t)(pitch+dp))!=0;
 }
 if(fired){
  int point[]={0,228,32},far[]={0,1508,32},velocity[3];gun_point(h,1,point);gun_point(h,1,far);
  for(int i=0;i<3;i++)velocity[i]=far[i]-point[i];
  for(int i=0;i<7;i++)shotgun_smoke(h,point,velocity,1,32);
  for(int i=0;i<3;i++)velocity[i]*=2;
  for(int i=0;i<12;i++)shotgun_spark(h,point,velocity);
  g->arms[1].flash=3;w->gun_smoke[1]=32;world_sound(h,105,h->room,h->x,h->y,h->z,0x1400004);home_sound_emit(h,45,0);
 }
}
static void world_rifle(Tr3Home *h,unsigned keys){
 HomeWorld *w=h->level->home_world;Tr3Pistols *g=&w->pistols;Tr3HomeItem *p=&w->rifle;
 const uint8_t *model=tr3_model(h->level,3);if(!model)return;
 if(g->status==2 && !w->rifle_live){
  memset(p,0,sizeof *p);p->object=3;p->room=255;p->status=1;p->state=p->goal=1;
  p->animation=tr3_u16(model+16)+1;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);w->rifle_live=1;
 }
 if(!w->rifle_live)return;
 p->x=h->x;p->y=h->y-762;p->z=h->z;
 if(g->status==4){
  if(w->gun_smoke[1]){int point[]={-16,228,32};gun_point(h,1,point);shotgun_smoke(h,point,NULL,0,w->gun_smoke[1]);}
  if(keys&TR3_ACTION)gun_target_info(h);else g->target=-1;
  if(g->target<0)gun_find_target(h);
  pistol_aim(g->arms,g->yaw,g->pitch);
  if(g->arms[0].lock){h->torso_yaw=g->arms[0].yaw;h->torso_pitch=g->arms[0].pitch;if(!h->looking)h->head_yaw=h->head_pitch=0;}
  int frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16);
  unsigned event=tr3_rifle_goal(p->state,&p->goal,frame,h->water==1,(keys&TR3_ACTION)!=0,g->target>=0,g->arms[0].lock);
  if(event&TR3_RIFLE_FIRE)shotgun_fire(h);
  if(event&TR3_RIFLE_SHELL)gun_shell(h,1);
 }else if(g->status==3)p->goal=h->water==2?9:3;
 world_animate(h->level,p);
 int frame=p->frame-tr3_i16(h->level->animations.data+32*p->animation+16);
 if(g->status==2){
  if(p->state==0 || p->state==6){g->status=4;g->target=-1;memset(g->arms,0,sizeof g->arms);}
  else if(frame==10)w->rifle_mesh=1;
  else if(h->water==1)p->goal=6;
 }else if(g->status==3){
  if(p->status==2){g->status=0;g->target=-1;g->arms[0].lock=g->arms[1].lock=0;w->rifle_live=0;}
  else if(p->state==3 && frame==21)w->rifle_mesh=0;
 }
 for(int i=0;i<2;i++){g->arms[i].animation=p->animation;g->arms[i].frame=p->frame;}
 if(g->status==4 && g->arms[1].flash){
  int *v=w->gun_light;v[6]=tr3_nav_random(&w->control_random)&7;v[5]=(tr3_nav_random(&w->control_random)&3)+16;v[4]=(tr3_nav_random(&w->control_random)&7)+24;
  v[2]=h->z+(sine(h->yaw+16384)>>4)+(tr3_nav_random(&w->control_random)&255)-128;
  v[1]=h->y+(tr3_nav_random(&w->control_random)&127)-575;v[0]=h->x+(sine(h->yaw)>>4)+(tr3_nav_random(&w->control_random)&255)-128;v[3]=12;
  if(h->light_sink)h->light_sink(h->sound_user,v);
 }
 h->hands_busy=g->status;
}
