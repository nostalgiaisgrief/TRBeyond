/* Owned FireGrenade 446ba0 and ControlGrenade 446dd0. Grenades occupy
   ordinary dynamically allocated item slots, hence use the existing save arena. */
static void grenade_fire(Tr3Home *h){
 HomeWorld *w=h->level->home_world;if(w->arsenal.ammo[6]<=0)return;
 unsigned n=h->level->items.count;while(n<w->count && w->items[n].status!=3)n++;
 if(n==w->count){if(n>=world_capacity(h->level))return;w->count++;}
 Tr3HomeItem *p=w->items+n;memset(p,0,sizeof *p);p->object=311;p->other_room=p->linked_room=-1;
 int point[]={0,276,80},far[]={0,1204,80};gun_point(h,1,point);gun_point(h,1,far);
 Tr3Home probe=*h;Sector at=actor_sector(&probe,point[0],point[1],point[2]);p->room=at.room;p->x=point[0];p->y=point[1];p->z=point[2];
 if(at.floor<point[1]){p->x=h->x;p->z=h->z;p->room=h->room;}
 int velocity[]={far[0]-point[0],far[1]-point[1],far[2]-point[2]};w->gun_smoke[1]=32;
 for(int i=0;i<5;i++){Tr3Spark s;tr3_gun_smoke_weapon(&s,&w->control_random,point,32,(h->level->rooms[h->room].flags&32)!=0,7,1,velocity);gun_spark(h,&s);}
 const uint8_t *m=tr3_model(h->level,311);p->animation=m?tr3_u16(m+16):0;p->frame=tr3_i16(h->level->animations.data+32*p->animation+16);
 p->pitch=(int16_t)(h->pitch+w->pistols.arms[0].pitch);p->yaw=(int16_t)(h->yaw+w->pistols.arms[0].yaw);
 if(!w->pistols.arms[0].lock){p->pitch=(int16_t)(p->pitch+h->torso_pitch);p->yaw=(int16_t)(p->yaw+h->torso_yaw);}
 p->state=p->pitch;p->goal=p->yaw;p->speed=128;p->fall=(-128*sine(p->pitch))>>14;p->health=120;
 world_activate(w,p);world_link_room(w,p);w->arsenal.ammo[6]--;w->statistics.shots++;
}
static int grenade_intersects(const Tr3HomeItem *p,const Tr3HomeItem *q,const uint8_t *bounds,int ox,int oz,int radius){
 if(p->y+radius<q->y+tr3_i16(bounds+4) || p->y-radius>q->y+tr3_i16(bounds+6))return 0;
 int s=sine(q->yaw),c=sine(q->yaw+16384),dx=p->x-q->x,dz=p->z-q->z;
 int x=(dx*c-dz*s)>>14,z=(dx*s+dz*c)>>14;dx=ox-q->x;dz=oz-q->z;
 int previous_x=(dx*c-dz*s)>>14,previous_z=(dx*s+dz*c)>>14;
 return !(x+radius<tr3_i16(bounds) && previous_x+radius<tr3_i16(bounds)) && !(x-radius>tr3_i16(bounds+2) && previous_x-radius>tr3_i16(bounds+2)) && !(z+radius<tr3_i16(bounds+8) && previous_z+radius<tr3_i16(bounds+8)) && !(z-radius>tr3_i16(bounds+10) && previous_z-radius>tr3_i16(bounds+10));
}
static void projectile_smoke(Tr3Home *h,const int point[3],int shade){
 HomeWorld *w=h->level->home_world;Tr3Spark s={0};
#define R() tr3_nav_random(&w->control_random)
 s.on=1;s.dr=s.dg=s.db=(uint8_t)(shade+64);s.fade=(R()&3)+4;s.fade_black=12;s.life=s.start_life=(R()&3)+20;s.blend=2;s.dynamic=255;
 s.x=point[0]+(R()&15)-8;s.y=point[1]+(R()&15)-8;s.z=point[2]+(R()&15)-8;s.vx=(R()&255)-128;s.vy=-4-(R()&3);s.vz=(R()&255)-128;s.friction=4;s.flags=0x20a;
 if(R()&1){s.flags|=16;s.rotation=R()&4095;int negative=R()&1,amount=(R()&15)+16;s.rotation_speed=negative?-amount:amount;}
 s.scalar=3;for(unsigned i=0;i<h->level->sequences.count;i++){const uint8_t *q=h->level->sequences.data+8*i;if(tr3_u32(q)==296)s.sprite=(uint8_t)tr3_i16(q+6);}
 s.gravity=-4-(R()&3);s.max_y=-4-(R()&3);s.dw=s.dh=(R()&7)+32;s.sw=s.sh=s.width=s.height=s.dw>>2;
#undef R
 gun_spark(h,&s);
}
static void projectile_smash(Tr3Home *h,Tr3HomeItem *q){HomeWorld *w=h->level->home_world;
    /* SmashWindow 458c20 retains the broken mesh and opens its navigation box. */
    const uint8_t *sector=world_sector(h->level,q->room,q->x,q->z);unsigned box=sector?(tr3_u16(sector+2)>>4)&2047:2047;
    if(box<h->level->boxes.count){uint8_t *bits=(uint8_t *)h->level->boxes.data+8*box+6;unsigned value=tr3_u16(bits);if(value&0x8000){value&=~0x4000u;bits[0]=(uint8_t)value;bits[1]=(uint8_t)(value>>8);}}
    world_sound(h,q->object==101?214:105,q->room,q->x,q->y,q->z,0);if(q->object!=101)world_sound(h,106,q->room,q->x,q->y,q->z,0);
    q->item_flags[0]=1;world_explode_meshes(h,q,0xfefe,0);q->status=2;q->flags|=0x100;world_deactivate(w,q);
}
static void world_grenade_control(Tr3Home *h,Tr3HomeItem *p){
 HomeWorld *w=h->level->home_world;int ox=p->x,oy=p->y,oz=p->z,wet=(h->level->rooms[p->room].flags&1)!=0;
 if(wet){p->fall=(int16_t)(p->fall+((5-p->fall)>>1));p->speed=(int16_t)(p->speed-(p->speed>>2));}
 else p->fall=(int16_t)(p->fall+3);
 if(p->speed){p->roll=(int16_t)(p->roll+((p->speed>>(wet?4:2))+(wet?3:7))*182);int spin=((p->speed>>(wet?2:1))+(wet?3:7))*182;if(p->required)p->yaw=(int16_t)(p->yaw+spin);else p->pitch=(int16_t)(p->pitch+spin);}
 if(!wet && p->speed){int point[]={0,0,-64};tr3_home_object_point(p,point);projectile_smoke(h,point,-1);}
 p->x+=(p->speed*sine(p->goal))>>14;p->z+=(p->speed*sine(p->goal+16384))>>14;p->y+=p->fall;
 int spin_yaw=p->yaw;p->yaw=p->goal;world_flare_bounce(h,p,ox,oy,oz);p->goal=p->yaw;p->yaw=spin_yaw;
 if(!wet && (h->level->rooms[p->room].flags&1) && h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_GRENADE_WATER,(int)(p-w->items),&w->control_random);
 int explode=p->health && !--p->health,radius=explode?1024:0;
 /* GetNearByRooms 41e560 probes eight corners once. An impact restarts this
    same room list with expanded damage bounds; it does not recompute rooms. */
 int rooms[9]={p->room},room_count=1;
 for(int plane=0;plane<2;plane++)for(int corner=0;corner<4;corner++){
  Tr3Home probe=*h;probe.room=p->room;Sector at=actor_sector(&probe,p->x+((corner&1)?-4*radius:4*radius),p->y-plane*4*radius,p->z+((corner&2)?-4*radius:4*radius));
  int found=0;for(int j=0;j<room_count;j++)if(rooms[j]==at.room)found=1;if(!found)rooms[room_count++]=at.room;
 }
 for(int pass=0;pass<2;pass++){
  int restart=0;
  for(int room=0;room<room_count && !restart;room++)for(unsigned before=UINT32_MAX;;){
   unsigned i=w->count,newest=0;for(unsigned j=0;j<w->count;j++)if(w->items[j].room==rooms[room] && w->items[j].room_order<before && w->items[j].room_order>newest){i=j;newest=w->items[j].room_order;}
   if(i==w->count)break;before=newest;
   Tr3HomeItem *q=w->items+i;if(q==p || (int)i==h->level->lara || q->room==255 || q->status==3 || q->status==2)continue;
   int object=q->object,smash=object>=101 && object<=104;
   int enemy=object==49 || object==40 || object==44 || object==45 || object==46 || object==42 || object==50 || object==57 || (object==56 || object==39) || object==60 || object==61 || object==62 || object==64 || (object==51 || object==63) || (object==53 || object==65) || (object==22 || object==41) || object==23 || object==27 || object==20 || object==21 || object==26 || object==32 || object==35 || object==36 || object==34 || object==37 || object==287 || object==288 || object==73 || object==29 || object==28 || object==69 || object==70 || object==71 || object==360 || object==361 || object==30;
   if(!smash && !enemy)continue;
   if(!grenade_intersects(p,q,world_item_frame(h->level,q),ox,oz,radius))continue;
   if(smash){
    if(object==102 && w->campaign_level==6)continue;
    projectile_smash(h,q);continue;
   }
   if(q->object==36 && w->puna.shield){int point[]={p->x,p->y,p->z};world_puna_shield_hit(h,q,point);continue;}
   /* HitTarget increments kills, then ControlGrenade increments again. */
   if(q->health>0 && q->health<=20)w->statistics.kills++;
   q->hit=1;q->health=(int16_t)(q->health-20);w->statistics.hits++;HomeCreature *victim=monkey_creature(w,(int)i);if(victim)victim->hurt=1;
   if(q->health<=0){w->statistics.kills++;if(object!=49 && object!=73 && object!=57 && object!=36){
    if(q->object==35)w->puna.lizard=0;q->health=-16384;world_explode_meshes(h,q,~0u,0);q->status=3;q->flags|=0x100;world_deactivate(w,q);world_link_room(w,q);
    if(victim){int slot_id=(int)(victim-w->creatures)+1;victim->enabled=0;for(int j=0;j<5;j++)if(w->lot_slots[j]==slot_id)w->lot_slots[j]=0;for(int j=0;j<12;j++)if(w->nonlot_slots[j]==slot_id)w->nonlot_slots[j]=0;
     if(victim->carried>=0){Tr3HomeItem *drop=w->items+victim->carried;drop->x=(q->x&~511)|512;drop->z=(q->z&~511)|512;drop->room=q->room;int room=q->room;drop->y=creature_sector(h,&room,drop->x,q->y,drop->z).floor;drop->status=0;world_link_room(w,drop);victim->carried=-1;}
    }
   }}
   if(!explode){explode=1;radius=1024;restart=1;break;}
  }
  if(!restart)break;
 }
 if(!explode)return;
 if(h->level->rooms[p->room].flags&1){if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_QUAD_EXPLOSION,(int)(p-w->items),&w->control_random);}
 else for(int i=0;i<3;i++)tr3_home_explosion(h,ox,oy,oz,3,i?-1:-2,0,p->room);
 /* AlertNearbyGuards (416a30) and the two original explosion sounds. */
 for(int slot=0;slot<5;slot++){int id=w->lot_slots[slot];if(id>0 && id<=HOME_CREATURES){HomeCreature *c=w->creatures+id-1;if(!c->enabled)continue;Tr3HomeItem *q=w->items+c->index;int dx=(q->x-p->x)>>6,dy=(q->y-p->y)>>6,dz=(q->z-p->z)>>6;if(q->room==p->room || dx*dx+dy*dy+dz*dz<8000)c->alerted=1;}}
 world_sound(h,105,p->room,p->x,p->y,p->z,0x1800004);world_sound(h,106,p->room,p->x,p->y,p->z,0);
 world_deactivate(w,p);p->status=3;p->room=255;world_link_room(w,p);
}
