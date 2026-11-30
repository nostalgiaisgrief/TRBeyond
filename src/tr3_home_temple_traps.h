/* Owned controllers: ceiling spikes 46d650, blade 46db30, falling ceiling 46eb20. */
static void world_temple_trap(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;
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
