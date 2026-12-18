/* Rotating warning light, owned controller 459b00 and clipped beam 42bda0. */
/* Flip effect 5, 42ee00: 121 flood-sound frames then retire the effect. */
static void world_flood_tick(Tr3Home *h){
 HomeWorld *w=h->level->home_world;if(!w || !w->flood_timer)return;
 int tick=w->flood_timer-1;if(tick>120){w->flood_timer=0;return;}
 world_sound(h,163,h->room,h->x,h->target[1]+abs(tick-30)*100,h->z,0);w->flood_timer++;
}
static void world_london_beacon(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;
 if(!world_active(p))return;
 /* Thames' continuous beacon. Campaign 15 additionally needs its alarm latch. */
 if(w->campaign_level==15 && !(p->item_flags[3]&0x4000))return;
 p->yaw=(int16_t)(p->yaw+2912);
 unsigned a=((p->yaw+0x5800)>>4)&4095;
 int sx=tr3_visual_trig[2*a],sz=tr3_visual_trig[2*a+1];
 int room=p->room;Sector sector=creature_sector(h,&room,p->x,p->y-512,p->z);
 int from[]={p->x,p->y-512,p->z,sector.room},to[]={p->x+sx*2,p->y-512,p->z+sz*2,sector.room};
 if(!gun_clip(h,from,to)){int light[]={to[0],to[1],to[2],8,31,8,0};if(h->light_sink)h->light_sink(h->sound_user,light);}
 int light[]={p->x+(sx>>4),p->y-768,p->z+(sz>>4),6,31,12,0};if(h->light_sink)h->light_sink(h->sound_user,light);
 if(!(w->tony.phase&127))world_sound(h,208,p->room,p->x,p->y,p->z,0);
 p->item_flags[0]=(int16_t)(p->item_flags[0]+1);
 if(p->item_flags[0]>1800){p->item_flags[0]=0;p->item_flags[3]&=~0x4000;}
}
/* Cleaner sectors use an overlay so reservations survive saves without altering level bytes. */
static const uint8_t *cleaner_sector(Tr3Home *h,Tr3HomeItem *p,int x,int z,int *floor){
 int room=p->room;Sector s=creature_sector(h,&room,x,p->y,z);*floor=s.floor;
 return world_sector(h->level,room,x,z);
}
static int cleaner_blocked(Tr3Home *h,const uint8_t *s){
 if(!s || (tr3_u16(s+2)&0x8000))return 1;
 HomeWorld *w=h->level->home_world;
 for(unsigned i=0;i<w->count;i++)if(w->items[i].object==58 && w->items[i].door_sectors[0]==s)return 1;
 return 0;
}
/* Attached electric spark, owned 41d0b0. */
static void cleaner_spark(Tr3Spark *s,uint32_t *seed,int index,int node){
 memset(s,0,sizeof *s);s->on=1;
 s->sr=s->sg=s->sb=(tr3_nav_random(seed)&63)+192;
 s->db=(tr3_nav_random(seed)&63)+192;s->dg=s->sb>>1;s->dr=s->sb>>2;
 s->fade=s->fade_black=8;s->life=s->start_life=(tr3_nav_random(seed)&7)+20;s->blend=2;s->dynamic=255;
 s->x=(tr3_nav_random(seed)&31)-16;s->y=(tr3_nav_random(seed)&31)-16;s->z=(tr3_nav_random(seed)&31)-16;
 s->vx=(tr3_nav_random(seed)&255)*4-512;s->vy=(tr3_nav_random(seed)&7)-4;s->vz=(tr3_nav_random(seed)&255)*4-512;
 s->friction=4;s->flags=0x1082;s->fx=(uint8_t)index;s->pad[0]=(uint8_t)node;s->scalar=1;
 int size=(tr3_nav_random(seed)&3)+4;s->sw=s->width=s->sh=s->height=size;s->dw=s->dh=size>>1;s->gravity=(tr3_nav_random(seed)&3)+4;
}
void tr3_home_cleaner_point(Tr3Home *h,unsigned index,int node,int out[3]){
 HomeWorld *w=h->level->home_world;if(!w || index>=w->count || node<9 || node>11){memset(out,0,3*sizeof *out);return;}
 creature_point(h,w->items+index,5+4*(node-9),-160,-8,16,out);
}
static void world_cleaner_control(Tr3Home *h,int index){
 HomeWorld *w=h->level->home_world;Tr3HomeItem *p=w->items+index;HomeCreature *c=monkey_creature(w,index);
 if(!c || (!c->enabled && !creature_enable_jungle(h,c,0)) || !p->item_flags[2])return;
 if(p->status==3)p->status=1;
 if(p->yaw&0x3fff)p->yaw=(int16_t)(p->yaw+p->item_flags[0]);
 else{
  int dx=p->yaw==16384?1:p->yaw==-16384?-1:0,dz=p->yaw==0?1:p->yaw==-32768?-1:0;
  int center=((dx?p->x:p->z)&1023)==512;
  if(center){
   if(p->item_flags[1]==1){p->door_sectors[0]=NULL;p->item_flags[1]=0;}
   int floor;const uint8_t *s=cleaner_sector(h,p,p->x-dz*1024,p->z+dx*1024,&floor);int left=floor==p->y && !cleaner_blocked(h,s);
   s=cleaner_sector(h,p,p->x+dx*1024,p->z+dz*1024,&floor);int forward=floor==p->y && !cleaner_blocked(h,s);
   if(!forward && !left && p->item_flags[0]>0){p->yaw=(int16_t)(p->yaw+1024);p->item_flags[0]=1024;}
   else if((!forward && !left && p->item_flags[0]<0) || (left && p->item_flags[0]>0)){p->yaw=(int16_t)(p->yaw-1024);p->item_flags[0]=-1024;}
   else{p->x+=dx*p->item_flags[2];p->z+=dz*p->item_flags[2];p->item_flags[0]=1024;p->door_sectors[0]=cleaner_sector(h,p,p->x+dx*1024,p->z+dz*1024,&floor);p->item_flags[1]=1;}
   Tr3Home trigger=*h;trigger.x=p->x;trigger.y=p->y;trigger.z=p->z;int room=p->room;creature_sector(h,&room,p->x,p->y,p->z);trigger.room=room;
   trigger.switch_track=0;
   if(world_triggers_kind(&trigger,room,1)){p->item_flags[2]=0;world_sound(h,131,p->room,p->x,p->y,p->z,0);}
   if(trigger.switch_track)h->switch_track=trigger.switch_track;
  }else{p->x+=dx*p->item_flags[2];p->z+=dz*p->item_flags[2];}
 }
 if((p->touch&0xfffc) && !h->burning){h->health=0;h->burning=1;p->item_flags[2]=0;world_sound(h,131,p->room,p->x,p->y,p->z,0);}
 world_animate(h->level,p);int room=p->room;creature_sector(h,&room,p->x,p->y,p->z);p->room=room;world_link_room(w,p);world_sound(h,191,p->room,p->x,p->y,p->z,0);
 /* Thames has one cleaner. Pack the three original global spark timers in its saved item. */
 for(int n=0;n<3;n++){
  int count=(p->item_flags[3]>>(8*n))&255,r=tr3_nav_random(&w->control_random)&7;
  if(!r && !count)count=(tr3_nav_random(&w->control_random)&7)+4;else if(count)count--;else continue;
  p->item_flags[3]=(p->item_flags[3]&~(255<<(8*n)))|(count<<(8*n));int at[3];tr3_home_cleaner_point(h,index,n+9,at);
  if(abs(h->x-at[0])<=20480 && abs(h->z-at[2])<=20480){Tr3Spark s;cleaner_spark(&s,&w->control_random,index,n+9);gun_spark(h,&s);}
  for(int k=0;k<3;k++)at[k]+=(tr3_nav_random(&w->control_random)&31)-16;
  int blue=(tr3_nav_random(&w->control_random)&15)+16,light[]={at[0],at[1],at[2],10,blue>>2,blue>>1,blue};if(h->light_sink)h->light_sink(h->sound_user,light);
 }
}
