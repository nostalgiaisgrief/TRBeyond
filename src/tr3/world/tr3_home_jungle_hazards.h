/* Jungle objects reconstructed from owned PC callbacks: rolling ball 46dd50,
   spike wall 46d500, spikes 46e3d0, crystal 45ce70. */
static void jungle_blood(Tr3Home *h,int x,int y,int z,int yaw){
 HomeWorld *w=h->level->home_world;Tr3Spark sparks[13];int point[]={x,y,z};int n=winston_blood(sparks,&w->control_random,point,yaw);
 if(w->impact_count+n<=32){memcpy(w->impacts+w->impact_count,sparks,(size_t)n*sizeof *sparks);w->impact_count+=n;}
 if(h->spark_sink)h->spark_sink(h->sound_user,sparks,n);
}
static void world_crystal(Tr3Home *h,Tr3HomeItem *p){
 if(p->status==3 || (p->flags&0x8000))return;
 if(p->object==241 || p->object==240 || p->object==242 || p->object==243){p->yaw=(int16_t)(p->yaw+1024);p->item_flags[0]=(p->item_flags[0]+1)&63;int green=abs(tr3_visual_trig[p->item_flags[0]*128]>>7);if(green>31)green=31;int light[]={p->x,p->y,p->z,8,0,green,green>>1};if(h->light_sink)h->light_sink(h->sound_user,light);return;}
 if(!p->item_flags[1]){p->item_flags[1]=1;p->item_flags[2]=(int16_t)p->y;}
 p->yaw=(int16_t)(p->yaw+1024);p->item_flags[0]=(p->item_flags[0]+1)&63;
 int sn=tr3_visual_trig[p->item_flags[0]*128],green=abs(sn>>7);if(green>31)green=31;
 p->y=p->item_flags[2]-abs(sn>>4)-64;
 int light[]={p->x,p->y,p->z,8,0,green,0};if(h->light_sink)h->light_sink(h->sound_user,light);
 if(abs(p->x-h->x)<256 && abs(p->z-h->z)<256 && abs(p->y-h->y)<1024){
  h->poison=0;h->health=(int16_t)(h->health+500);if(h->health>1000)h->health=1000;
  world_sound(h,116,h->room,h->x,h->y,h->z,0);p->status=3;p->flags|=0x8000;world_deactivate(h->level->home_world,p);
 }
}
static void world_spike_wall(Tr3Home *h,Tr3HomeItem *p){
 if(world_active(p) && p->status!=2){
  int x=p->x+(sine(p->yaw)>>10),z=p->z+(sine(p->yaw+16384)>>10),room=p->room;
  Sector s=creature_sector(h,&room,x,p->y,z);
  if(s.floor!=p->y){p->status=2;world_sound_stop(h,147);}
  else{p->x=x;p->z=z;p->room=room;world_link_room(h->level->home_world,p);world_sound(h,147,p->room,p->x,p->y,p->z,0);}
 }
 if(p->touch){h->health=(int16_t)(h->health-20);h->hit=1;for(int n=0;n<3;n++)jungle_blood(h,h->x,h->y-512,h->z,p->yaw);p->touch=0;world_sound(h,56,p->room,p->x,p->y,p->z,0);}
}
static void world_rolling_ball(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;
 if(p->status==1){
  if(p->goal==2){world_animate(h->level,p);return;}
  if(p->y<p->floor){if(!p->gravity){p->gravity=1;p->fall=-10;}}
  else if(!p->state)p->goal=1;
  int ox=p->x,oz=p->z;world_animate(h->level,p);int room=p->room;
  Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->room=room;p->floor=s.floor;world_link_room(w,p);
  Tr3Home trigger=*h;trigger.x=p->x;trigger.y=p->y;trigger.z=p->z;trigger.room=p->room;world_triggers_kind(&trigger,p->room,1);
  if(p->y>=p->floor-256){p->gravity=0;p->fall=0;p->y=p->floor;world_sound(h,147,p->room,p->x,p->y,p->z,0);
   int angle=tr3_angle(h->target[2]-h->eye[2],h->target[0]-h->eye[0]),perspective=w->camera_perspective?w->camera_perspective:381;
   int dx=h->eye[0]+((perspective*sine(angle))>>14)-p->x,dz=h->eye[2]+((perspective*sine(angle+16384))>>14)-p->z;
   int distance=(int)sqrt((double)dx*dx+(double)dz*dz);if(distance<10240)w->camera_bounce=(distance-10240)*40/10240;}
  int reach=p->object==89?1088:320,height=p->object==89?2112:832;
  int x=p->x+((reach*sine(p->yaw))>>14),z=p->z+((reach*sine(p->yaw+16384))>>14);
  room=p->room;s=creature_sector(h,&room,x,p->y,z);int floor=s.floor;
  room=p->room;s=creature_sector(h,&room,x,p->y-height,z);
  if(floor<p->y || s.ceiling>p->y-height){p->status=2;p->x=ox;p->z=oz;p->y=p->floor;p->fall=p->speed=p->touch=0;world_sound_stop(h,147);}
 }else if(p->status==2 && !world_active(p)){
  const uint8_t *raw=h->level->items.data+24*(p-w->items),*model=tr3_model(h->level,p->object);
  p->x=tr3_i32(raw+4);p->y=tr3_i32(raw+8);p->z=tr3_i32(raw+12);p->room=tr3_u16(raw+2);p->status=0;
  p->animation=tr3_u16(model+16);const uint8_t *a=h->level->animations.data+32*p->animation;p->frame=tr3_i16(a+16);p->state=p->goal=tr3_i16(a+6);p->required=0;
  world_deactivate(w,p);world_link_room(w,p);
 }
}
static void world_jungle_hazard_hit(Tr3Home *h,Tr3HomeItem *p,int state,HomeContact *coll){
 HomeWorld *w=h->level->home_world;
  /* TR3 PC DoorCollision 41ec90 keeps the animated panel solid even
     when its portal is open. Only a moving door can make Lara flinch. */
  if(world_door(p->object)){
   if(creature_push_enabled(state))creature_push_spaz(h,p,coll,p->state!=p->goal && creature_spaz_enabled(state));
   return;
  }
  if(p->object==120){if(p->status!=1 && creature_push_enabled(state))creature_push(h,p,coll);return;}
  if(p->object==106){if(h->water!=1){int push=creature_push_enabled(state);creature_contact_response(h,p,coll,(push?0x10:0)|(push && creature_spaz_enabled(state)?0x20:0));}return;}
  if(p->object==110){world_train_hit(h,p);return;}
  if(p->object==101){if(creature_push_enabled(state))creature_push(h,p,coll);return;}
  if(p->object==282 || p->object==86 || p->object==121 || (p->object>=349 && p->object<=353) || p->object==373 || p->object==58 || p->object==106 || p->object==119 || p->object==120 || p->object==90 || p->object==94 || p->object==107 || p->object==108 || p->object==111 || p->object==116){if(creature_push_enabled(state) && p->object!=90 && (p->object!=94 || p->status!=1))creature_push(h,p,coll);return;}
  if(p->object==114 || ((p->object==88 || p->object==89) && p->status!=1)){if(creature_push_enabled(state))creature_push(h,p,coll);return;}
  if(p->object==87){
   if(h->health<0)return;
   int blood=tr3_nav_random(&w->control_random)/24576;
   if(h->gravity){if(h->fall>6){h->health=-1;blood=20;}}else if(h->speed<30)return;
   h->health=(int16_t)(h->health-15);
   for(int n=0;n<blood;n++){int x=h->x+(tr3_nav_random(&w->control_random)-16384)/256,z=h->z+(tr3_nav_random(&w->control_random)-16384)/256,y=h->y-tr3_nav_random(&w->control_random)/64,yaw=tr3_nav_random(&w->control_random);jungle_blood(h,x,y,z,yaw);}
   if(h->health<=0){set_anim(h,149,-1);h->state=h->goal=8;h->gravity=0;h->y=p->y;}
  }else if(h->gravity){
   if(creature_push_enabled(state))creature_push(h,p,coll);h->health=(int16_t)(h->health-100);
   int dx=h->x-p->x,dy=h->y-p->y+162,dz=h->z-p->z,d=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz);if(d<512)d=512;
   jungle_blood(h,p->x+dx*512/d,p->y-512+dy*512/d,p->z+dz*512/d,p->yaw);
  }else{
   h->hit=1;if(h->health<=0)return;h->health=-1;h->yaw=p->yaw;h->roll=h->pitch=0;set_anim(h,139,-1);h->state=h->goal=46;h->camera_control[0]=30940;h->camera_control[1]=-4550;h->camera_control[4]=1;
   for(int n=0;n<15;n++){int x=h->x+(tr3_nav_random(&w->control_random)-16384)/256,z=h->z+(tr3_nav_random(&w->control_random)-16384)/256,y=h->y-tr3_nav_random(&w->control_random)/64,yaw=p->yaw+(tr3_nav_random(&w->control_random)-16384)/8;jungle_blood(h,x,y,z,yaw);}
  }
}
static void world_jungle_hazard_contacts(Tr3Home *h,int state,int oldx,int oldy,int oldz){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || (unsigned)h->room>=h->level->room_count)return;
 const Tr3Room *room=h->level->rooms+h->room;
 HomeContact coll={0};coll.radius=100;coll.old[0]=oldx;coll.old[1]=oldy;coll.old[2]=oldz;
 for(unsigned i=0;i<w->count;i++){
  Tr3HomeItem *p=w->items+i;
  int adjacent=p->room==h->room;
  for(unsigned j=0;!adjacent && j<room->portals.count;j++)adjacent=p->room==tr3_u16(room->portals.data+32*j);
  if(!adjacent || (p->object==101 && (p->flags&0x100)) || (p->object==120 && p->status==2))continue;
  if((!world_door(p->object) && p->object!=282 && p->object!=86 && p->object!=121 && (p->object<349 || p->object>353) && p->object!=373 && p->object!=110 && p->object!=101 && p->object!=58 && p->object!=106 && p->object!=119 && p->object!=120 && p->object!=87 && p->object!=88 && p->object!=89 && p->object!=114 && p->object!=90 && p->object!=94 && p->object!=107 && p->object!=108 && p->object!=111 && p->object!=116) || p->status==3 || abs(h->x-p->x)>=4096 || abs(h->y-p->y)>=4096 || abs(h->z-p->z)>=4096 || !creature_bounds(h,p,100))continue;
  p->touch=(int)creature_touch(h,p);if(!p->touch)continue;
  world_jungle_hazard_hit(h,p,state,&coll);
 }
}


