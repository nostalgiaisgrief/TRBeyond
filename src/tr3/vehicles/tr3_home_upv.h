#include "tr3_upv.h"
/* Saved item fields: flags[0..2] velocity/yaw rate/pitch rate, age propeller,
   open original vehicle flags, required fire cooldown; other_room marks initialized
   snapshots. The first UPV's flags[3] retains the original shared barrel bit. */
static void upv_point(Tr3Home *h,Tr3HomeItem *p,int joint,int x,int y,int z,int out[3]){creature_point(h,p,joint,x,y,z,out);}
static int upv_exit_clear(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(w->current_velocity[0] || w->current_velocity[1] || p->item_flags[0])return 0;
 int distance=(1024*sine(p->pitch+16384))>>14,x=p->x+((distance*sine(p->yaw+32768))>>14),z=p->z+((distance*sine(p->yaw+49152))>>14),y=p->y-((1024*sine(-p->pitch))>>14),room=p->room;
 Sector s=creature_sector(h,&room,x,y,z);return s.floor!=-32512 && s.ceiling!=-32512 && y<=s.floor && y>=s.ceiling && s.floor-s.ceiling>=256;
}
static void upv_fire(Tr3Home *h,Tr3HomeItem *boat){
 HomeWorld *w=h->level->home_world;if(w->arsenal.ammo[3]<=0)return;
 unsigned n=h->level->items.count;while(n<w->count && w->items[n].status!=3)n++;if(n==w->count){if(n>=world_capacity(h->level))return;w->count++;}
 Tr3HomeItem *p=w->items+n,*shared=boat;for(unsigned j=0;j<h->level->items.count;j++)if(w->items[j].object==19){shared=w->items+j;break;}
 memset(p,0,sizeof *p);p->object=310;p->room=boat->room;p->linked_room=p->other_room=-1;int point[3];upv_point(h,boat,3,shared->item_flags[3]?22:-22,24,230,point);p->x=point[0];p->y=point[1];p->z=point[2];
 const uint8_t *m=tr3_model(h->level,310);p->animation=m?tr3_u16(m+16):0;const uint8_t *a=h->level->animations.data+32*p->animation;p->frame=tr3_i16(a+16);p->state=p->goal=tr3_i16(a+6);
 p->pitch=boat->pitch;p->yaw=boat->yaw;p->fall=(-256*sine(p->pitch))>>14;p->speed=(256*sine(p->pitch+16384))>>14;p->health=256;p->item_flags[0]=1;world_activate(w,p);world_link_room(w,p);w->arsenal.ammo[3]--;w->statistics.shots++;shared->item_flags[3]^=1;world_sound(h,23,h->room,h->x,h->y,h->z,2);
}
/* SubCollision 469150: the original reuses Lara's six-probe contact query. */
static void upv_collision(Tr3Home *h,Tr3HomeItem *p){
 int height=abs((1024*sine(p->pitch))>>14);if(height<200)height=200;
 HomeContact c={0};c.positive=32512;c.negative=-height;c.ceiling=400;c.radius=300;c.flags=16;c.old[0]=p->x;c.old[1]=p->y;c.old[2]=p->z;c.facing=(int16_t)(p->yaw+((p->pitch< -16384 || p->pitch>16384)?32768:0));
 home_contact(h,&c,p->x,p->y+height/2,p->z,p->room,height);p->x+=c.shift[0];p->y+=c.shift[1];p->z+=c.shift[2];
 switch(c.type){
 case 1:if(p->item_flags[2]>0x1ffe0000)p->item_flags[2]+=0x16c0000;else if(p->item_flags[2]< -0x1ffe0000)p->item_flags[2]-=0x16c0000;else p->item_flags[0]=0;break;
 case 8:if(p->item_flags[2]>=-0x1ffe0000)p->item_flags[2]-=0x16c0000;break;
 case 16:p->item_flags[0]=0;break;
 case 2:p->yaw=(int16_t)(p->yaw+910);break;
 case 4:p->yaw=(int16_t)(p->yaw-910);break;
 case 32:p->x=c.old[0];p->y=c.old[1];p->z=c.old[2];p->item_flags[0]=0;return;
 }
 if(c.mid.floor<0){p->y+=c.mid.floor;p->item_flags[2]+=0x16c0000;}
}
static void world_upv_mount(Tr3Home *h,unsigned keys,int state,int x,int y,int z){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->course.vehicle>=0 || h->health<0)return;
 const uint8_t *m=tr3_model(h->level,11);if(!m)return;
 for(unsigned i=0;i<w->count;i++){
  Tr3HomeItem *p=w->items+i;if(p->object!=19 || p->status==3)continue;int dx=h->x-p->x,dz=h->z-p->z;
  if(abs(dx)>=4096 || abs(dz)>=4096 || abs(h->y-p->y)>=4096)continue;
  int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);
  if((keys&TR3_ACTION) && !h->hands_busy && !w->pistols.status && !h->gravity && abs(h->y-p->y+128)<=256 && dx*dx+dz*dz<=0x40000 && s.floor>=-32000){
   if(w->gun_type==9){world_flare_spawn(h,0);w->flare.mesh=w->flare.control=0;w->gun_type=w->gun_request=0;}
   w->course.vehicle=(int)i;w->pistols.status=1;h->hands_busy=1;h->water=0;p->health=1;
   set_anim(h,tr3_u16(m+16)+((h->state==33 || h->state==34)?10:13),-1);h->state=h->goal=8;
   h->x=p->x;h->y=p->y;h->z=p->z;h->room=p->room;h->yaw=p->yaw;h->pitch=h->roll=h->gravity=h->speed=h->fall=0;
   Tr3HomeItem a;quad_rider_copy(h,&a,1);world_animate(h->level,&a);quad_rider_copy(h,&a,0);return;
  }
  Tr3HomeItem shifted=*p;shifted.y+=128;HomeContact c={0};c.radius=h->water==1?300:100;c.old[0]=x;c.old[1]=y;c.old[2]=z;
  if(creature_bounds(h,&shifted,c.radius) && creature_touch(h,&shifted) && creature_push_enabled(state))creature_push_spaz(h,&shifted,&c,0);
 }
}
static int world_upv_step(Tr3Home *h,unsigned keys){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->course.vehicle<0)return 0;
 int index=w->course.vehicle;Tr3HomeItem *p=w->items+index;if(p->object!=19)return 0;
 const uint8_t *rider=tr3_model(h->level,11),*boat=tr3_model(h->level,19);if(!rider || !boat)return 0;int rb=tr3_u16(rider+16),gb=tr3_u16(boat+16);
 if(!(p->open&8)){
  Tr3UpvInput t={.state=h->state,.goal=h->goal,.animation=h->animation-rb,.frame=h->frame-tr3_i16(anim(h)+16),.health=h->health,.keys=keys,.can_exit=upv_exit_clear(h,p),.velocity=p->item_flags[0],.turn=p->item_flags[1],.pitch_rate=p->item_flags[2],.pitch=p->pitch,.y=p->y,.flags=p->open,.speed=p->speed};
  tr3_upv_input(&t);h->goal=t.goal;p->item_flags[0]=t.velocity;p->item_flags[1]=t.turn;p->item_flags[2]=t.pitch_rate;p->pitch=t.pitch;p->y=t.y;p->open=t.flags;
  if(t.stop_sound)world_sound_stop(h,t.stop_sound);if(t.sound)world_sound(h,t.sound,p->room,p->x,p->y,p->z,2);
  if(t.exit){int point[3];bullet_lara_point(h,2,point);if(t.exit==1){HomeCameraPoint from={p->x,p->y,p->z,p->room},to={point[0],point[1],point[2],p->room};camera_ray(h,from,&to,0);point[0]=to.x;point[1]=to.y;point[2]=to.z;}h->x=point[0];h->y=point[1];h->z=point[2];h->pitch=h->roll=h->gravity=h->fall=0;
   if(t.exit==3){set_anim(h,124,tr3_i16(h->level->animations.data+124*32+16)+17);h->state=h->goal=44;}
   else{set_anim(h,t.exit==1?108:114,-1);h->state=h->goal=t.exit==1?13:33;h->water=t.exit==1?1:2;h->hands_busy=w->pistols.status=0;w->course.vehicle=-1;p->health=0;if(t.exit==2){h->dive_count=11;h->head_yaw=h->head_pitch=h->torso_yaw=h->torso_pitch=0;}Sector s=actor_sector(h,h->x,h->y+(t.exit==2?-381:0),h->z);if(s.room>=0)h->room=s.room;}
  }
  p->speed=(int16_t)(p->item_flags[0]>>16);p->pitch=(int16_t)(p->pitch+(p->item_flags[2]>>16));p->yaw=(int16_t)(p->yaw+(p->item_flags[1]>>16));p->roll=(int16_t)(p->item_flags[1]>>12);
  if(p->pitch>14560)p->pitch=14560;if(p->pitch< -14560)p->pitch=-14560;
  p->x+=(((p->speed*sine(p->yaw))>>14)*sine(p->pitch+16384))>>14;p->y-=(p->speed*sine(p->pitch))>>14;p->z+=(((p->speed*sine(p->yaw+16384))>>14)*sine(p->pitch+16384))>>14;
 }
 int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->floor=s.floor;
 if((p->open&9)==1){Tr3Home at=*h;at.room=room;at.x=p->x;at.y=p->y;at.z=p->z;int surface=water_height(&at);
  if(surface!=-32512 && (!(h->level->rooms[p->room].flags&1) || surface-p->y>=-210)){
   if(surface-p->y>=-210)p->y=surface+210;if(!(p->open&2)){world_sound(h,36,h->room,h->x,h->y,h->z,2);p->open&=~4;}p->open|=2;
  }else p->open&=~2;
  if(h->health>=0){if(p->open&2){h->air+=10;if(h->air>1800)h->air=1800;}else if(--h->air<0){h->air=-1;h->health=(int16_t)(h->health-5);}}
 }
 Tr3Home at=*h;at.x=p->x;at.y=p->y;at.z=p->z;at.room=room;world_triggers(&at,room);
 if(w->course.vehicle<0)return 0;
 if(!(p->open&8)){
  int pos[]={h->x,h->y,h->z},sink[4],*active=NULL,si=w->current_sink-1;if(si>=0 && (unsigned)si<h->level->cameras.count){const uint8_t *a=h->level->cameras.data+16*si;sink[0]=tr3_i32(a);sink[1]=tr3_i32(a+4);sink[2]=tr3_i32(a+8);sink[3]=tr3_i16(a+12);active=sink;}tr3_current_move(pos,w->current_velocity,active);p->x+=w->current_velocity[0]>>8;p->z+=w->current_velocity[1]>>8;w->current_sink=0;
  if((keys&TR3_ACTION) && (p->open&1) && !p->required){upv_fire(h,p);p->required=15;}
  p->room=h->room=room;world_link_room(w,p);h->x=p->x;h->y=p->y+128;h->z=p->z;h->pitch=p->pitch;h->yaw=p->yaw;h->roll=p->roll;
 }
 Tr3HomeItem a;quad_rider_copy(h,&a,1);world_animate(h->level,&a);quad_rider_copy(h,&a,0);upv_collision(h,p);
 if(p->open&8){p->item_flags[2]=0;p->animation=5;p->frame=tr3_i16(h->level->animations.data+32*(gb+5)+16);p->state=p->goal=5;p->fall=p->speed=0;p->gravity=1;world_animate(h->level,p);}
 else{if(p->open&1)world_sound(h,346,p->room,p->x,p->y,p->z,((unsigned)(uint16_t)p->speed<<16)|0x1000006u);p->animation=h->animation+gb-rb;p->frame=h->frame+tr3_i16(h->level->animations.data+32*p->animation+16)-tr3_i16(anim(h)+16);int settings[]={0,(p->open&2)?-10920:0,1536,10,0};memcpy(h->camera_control,settings,sizeof settings);h->camera_control_valid=1;}
 return 1;
}
_Static_assert(sizeof(Tr3UpvWakes)==sizeof(Tr3KayakWakes),"Vehicle wake save layout");
const Tr3UpvWakes *tr3_home_upv_wakes(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w?&w->upv_wakes:NULL;}
static void world_upv_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+index;Tr3UpvWakes *wake=&w->upv_wakes;
 if(w->course.vehicle==index){
  p->age=(int16_t)(p->age+(p->item_flags[0]?p->item_flags[0]>>12:364));
  if(p->item_flags[0]){
   int point[3];upv_point(h,p,3,0,0,0,point);point[1]+=128;int sprite=0;for(unsigned k=0;k<h->level->sequences.count;k++){const uint8_t *s=h->level->sequences.data+8*k;if(tr3_u32(s)==296)sprite=tr3_i16(s+6);}
   Tr3Spark spark;tr3_upv_mist(&spark,&w->control_random,point,abs(p->item_flags[0])>>16,(int16_t)(p->yaw+32768),sprite,sine);if(h->spark_sink)h->spark_sink(h->sound_user,&spark,1);
   if(!(tr3_nav_random(&w->control_random)&1)){Tr3Home at=*h;at.x=point[0]+(tr3_nav_random(&w->control_random)&63)-32;at.y=point[1];at.z=point[2]+(tr3_nav_random(&w->control_random)&63)-32;at.room=p->room;int room=at.room;creature_sector(h,&room,at.x,at.y,at.z);at.room=room;if(h->frame_sink)h->frame_sink(h->sound_user,&at,TR3_FRAME_UPV_BUBBLE,index,&w->control_random);}
  }
 }
 int from[4];for(int i=0;i<2;i++){
  int shade=31-(tr3_nav_random(&w->control_random)&3),point[4];upv_point(h,p,0,0,96,256<<(i*6),point);point[3]=p->room;
  if(!i)memcpy(from,point,sizeof from);else gun_clip(h,from,point);
  int light[]={point[0],point[1],point[2],16+i*8,shade,shade,shade};if(h->light_sink)h->light_sink(h->sound_user,light);
 }
 if(!((w->statistics.ticks*4)&15) && p->item_flags[0])for(int side=0;side<2;side++){
  if(!world_active(p))continue;Tr3UpvWake *v=&wake->points[wake->cursor][side];if(v->life)continue;v->life=32;
  for(int j=0;j<2;j++){int point[3];upv_point(h,p,side+1,j?0:side?128:-128,0,-64,point);v->x[j]=point[0];v->y[j]=point[1]+128;v->z[j]=point[2];}if(side)wake->cursor=(wake->cursor+1)&31;
 }
 if(p->item_flags[0]){if(wake->shade<16)wake->shade++;}else if(wake->shade)wake->shade--;
 if(p->required)p->required--;
 for(int i=0;i<32;i++)for(int side=0;side<2;side++)if(wake->points[i][side].life)wake->points[i][side].life--;
}
