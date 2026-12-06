/* Owned FireHarpoon 445820 and ControlHarpoonBolt 4459b0. */
static void harpoon_fire(Tr3Home *h){
 HomeWorld *w=h->level->home_world;if(w->arsenal.ammo[3]<=0)return;
 unsigned n=h->level->items.count;while(n<w->count && w->items[n].status!=3)n++;if(n==w->count){if(n>=world_capacity(h->level))return;w->count++;}
 Tr3HomeItem *p=w->items+n;memset(p,0,sizeof *p);p->object=310;p->room=h->room;p->linked_room=p->other_room=-1;
 int point[]={-2,373,77};gun_point(h,1,point);p->x=point[0];p->y=point[1];p->z=point[2];
 const uint8_t *m=tr3_model(h->level,310);p->animation=m?tr3_u16(m+16):0;const uint8_t *a=h->level->animations.data+32*p->animation;p->frame=tr3_i16(a+16);p->state=p->goal=tr3_i16(a+6);
 if(w->pistols.target>=0 && (unsigned)w->pistols.target<w->count){int to[3];gun_target_point(h->level,w->items+w->pistols.target,to);int dx=to[0]-p->x,dz=to[2]-p->z;p->yaw=(int16_t)tr3_angle(dz,dx);p->pitch=(int16_t)-tr3_angle((int)sqrt((double)dx*dx+(double)dz*dz),to[1]-p->y);}
 else{p->pitch=(int16_t)(h->pitch+h->torso_pitch);p->yaw=(int16_t)(h->yaw+h->torso_yaw);}
 p->fall=(-256*sine(p->pitch))>>14;p->speed=(256*sine(p->pitch+16384))>>14;p->health=256;world_activate(w,p);world_link_room(w,p);w->arsenal.ammo[3]--;w->statistics.shots++;
}
static void harpoon_kill(HomeWorld *w,Tr3HomeItem *p){world_deactivate(w,p);p->status=3;p->room=255;world_link_room(w,p);}
static void world_harpoon_control(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;int ox=p->x,oz=p->z;
 p->z+=(p->speed*sine(p->yaw+16384))>>14;p->x+=(p->speed*sine(p->yaw))>>14;p->y+=p->fall;
 int room=p->room;Sector sector=creature_sector(h,&room,p->x,p->y,p->z);p->room=room;p->floor=sector.floor;world_link_room(w,p);
 for(unsigned before=UINT32_MAX;;){
  Tr3HomeItem *q=NULL;for(unsigned i=0;i<w->count;i++){Tr3HomeItem *v=w->items+i;if(v->room==p->room && v->room_order<before && (!q || v->room_order>q->room_order))q=v;}if(!q)break;before=q->room_order;
  if(q==p || q==w->items+h->level->lara || q->status==3 || q->status==2)continue;
  int object=q->object,enemy=object==49 || object==40 || object==57 || (object==56 || object==39) || object==60 || object==61 || object==62 || object==64 || (object==51 || object==63) || (object==53 || object==65) || (object==22 || object==41) || object==23 || object==27 || object==20 || object==21 || object==26 || object==32 || object==35 || object==36 || object==34 || object==288 || object==37 || object==287 || object==28 || object==29 || object==69 || object==70 || object==71 || object==73 || object==360 || object==361;
  int smash=object>=101 && object<=104;
  int solid=enemy || smash || world_door(object) || world_switch(object) || object==139 || (object>=97 && object<=100) || world_collectible(object) || object==87 || object==94 || object==111;
  if(!solid || !grenade_intersects(p,q,world_item_frame(h->level,q),ox,oz,0))continue;
  if(smash){if(object!=102 || w->campaign_level!=6)projectile_smash(h,q);continue;}
  if(enemy){
   if(q->object==36 && w->puna.shield){int point[]={p->x,p->y,p->z};world_puna_shield_hit(h,q,point);harpoon_kill(w,p);return;}
   for(int n=0;n<3;n++){
    int point[3];point[2]=p->z+256-((tr3_nav_random(&w->control_random)*512)>>15);point[1]=p->y+256-((tr3_nav_random(&w->control_random)*512)>>15);point[0]=p->x+256-((tr3_nav_random(&w->control_random)*512)>>15);
    creature_blood_point(h,p->room,point,0);
   }
   int damage=6<<((unsigned)p->item_flags[0]&31);
   if(q->health>0 && q->health<=damage)w->statistics.kills++;q->health=(int16_t)(q->health-damage);q->hit=1;HomeCreature *c=monkey_creature(w,(int)(q-w->items));if(c)c->hurt=1;w->statistics.hits++;
  }
  harpoon_kill(w,p);return;
 }
 if(p->y>=sector.floor || p->y<=sector.ceiling){
  if(p->health==256)p->state=p->pitch;
  if(p->health>=192){int wave=(tr3_visual_trig[(p->health&7)*512]>>1)-1024;p->pitch=(int16_t)(p->state+((wave*(p->health-192))>>6));p->health--;}
  if(!--p->health){harpoon_kill(w,p);return;}p->fall=p->speed=0;
 }else{
  p->roll=(int16_t)(p->roll+6370);int speed=256;
  if(h->level->rooms[p->room].flags&1){
   if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_HARPOON_WATER,(int)(p-w->items),&w->control_random);
   int point[]={p->x,p->y,p->z};projectile_smoke(h,point,64);speed=128;
  }else{p->pitch=(int16_t)(p->pitch-182);if(p->pitch< -16384)p->pitch=-16384;}
  p->fall=(-speed*sine(p->pitch))>>14;p->speed=(speed*sine(p->pitch+16384))>>14;
 }
 room=p->room;creature_sector(h,&room,p->x,p->y,p->z);p->room=room;world_link_room(w,p);
}
