/* Owned mounted-gun FireRocket 410af0 and ControlRocket 4461e0.
   Reuse grenade bounds, debris, smoke and explosion primitives, not its motion. */
static void rocket_flame(Tr3Home *h,int index,const int at[3],const int velocity[3]){
 HomeWorld *w=h->level->home_world;Tr3Spark s={0};
#define R() tr3_nav_random(&w->control_random)
 s.on=1;s.sr=s.sg=(R()&31)+48;s.sb=(R()&63)+192;s.dr=(R()&63)+192;s.dg=(R()&63)+128;s.db=32;s.fade=(R()&3)+12;s.fade_black=12;s.life=s.start_life=(R()&3)+28;s.blend=2;s.dynamic=255;
 s.x=at[0]+(R()&31)-16;s.y=at[1];s.z=at[2]+(R()&31)-16;s.vx=velocity[0];s.vy=velocity[1];s.vz=velocity[2];s.friction=0x33;s.flags=0x28a;s.fx=(uint8_t)index;
 if(R()&1){s.flags|=16;s.rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s.rotation_speed=negative?-amount:amount;}
 s.scalar=2;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)s.sprite=(uint8_t)tr3_i16(q+6);}
 s.sw=s.sh=s.width=s.height=(R()&7)+32;s.dw=s.dh=2;
#undef R
 gun_spark(h,&s);
}
static void rocket_local_vector(const Tr3HomeItem *p,int length,int out[3]){
 Tr3HomeItem origin=*p;origin.x=origin.y=origin.z=0;out[0]=out[1]=0;out[2]=length;tr3_home_object_point(&origin,out);
}
/* FireRocket 445f50: the handheld launcher uses ordinary rockets (flag0=0),
   unlike the mounted gun's stronger projectile. */
