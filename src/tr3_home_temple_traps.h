/* DoLotsOfBlood 42e3b0: Z/Y/X scatter precedes each blood allocation. */
static void world_fan_blood(Tr3Home *h,const Tr3HomeItem *p,int count){
 HomeWorld *w=h->level->home_world;for(int i=0;i<count;i++){int point[3];point[2]=h->z+256-((tr3_nav_random(&w->control_random)*512)>>15);point[1]=h->y-256-((tr3_nav_random(&w->control_random)*512)>>15);point[0]=h->x+256-((tr3_nav_random(&w->control_random)*512)>>15);creature_blood_point(h,h->room,point,p->yaw+16384);}
}
/* Owned controllers: ceiling spikes 46d650, blade 46db30, falling ceiling 46eb20. */
static void world_temple_trap(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;
 /* Spinning blade 46d7c0. The owned executable only reads/clears 62711c;
    no instruction sets that suppression global, so contact always damages. */
 if(p->object==106){
  if(p->touch){h->health=(int16_t)(h->health-50);h->hit=1;for(int i=0;i<3;i++){int point[3];point[2]=h->z+256-((tr3_nav_random(&w->control_random)*512)>>15);point[1]=h->y-256-((tr3_nav_random(&w->control_random)*512)>>15);point[0]=h->x+256-((tr3_nav_random(&w->control_random)*512)>>15);creature_blood_point(h,h->room,point,h->yaw);}}
  world_animate(h->level,p);return;
 }
 /* Fan (119), GeneralControl 46d340. Thames contact is lethal. */
 if(p->object==119 || p->object==120){
  if(world_active(p) && !(p->flags&0x100)){
   p->goal=0;
   if(p->touch&6){
    if(w->campaign_level==9){h->health=-1;tr3_nav_random(&w->control_random);world_fan_blood(h,p,5);}
    else h->health=(int16_t)(h->health-200);
    h->hit=1;tr3_nav_random(&w->control_random);world_fan_blood(h,p,3);
   }else world_sound(h,p->object==119?215:217,p->room,p->x,p->y,p->z,p->object==119);
  }else if(p->goal!=1){if(p->object==119)world_sound(h,216,p->room,p->x,p->y,p->z,1);p->goal=1;}
  world_animate(h->level,p);if(p->status==2)world_deactivate(w,p);return;
 }
 /* Falling block 46e890: the support remains until the falling state,
    and activation only arms the block when Lara is standing on its top. */
 if(p->object==83){
  if(!p->state){if(h->y!=p->y-512){p->status=0;world_deactivate(w,p);return;}p->goal=1;}
  else if(p->state==1)p->goal=2;
  else if(p->state==2 && p->goal!=3)p->gravity=1;
  world_animate(h->level,p);if(p->status==2){world_deactivate(w,p);return;}
  int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->floor=s.floor;p->room=room;world_link_room(w,p);
  if(p->state==2 && p->y>=p->floor){p->gravity=0;p->goal=3;p->y=p->floor;p->fall=0;}return;
 }
 /* Rolling blade 46d850: a missing floor ahead reverses the blade after
    its return animation. It does not use the rolling-ball clearance. */
 if(p->object==108){
  int moving=p->state==2;
  if(moving){
   if(p->goal!=1){int room=p->room;Sector s=creature_sector(h,&room,p->x+((1536*sine(p->yaw))>>14),p->y,p->z+((1536*sine(p->yaw+16384))>>14));if(s.floor==-32512)p->goal=1;}
   if(p->touch){h->health=(int16_t)(h->health-100);h->hit=1;for(int n=0;n<2;n++)jungle_blood(h,h->x,h->y-512,h->z,h->yaw);}
  }else if(world_active(p))p->goal=2;
  world_animate(h->level,p);int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->y=p->floor=s.floor;p->room=room;world_link_room(w,p);
  if(moving && p->state==1)p->yaw=(int16_t)(p->yaw+32768);return;
 }
 if(p->object==94){
  p->goal=world_active(p)?1:0;
  if(p->goal && p->state==1 && p->touch){
   h->health=(int16_t)(h->health-400);h->hit=1;
   for(int y=0;y<3;y++)for(int side=0;side<2;side++)creature_blood(h,p,side,side?71:-23,y==0?0:y==1?10:-10,-1718);
  }
  world_animate(h->level,p);return;
 }
 if(p->object==116){
  if(world_active(p) && p->status!=2){int y=p->y+(p->item_flags[0]==1?10:5),room=p->room;Sector s=creature_sector(h,&room,p->x,y,p->z);
   if(s.floor<y+1024){p->status=2;world_sound_stop(h,147);}else{p->y=y;p->room=room;world_link_room(w,p);world_sound(h,147,p->room,p->x,p->y,p->z,0);}}
  if(p->touch){h->health=(int16_t)(h->health-20);h->hit=1;for(int n=0;n<3;n++)jungle_blood(h,h->x,p->y+768,h->z,p->yaw);p->touch=0;world_sound(h,56,p->room,p->x,p->y,p->z,0);}
  if(world_active(p) && p->status!=2 && p->item_flags[0]==1)world_animate(h->level,p);return;
 }
 if(p->object==111){p->goal=world_active(p) && p->state==1?2:1;
  if((p->touch&2) && p->state==2){h->hit=1;h->health=(int16_t)(h->health-100);for(int n=0;n<2;n++)jungle_blood(h,h->x,p->y-256,h->z,h->yaw);}world_animate(h->level,p);return;}
 if(!p->state){p->gravity=1;p->goal=1;}else if(p->state==1 && p->touch){h->health=(int16_t)(h->health-300);h->hit=1;}
 world_animate(h->level,p);if(p->status==2){world_deactivate(w,p);return;}
 int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->floor=s.floor;p->room=room;world_link_room(w,p);
 if(p->state==1 && p->y>=p->floor){p->gravity=0;p->goal=2;p->y=p->floor;p->fall=0;}
}
/* Darts are runtime items (90), allocated from the same free item pool as flares. */
static void world_dart_smoke(Tr3Home *h,int x,int y,int z,int vx,int vz,int hit);
static void world_dart_control(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;
 if(p->object==91){
  if(p->active){if(p->timer>0){p->timer--;return;}p->timer=24;}
  unsigned n=h->level->items.count;while(n<w->count && w->items[n].status!=3)n++;
  if(n==w->count){if(w->count>=world_capacity(h->level))return;w->count++;}
  Tr3HomeItem *q=w->items+n;memset(q,0,sizeof *q);q->object=90;q->room=p->room;q->linked_room=-1;q->other_room=-1;
  int dx=p->yaw==16384?512:p->yaw==-16384?-512:0,dz=p->yaw==0?512:p->yaw==-32768?-512:0;
  q->x=p->x+dx;q->y=p->y-512;q->z=p->z+dz;q->yaw=(int16_t)(p->yaw+32768);q->speed=256;
  const uint8_t *m=tr3_model(h->level,90);q->animation=m?tr3_u16(m+16):0;const uint8_t *a=h->level->animations.data+q->animation*32;q->frame=tr3_i16(a+16);q->state=q->goal=tr3_i16(a+6);
  for(int k=0;k<5;k++){int r=-tr3_nav_random(&w->control_random),vx=dx?(r&1023)*(dx<0?-1:1):0,vz=dz?(r&1023)*(dz<0?-1:1):0;world_dart_smoke(h,q->x,q->y,q->z,vx,vz,0);}
  world_activate(w,q);q->status=1;world_link_room(w,q);world_sound(h,247,q->room,q->x,q->y,q->z,0);return;
 }
 if(p->touch){h->health=(int16_t)(h->health-25);h->poison=(int16_t)(h->poison+160);h->hit=1;jungle_blood(h,p->x,p->y,p->z,h->yaw);p->status=3;p->flags|=0x8000;world_deactivate(w,p);return;}
 int ox=p->x,oz=p->z,speed=(p->speed*sine(p->pitch+16384))>>14;p->z+=(speed*sine(p->yaw+16384))>>14;p->x+=(speed*sine(p->yaw))>>14;p->y-=(p->speed*sine(p->pitch))>>14;
 int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->floor=s.floor;p->room=room;world_link_room(w,p);
 if(p->y>=p->floor){for(int k=0;k<4;k++)world_dart_smoke(h,ox,p->y,oz,0,0,1);p->status=3;p->flags|=0x8000;world_deactivate(w,p);}
}
/* Dart smoke 42d750. Allocation/rendering are supplied by the world sink. */
static void world_dart_smoke(Tr3Home *h,int x,int y,int z,int vx,int vz,int hit){
 if(abs(h->x-x)>16384 || abs(h->z-z)>16384)return;HomeWorld *w=h->level->home_world;Tr3Spark s={0};uint32_t *rng=&w->control_random;
#define R() tr3_nav_random(rng)
 s.on=1;s.sr=16;s.sg=8;s.sb=4;s.dr=64;s.dg=48;s.db=32;s.fade=8;s.fade_black=4;s.life=s.start_life=(R()&3)+32;s.blend=2;s.dynamic=255;
 s.x=x+(R()&31)-16;s.y=y+(R()&31)-16;s.z=z+(R()&31)-16;
 s.vx=hit?(R()&255)-vx-128:vx?-vx:(R()&255)-128;s.vy=-4-(R()&3);s.vz=hit?(R()&255)-vz-128:vz?-vz:(R()&255)-128;
 s.friction=3;s.flags=0x20a;if(R()&1){s.flags|=16;s.rotation=R()&4095;int negative=R()&1;int speed=(R()&15)+16;s.rotation_speed=negative?-speed:speed;}
 s.scalar=1;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *p=h->level->sequences.data+8*i;if(tr3_u32(p)==296){s.sprite=(uint8_t)tr3_i16(p+6);break;}}
 int size=(R()&63)+72;if(hit){size>>=1;s.sw=s.sh=s.width=s.height=(uint8_t)(size>>2);}else{s.sw=s.sh=s.width=s.height=(uint8_t)(size>>4);s.gravity=-4-(R()&3);s.max_y=-4-(R()&3);}s.dw=s.dh=(uint8_t)size;
#undef R
 if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
