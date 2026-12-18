/* Underwater explosion 447d90 and explosion bubbles 42dba0. */
static void home_explosion_bubbles(Tr3Home *at,int x,int y,int z,int room,uint32_t *random){
 if(abs(at->x-x)>16384 || abs(at->z-z)>16384)return;
 Tr3Hair rng={0};rng.random=*random;int sprite=-1;
 for(unsigned i=0;i<at->level->sequences.count;i++){const uint8_t *p=at->level->sequences.data+8*i;if(tr3_u32(p)==297)sprite=tr3_i16(p+6);}
 Tr3Spark *s=tr3_spark_allocate(home_sparks,&home_spark_cursor);memset(s,0,sizeof *s);s->on=1;s->sr=s->dr=s->dg=s->db=128;s->sg=64;s->fade=8;s->fade_black=12;s->life=s->start_life=24;s->blend=2;s->dynamic=255;s->x=x;s->y=y;s->z=z;s->flags=0x80a;s->sprite=(uint8_t)sprite;s->scalar=3;
 int size=(tr3_hair_random(&rng)&7)+63;s->sw=s->sh=s->width=s->height=size>>1;s->dw=s->dh=size*2;
 for(int n=0;n<7;n++){
  int px=x+(tr3_hair_random(&rng)&511)-256,py=y+(tr3_hair_random(&rng)&127)-64,pz=z+(tr3_hair_random(&rng)&511)-256;
  Tr3Home probe=*at;probe.room=room;int r=tr3_home_visual_room(&probe,px,py,pz);if(r<0 || !(at->level->rooms[r].flags&1))continue;
  int id=tr3_effect_slot_create(&home_fx);if(id<0)continue;Tr3Bubble *b=home_bubbles+id;home_fx.object[id]=297;b->room=(int16_t)room;b->x=px;b->y=py;b->z=pz;b->speed=(tr3_hair_random(&rng)&255)+64;b->counter=(tr3_hair_random(&rng)&31)+32;b->object=297;b->flag=b->frame=0;b->flags=0x4210;
  tr3_bubble_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,6,16,id,sprite);
 }
 *random=rng.random;
}
static void home_quad_explosion(Tr3Home *at,int index,uint32_t *random){
 const Tr3HomeItem *p=tr3_home_item(at,(unsigned)index);if(!p || (unsigned)p->room>=at->level->room_count)return;
 int wet=(at->level->rooms[p->room].flags&1)!=0;
 if(wet)home_explosion_bubbles(at,p->x,p->y,p->z,p->room,random);
 for(int i=0;i<4;i++)tr3_home_explosion(at,p->x,p->y,p->z,wet?2:3,i?-1:-2,wet,p->room);
 if(wet){
  Tr3Home probe=*at;probe.x=p->x;probe.y=p->y;probe.z=p->z;probe.room=p->room;int water=tr3_home_water_height(&probe),depth=p->y-water;
  if(water!=-32512 && depth<2048){
   int amount=2048-depth,scale=amount>>6;int16_t rings[]={scale+16,scale+12,-96,160,(-512-amount)*8,96,7,scale+24,scale+24,-64,224,(-768-amount)*4,56,8,scale+32,scale+32,272,9};
   uint8_t setup[48]={0};int xyz[]={p->x,at->level->rooms[p->room].top,p->z};memcpy(setup,xyz,12);memcpy(setup+12,rings,sizeof rings);tr3_splash_create(home_splashes,setup);
  }
 }
}
/* ControlBodyPart 4557a0. Debris uses quarter-speed translation, then gravity. */
static void home_debris_emit(const Tr3Home *at,Tr3Bubble *b,int fx,int y,Tr3Hair *rng){
 if(abs(at->x-b->x)>16384 || abs(at->z-b->z)>16384)return;
 if(b->shade&1)tr3_flame_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),rng,b->x,y,b->z,fx,0,home_water_sprite);
 if(b->shade&2)tr3_smoke_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),rng,b->x,y,b->z,-1,0,home_water_sprite);
}
static void home_debris_tick(Tr3Home *at,int index,Tr3Hair *rng){
 Tr3Bubble *b=home_bubbles+index;b->pitch+=910;b->roll+=1820;b->z+=(b->speed*tr3_hair_sin(b->yaw+16384))>>16;b->x+=(b->speed*tr3_hair_sin(b->yaw))>>16;b->fall+=3;b->y+=b->fall;
 if(!((visual_tick*4)&12))home_debris_emit(at,b,index,b->y,rng);
 Tr3Home probe=*at;probe.room=b->room;int room=tr3_home_visual_room(&probe,b->x,b->y,b->z);if(room<0){home_fx_kill(index);return;}
 int ceiling=tr3_home_ceiling(&probe,b->x,b->y,b->z);if(b->y<ceiling){b->y=ceiling;b->fall=(int16_t)-b->fall;}
 int floor=tr3_home_floor(&probe,b->x,b->y,b->z),radius=b->shade&~3,dx=b->x-at->x,dz=b->z-at->z,dy=b->y-at->y;
 int hit=abs(dx)<=radius && abs(dz)<=radius && abs(dy)<=3072 && dx*dx+dz*dz<=radius*radius && dy>=tr3_home_frame_bound(at,4) && dy<=tr3_home_frame_bound(at,6)+100;
 if(b->y>=floor || hit){
  if(b->y<floor){at->health=(int16_t)(at->health-(b->shade>>2));at->hit=1;}
  if(b->shade&3){for(int n=0;n<3;n++)home_debris_emit(at,b,-1,floor,rng);if(at->sound_sink){uint32_t seed=rng->random;Tr3HomeSound sound={105,b->room,b->x,b->y,b->z,0};at->sound_sink(at->sound_user,&sound,&seed);rng->random=seed;}}
  home_fx_kill(index);if(b->y<floor)b->room=(int16_t)room;return;
 }
 b->room=(int16_t)room;
}
/* UpdateSparks 42a4c8: dynamic light state travels with the owning spark.
   The two reserved bytes keep snapshots compatible with the existing layout. */
static void home_explosion_lights(Tr3Home *at){
 uint32_t *seed=tr3_home_sound_random(at);
 for(int i=0;i<192;i++){Tr3Spark *s=home_sparks+i;if(!s->on || s->dynamic>=32 || !(s->pad[1]&3))continue;
  *seed=*seed*0x41c64e6du+12345;int random=(*seed>>10)&32767,age=s->life-s->start_life-1,r,g,b;
  if(age<4){if(s->pad[0]<28)s->pad[0]+=6;if(age<2){r=31-(random&3)-age;g=31-(random&3)-2*age;b=31-(random&3)-8*age;}else{r=31-(random&3)-age;g=16-age;b=(4-age)*4;}}
  else{if(s->pad[0])s->pad[0]--;r=(random&3)+28;g=((random>>4)&3)+16;b=(random>>8)&7;}
  if(s->flags&0x2000){int old=r;r=b;b=g;g=old;}
  int v[]={s->x+((random&15)<<4),s->y+(random&240),s->z+((random>>4)&240),s->pad[0]>31?31:s->pad[0],r,g,b};home_light_event(NULL,v);
 }
}