static void rocket_fire(Tr3Home *h){
 HomeWorld *w=h->level->home_world;if(w->arsenal.ammo[5]<=0)return;
 unsigned n=h->level->items.count;while(n<w->count && w->items[n].status!=3)n++;if(n==w->count){if(n>=world_capacity(h->level))return;w->count++;}
 Tr3HomeItem *p=w->items+n;memset(p,0,sizeof *p);p->object=309;p->room=h->room;p->linked_room=p->other_room=-1;
 int point[]={0,180,72},far[]={0,1204,72},velocity[3];gun_point(h,1,point);gun_point(h,1,far);for(int i=0;i<3;i++)velocity[i]=far[i]-point[i];
 p->x=point[0];p->y=point[1];p->z=point[2];w->gun_smoke[1]=32;
 for(int i=0;i<5;i++){Tr3Spark s;tr3_gun_smoke_weapon(&s,&w->control_random,point,32,0,6,1,velocity);gun_spark(h,&s);}
 const uint8_t *m=tr3_model(h->level,309);p->animation=m?tr3_u16(m+16):0;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);
 p->pitch=(int16_t)(h->pitch+w->pistols.arms[0].pitch);p->yaw=(int16_t)(h->yaw+w->pistols.arms[0].yaw);
 if(!w->pistols.arms[0].lock){p->pitch=(int16_t)(p->pitch+h->torso_pitch);p->yaw=(int16_t)(p->yaw+h->torso_yaw);}
 p->speed=16;world_activate(w,p);p->status=0;world_link_room(w,p);w->arsenal.ammo[5]--;w->statistics.shots++;
 int tail[3];rocket_local_vector(p,-128,tail);for(int i=0;i<8;i++){int v[3];rocket_local_vector(p,-(tr3_nav_random(&w->control_random)&2047),v);for(int k=0;k<3;k++)v[k]-=tail[k];rocket_flame(h,(int)n,tail,v);}
 world_sound(h,105,h->room,h->x,h->y,h->z,0x2000004);
}
static void world_biggun_fire(Tr3Home *h,Tr3HomeItem *gun){
 HomeWorld *w=h->level->home_world;unsigned n=h->level->items.count;while(n<w->count && w->items[n].status!=3)n++;
 if(n==w->count){if(n>=world_capacity(h->level))return;w->count++;}
 Tr3HomeItem *p=w->items+n;memset(p,0,sizeof *p);p->object=309;p->room=h->room;p->linked_room=p->other_room=-1;
 int point[3];creature_point(h,gun,2,0,0,256,point);p->x=point[0];p->y=point[1];p->z=point[2];
 const uint8_t *m=tr3_model(h->level,309);p->animation=m?tr3_u16(m+16):0;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);
 p->pitch=(int16_t)((32-gun->item_flags[0])*182);p->yaw=gun->yaw;p->speed=16;p->item_flags[0]=1;
 world_activate(w,p);p->status=0;world_link_room(w,p);world_sound(h,77,p->room,p->x,p->y,p->z,0);world_sound(h,105,p->room,p->x,p->y,p->z,0x2000004);
 w->gun_smoke[1]=32;int zero[3]={0};for(int i=0;i<5;i++){Tr3Spark s;tr3_gun_smoke_weapon(&s,&w->control_random,point,32,0,6,1,zero);gun_spark(h,&s);}
 int tail[3];rocket_local_vector(p,-128,tail);
 for(int i=0;i<8;i++){int v[3];rocket_local_vector(p,-(tr3_nav_random(&w->control_random)&2047),v);for(int k=0;k<3;k++)v[k]-=tail[k];rocket_flame(h,(int)n,tail,v);}
}
static void world_rocket_control(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;int ox=p->x,oy=p->y,oz=p->z,old_room=p->room,wet=(h->level->rooms[p->room].flags&1)!=0,index=(int)(p-w->items);
 if(wet){if(p->speed>128)p->speed=(int16_t)(p->speed-(p->speed>>2));else{p->speed=(int16_t)(p->speed+(p->speed>>2)+4);if(p->speed>128)p->speed=128;}}
 else if(p->speed<512)p->speed=(int16_t)(p->speed+(p->speed>>2)+4);
 p->roll=(int16_t)(p->roll+((p->speed>>(wet?3:2))+(wet?3:7))*182);
 int tail[3],v[3];rocket_local_vector(p,-128,tail);rocket_local_vector(p,-1536-(tr3_nav_random(&w->control_random)&511),v);for(int k=0;k<3;k++)v[k]-=tail[k];
 if((w->statistics.ticks*4)&4)rocket_flame(h,index,tail,v);
 int point[]={p->x+tail[0],p->y+tail[1],p->z+tail[2]};projectile_smoke(h,point,-1);
 if(wet && h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_ROCKET_BUBBLE,index,&w->control_random);
 int light[7];light[6]=tr3_nav_random(&w->control_random)&7;light[5]=(tr3_nav_random(&w->control_random)&7)+16;light[4]=(tr3_nav_random(&w->control_random)&3)+28;light[3]=14;
 light[2]=point[2]+(tr3_nav_random(&w->control_random)&15)-8;light[1]=point[1]+(tr3_nav_random(&w->control_random)&15)-8;light[0]=point[0]+(tr3_nav_random(&w->control_random)&15)-8;if(h->light_sink)h->light_sink(h->sound_user,light);
 int speed=(p->speed*sine(p->pitch+16384))>>14;p->z+=(speed*sine(p->yaw+16384))>>14;p->x+=(speed*sine(p->yaw))>>14;p->y-=(p->speed*sine(p->pitch))>>14;
 Tr3Home probe=*h;probe.room=p->room;Sector at=actor_sector(&probe,p->x,p->y,p->z);p->room=at.room;p->floor=at.floor;world_link_room(w,p);
 int explode=p->y>=at.floor || p->y<=at.ceiling,radius=explode?(1024<<p->item_flags[0]):0;
 if(!wet && (h->level->rooms[p->room].flags&1) && h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_ROCKET_WATER,index,&w->control_random);
 int rooms[9]={p->room},count=1;for(int plane=0;plane<2;plane++)for(int corner=0;corner<4;corner++){
  probe.room=p->room;Sector s=actor_sector(&probe,p->x+((corner&1)?-4*radius:4*radius),p->y-plane*4*radius,p->z+((corner&2)?-4*radius:4*radius));int found=0;for(int k=0;k<count;k++)found|=rooms[k]==s.room;if(!found)rooms[count++]=s.room;
 }
 for(int pass=0;pass<2;pass++){
  int restart=0;
  for(int r=0;r<count && !restart;r++)for(unsigned before=UINT32_MAX;;){
   Tr3HomeItem *q=NULL;for(unsigned i=0;i<w->count;i++){Tr3HomeItem *v=w->items+i;if(v->room==rooms[r] && v->room_order<before && (!q || v->room_order>q->room_order))q=v;}if(!q)break;before=q->room_order;
   if(q==p || q->object==0 || q->room==255 || q->status==3 || q->status==2)continue;
   int smash=q->object>=101 && q->object<=104;HomeCreature *c=monkey_creature(w,(int)(q-w->items));if(!smash && q->object!=38 && !c)continue;
   if(!grenade_intersects(p,q,world_item_frame(h->level,q),ox,oz,radius))continue;
   if(smash){if(q->object==102 && w->campaign_level==6){if(p->item_flags[0]==1)projectile_smash(h,q);if(!explode){explode=restart=1;radius=1024<<p->item_flags[0];break;}}else projectile_smash(h,q);continue;}
   if(q->object==38){/* 446b3b tests/sets the rocket status, then activates the carcass. */if(p->status!=1){p->status=1;int status=q->status;world_activate(w,q);q->status=status;}continue;}
   int damage=30<<p->item_flags[0];if(q->health>0 && q->health<=damage)w->statistics.kills++;q->health=(int16_t)(q->health-damage);q->hit=1;c->hurt=1;w->statistics.hits++;
   if(q->health<=0){w->statistics.kills++;if(q->object!=49 && q->object!=73 && q->object!=57 && q->object!=36){world_explode_meshes(h,q,~0u,0);if(q->object==35)w->puna.lizard=0;q->health=-16384;q->status=3;q->flags|=0x100;world_deactivate(w,q);c->enabled=0;int id=(int)(c-w->creatures)+1;for(int k=0;k<5;k++)if(w->lot_slots[k]==id)w->lot_slots[k]=0;for(int k=0;k<12;k++)if(w->nonlot_slots[k]==id)w->nonlot_slots[k]=0;
    if(c->carried>=0){Tr3HomeItem *drop=w->items+c->carried;drop->x=(q->x&~511)|512;drop->z=(q->z&~511)|512;drop->room=q->room;int room=q->room;drop->y=creature_sector(h,&room,drop->x,q->y,drop->z).floor;drop->status=0;world_link_room(w,drop);c->carried=-1;}
   }}
   if(!explode){explode=restart=1;radius=1024<<p->item_flags[0];break;}
  }
  if(!restart)break;
 }
 if(!explode)return;
 if(wet){p->x=ox;p->y=oy;p->z=oz;p->room=old_room;world_link_room(w,p);if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_QUAD_EXPLOSION,index,&w->control_random);}
 else for(int i=0;i<3;i++)tr3_home_explosion(h,ox,oy,oz,3,i?-1:-2,0,p->room);
 for(int slot=0;slot<5;slot++){int id=w->lot_slots[slot];if(id>0){HomeCreature *c=w->creatures+id-1;Tr3HomeItem *q=w->items+c->index;int dx=(q->x-p->x)>>6,dy=(q->y-p->y)>>6,dz=(q->z-p->z)>>6;if(q->room==p->room || dx*dx+dy*dy+dz*dz<8000)c->alerted=1;}}
 world_sound(h,105,p->room,p->x,p->y,p->z,0x1800004);world_sound(h,106,p->room,p->x,p->y,p->z,0);
 if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_PROJECTILE_REMOVE,index,&w->control_random);world_deactivate(w,p);p->status=3;p->room=255;world_link_room(w,p);
}
