/* PulseLight 459df0: saved phase advances only while its trigger is active. */
static void world_luds_pulse(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(!world_active(p))return;
 p->item_flags[0]=(p->item_flags[0]+1)&63;
 if(p->item_flags[0]<3){int rg=31-(tr3_nav_random(&w->control_random)&1),blue=31-(tr3_nav_random(&w->control_random)&3);
  int light[]={p->x,p->y,p->z,16,rg,rg,blue};if(h->light_sink)h->light_sink(h->sound_user,light);
 }
}
/* Pendulum 46e6f0. The five authored Lud's Gate items use the plain branch. */
static void world_luds_pendulum(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(!world_active(p))return;
 if(p->touch){
  h->health=(int16_t)(h->health-50);h->hit=1;
  if(!p->item_flags[0]){
   int x=h->x+(tr3_nav_random(&w->control_random)-16384)/256;
   int z=h->z+(tr3_nav_random(&w->control_random)-16384)/256;
   int y=h->y-tr3_nav_random(&w->control_random)/44;
   int yaw=h->yaw+(tr3_nav_random(&w->control_random)-16384)/8;
   jungle_blood(h,x,y,z,yaw);
  }else if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_LARA_BURN,0,&w->control_random);
 }
 int room=p->room;Sector s=creature_sector(h,&room,p->x,p->y,p->z);p->floor=s.floor;p->room=room;world_link_room(w,p);
 world_animate(h->level,p);
}