static void world_fish_blood(void *user,int x,int y,int z,uint32_t *seed){
 Tr3Home at=*(Tr3Home *)user;at.x=x;at.y=y;at.z=z;
 if(at.water_sink)at.water_sink(at.sound_user,&at,2,seed);
}
static void world_fish_control(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;int n=p->health;
 if((unsigned)n>=8 || w->fish.shoal[n].yrange<=0)return;
 Tr3FishTarget target={.aggressive=p->object==338,.attack=p->object==338 && h->room==p->room,.x=p->x,.y=p->y,.z=p->z,.enemy_x=h->x,.enemy_y=h->y,.enemy_z=h->z,.cooldown=w->fish_cooldown,.blood=world_fish_blood,.user=h};
 Tr3Home feeding=*h;
 if(w->campaign_level==6 && p->object==338)for(unsigned i=0;i<w->count;i++){Tr3HomeItem *q=w->items+i;if(q->object==38 && q->item_flags[1]){target.attack=2;target.enemy_x=q->x;target.enemy_y=q->y;target.enemy_z=q->z;feeding.room=q->room;target.user=&feeding;break;}}
 fish_tick_target(&w->fish,n,&w->control_random,&target);w->fish_cooldown=target.cooldown;if(target.attack!=2)h->health=(int16_t)(h->health-target.damage);
}
