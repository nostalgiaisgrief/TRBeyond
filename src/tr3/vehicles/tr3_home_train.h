/* Owned train object 110: 46cf40, GetTrainFloor 46d150, collision 46d1f0.
   Unused train fields hold the one-shot forced camera without changing saves. */
static int train_floor(Tr3Home *h,Tr3HomeItem *p,int forward){
 int room=p->room,x=p->x+((sine(p->yaw)*forward)>>14),z=p->z+((sine(p->yaw+16384)*forward)>>14),y=p->y-((sine(p->pitch)*forward)>>14);
 return creature_sector(h,&room,x,y,z).floor;
}
static void world_train_control(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(!world_active(p))return;
 if(!p->item_flags[0])p->item_flags[0]=p->item_flags[1]=260;
 int sn=sine(p->yaw),cs=sine(p->yaw+16384);p->x+=(sn*p->item_flags[1])>>14;p->z+=(cs*p->item_flags[1])>>14;
 int ahead=train_floor(h,p,5120),floor=train_floor(h,p,0);p->y=floor;
 if(floor==-32512){p->status=3;p->flags|=0x8000;world_deactivate(w,p);return;}
 p->y-=32;int room=p->room;creature_sector(h,&room,p->x,p->y,p->z);p->room=room;world_link_room(w,p);p->pitch=(int16_t)((floor-ahead)*2);
 int light[]={p->x+((sn*3072)>>14),p->y,p->z+((cs*3072)>>14),16,31,31,31};if(h->light_sink)h->light_sink(h->sound_user,light);
 if(p->item_flags[1]==260)world_sound(h,148,p->room,p->x,p->y,p->z,2);
 else{
  p->item_flags[1]=(int16_t)(p->item_flags[1]-48);if(p->item_flags[1]<0)p->item_flags[1]=0;
  int forced=0;for(unsigned i=0;i<w->count;i++)if(w->items[i].object==110 && w->items[i].item_flags[3])forced=1;
  if(!forced){p->health=p->x+((sn*8192)>>14);p->box=p->z+((cs*8192)>>14);p->other_room=p->room;p->floor=creature_sector(h,&p->other_room,p->health,p->y-512,p->box).floor;p->item_flags[3]=1;}
 }
}
static void world_train_hit(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;const uint8_t *extra=tr3_model(h->level,13);if(!extra)return;
 world_sound(h,41,h->room,h->x,h->y,h->z,2);world_sound(h,53,h->room,h->x,h->y,h->z,2);world_sound_stop(h,148);
 set_anim(h,tr3_u16(extra+16),-1);h->state=h->goal=11;h->health=0;h->gravity=h->fall=h->speed=0;h->yaw=p->yaw;advance(h);
 w->shiva_lara_extra=3;w->pistols.status=1;w->gun_type=0;w->pistols.target=-1;h->hands_busy=1;p->item_flags[1]=160;
 int point[]={h->x+((sine(p->yaw)*256)>>14),h->y-512,h->z+((sine(p->yaw+16384)*256)>>14)};
 for(int i=0;i<15;i++){int at[3];at[2]=point[2]+256-((tr3_nav_random(&w->control_random)*512)>>15);at[1]=point[1]+256-((tr3_nav_random(&w->control_random)*512)>>15);at[0]=point[0]+256-((tr3_nav_random(&w->control_random)*512)>>15);creature_blood_point(h,h->room,at,p->yaw);}
}
static void world_breakable_control(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;if(p->flags&0x100)return;
 if(w->course.vehicle<0){if(!p->touch)return;p->touch=0;if(abs((sine(h->yaw-p->yaw+16384)*h->speed)>>14)<50)return;}
 else if(abs(h->x-p->x)>512 || abs(h->y-p->y)>512 || abs(h->z-p->z)>512)return;
 projectile_smash(h,p);
}
