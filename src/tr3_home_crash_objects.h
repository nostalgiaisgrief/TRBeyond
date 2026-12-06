/* Owned CarcassControl 41fd50. Crash has a single carcass; its saved
   item_flags[1] retains the original global feeding-target latch. */
static void world_carcass_control(Tr3Home *h,Tr3HomeItem *p){
 if(p->status!=1)return;HomeWorld *w=h->level->home_world;int old_room=p->room;
 p->y+=p->fall;Tr3Home probe=*h;probe.room=p->room;Sector s=actor_sector(&probe,p->x,p->y,p->z);p->room=s.room;world_link_room(w,p);
 if(p->y>=s.floor){p->y=s.floor;p->fall=0;p->roll=16384;return;}
 p->roll=(int16_t)(p->roll+p->fall);int wet=h->level->rooms[p->room].flags&1,was_wet=h->level->rooms[old_room].flags&1;
 p->fall=(int16_t)(p->fall+(wet?1:8));int maximum=was_wet?64:512;if(p->fall>maximum)p->fall=maximum;
 if(wet && !was_wet){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_CARCASS_WATER,(int)(p-w->items),&w->control_random);p->fall=16;p->y=h->level->rooms[p->room].top+1;}
 p->item_flags[1]=wet!=0;
}
/* EarthQuake 458660: the rumble periodically activates an authored ceiling
   or flame emitter in the same room, in original room-list order. */
static void world_earthquake_control(Tr3Home *h,Tr3HomeItem *p){
 if(!world_active(p))return;HomeWorld *w=h->level->home_world;
 if(!p->item_flags[1])p->item_flags[1]=100;
 if(!p->item_flags[2] && abs(p->item_flags[0]-p->item_flags[1])<16){
  int low=p->item_flags[1]==20;p->item_flags[1]=low?100:20;p->item_flags[2]=(tr3_nav_random(&w->control_random)&127)+(low?90:30);
 }
 if(p->item_flags[2])p->item_flags[2]--;
 int amount=(tr3_nav_random(&w->control_random)&7)+2;p->item_flags[0]=(int16_t)(p->item_flags[0]+(p->item_flags[0]>p->item_flags[1]?-amount:amount));
 world_sound(h,107,-1,0,0,0,((uint32_t)p->item_flags[0]<<16)+0x1000004);w->camera_bounce=-p->item_flags[0];
 int r=tr3_nav_random(&w->control_random);if(r>=1024)return;int object=r<512?330:107;
 for(unsigned before=UINT32_MAX;;){Tr3HomeItem *q=NULL;for(unsigned i=0;i<w->count;i++){Tr3HomeItem *v=w->items+i;if(v->room==p->room && v->room_order<before && (!q || v->room_order>q->room_order))q=v;}if(!q)return;before=q->room_order;
  if(q->object==object && q->status!=1 && q->status!=2){world_activate(w,q);q->flags=0x3e00;q->timer=0;return;}
 }
}
