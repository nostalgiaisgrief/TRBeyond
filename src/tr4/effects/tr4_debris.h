_Static_assert(sizeof(Tr4GShard)==72,"original shard layout");
_Static_assert(sizeof(Tr4GCrumbleFace)==40,"crumble face cache layout");
/* Smoke creation 438ba0 always allocates/replaces one of its 32 slots.
   Geometry and smoke rendering are separate; retain its control RNG here. */
static void shatter_smoke_random(Tr4GWorld *w){
 for(int j=0;j<9;j++)guide_random(w);if(guide_random(w)&1)for(int j=0;j<3;j++)guide_random(w);for(int j=0;j<3;j++)guide_random(w);
}
/* 433020/4330a0, normal shard mode (4bf354 == 0). */
int tr4g_shard_spawn(Tr4GWorld *w,Tr4GShardPool *pool,const Tr4GShardSeed *seed){
 int shade=seed->shade;if(!(guide_random(w)&3)&&shade>=0)shatter_smoke_random(w);if(shade<0)shade=-shade;
 int slot=-1,best=0,highest=-16384;
 for(int j=0,at=pool->cursor;j<256;j++,at=(at+1)&255){Tr4GShard *s=&pool->shards[at];if(!s->active){slot=at;break;}if(s->fall>highest){highest=s->fall;best=at;}}
 if(slot<0)slot=best;
 pool->cursor=(slot+1)&255;Tr4GShard *s=&pool->shards[slot];s->active=1;s->x=seed->position[0];s->y=seed->position[1];s->z=seed->position[2];
 s->yaw=(int16_t)-target_angle(w,seed->direction[2],seed->direction[0]);s->speed=(int16_t)((abs(seed->direction[0])+abs(seed->direction[2]))>>2);
 if(!seed->direction[1]){s->fall=0;s->gravity=(int16_t)((guide_random(w)&31)+32);}
 else{s->fall=(int16_t)(-512-(guide_random(w)&511));s->gravity=(int16_t)((guide_random(w)&63)+64);if(seed->direction[1]==-1)s->fall=(int16_t)(s->fall*2);else if(seed->direction[1]==-2)s->fall>>=1;}
 s->room=seed->room;memcpy(s->v0,seed->vertices,6);memcpy(s->v1,seed->vertices+3,6);memcpy(s->v2,seed->vertices+6,6);s->rx=s->ry=0;s->texture=seed->texture;s->r=(uint8_t)(shade<<3);s->g=(uint8_t)((shade>>5)<<3);s->b=(uint8_t)((shade>>10)<<3);memcpy(s->colors,seed->colors,12);s->ambient=seed->ambient;s->flags=seed->flags;return slot;
}
/* UpdateDebris 4332c0. Rotation bytes intentionally wrap. */
void tr4g_shard_step(const Tr4GWorld *w,Tr4GShard *s){
 if(!s->active)return;s->fall=(int16_t)(s->fall+s->gravity);if(s->fall>4096)s->fall=4096;s->speed=(int16_t)(s->speed-(s->speed>>4));
 s->x+=mul_shift(tr4g_sin(w,s->yaw),s->speed,14);s->z+=mul_shift(tr4g_cos(w,s->yaw),s->speed,14);s->y+=s->fall>>4;
 Tr4GQuery q=tr4g_query(w,s->room,s->x,s->y,s->z);s->room=(int16_t)q.room;
 if(s->y>=q.floor||s->y<q.ceiling){s->active=0;return;}
 s->rx=(uint8_t)(s->rx+(s->fall>>6));if(s->fall)s->ry=(uint8_t)(s->ry+(s->speed>>5));
 if(q.room>=0&&(uint32_t)q.room<w->nr&&(w->rooms[q.room].flags&1))s->fall=(int16_t)(s->fall-(s->fall>>2));
}
/* Original effect capacity 24, allocation 454900 and freeing 454970.
   Reused slots retain age, just as CreateEffect leaves that field untouched. */
void tr4g_debris_pool_reset(Tr4GDebrisPool *pool){
 pool->head=-1;pool->free=0;for(int j=0;j<24;j++)pool->next[j]=(int16_t)(j==23?-1:j+1);
}
int tr4g_debris_spawn(Tr4GWorld *w,Tr4GDebrisPool *pool,int room,int mesh_base,const int32_t positions[5][3]){
 int count=0;for(int mesh=1;mesh<5;mesh++){
  int slot=pool->free;if(slot<0)continue;pool->free=pool->next[slot];pool->next[slot]=pool->head;pool->head=(int16_t)slot;
  Tr4GDebris *d=&pool->pieces[slot];d->x=positions[mesh][0];d->y=positions[mesh][1];d->z=positions[mesh][2];d->room=(int16_t)room;
  d->yaw=(int16_t)(guide_random(w)*2);d->pitch=0;d->speed=(int16_t)(guide_random(w)>>12);d->fall=(int16_t)-(guide_random(w)>>12);d->flags=0x9a1;
  pool->mesh[slot]=(int16_t)(mesh_base+mesh*2);pool->shade[slot]=0x4210;count++;
 }return count;
}
void tr4g_debris_remove(Tr4GDebrisPool *pool,int slot){
 int previous=-1,at=pool->head;for(int guard=0;at!=-1&&guard<24;guard++){if(at==slot){if(previous<0)pool->head=pool->next[at];else pool->next[previous]=pool->next[at];pool->next[slot]=pool->free;pool->free=(int16_t)slot;return;}previous=at;at=pool->next[at];}
}
/* BodyPartControl 409200: platform pieces have flags 0x9a1 (no blood trail).
   Return 1 for impact shatter, 2 for timeout; caller owns effects/removal. */
int tr4g_debris_step(const Tr4GWorld *w,Tr4GDebris *d){
 int oldx=d->x,oldy=d->y,oldz=d->z;
 if(d->speed)d->pitch=(int16_t)(d->pitch+(int16_t)(d->fall*32));
 d->fall=(int16_t)(d->fall+6);d->y+=d->fall;
 d->x+=(int32_t)((uint32_t)tr4g_sin(w,d->yaw)*(uint32_t)d->speed)>>14;
 d->z+=(int32_t)((uint32_t)tr4g_cos(w,d->yaw)*(uint32_t)d->speed)>>14;
 Tr4GQuery q=tr4g_query(w,d->room,d->x,d->y,d->z);
 if(d->y<q.ceiling){d->y=q.ceiling;d->fall=(int16_t)-d->fall;d->speed=(int16_t)(d->speed-(d->speed>>3));}
 if(d->y>=q.floor){
  if(d->flags&1){d->x=oldx;d->y=oldy;d->z=oldz;return 1;}
  if(oldy>q.floor){d->yaw=(int16_t)(d->yaw+32768);d->x=oldx;d->z=oldz;}
  else d->fall=(int16_t)(d->fall>32?(-d->fall)>>2:0);
  d->speed=(int16_t)(d->speed-(d->speed>>2));if(abs(d->speed)<4)d->speed=0;d->y=oldy;
 }
 if(!d->speed&&++d->age>32)return 2;
 d->room=(int16_t)q.room;return 0;
}
void tr4g_platform_shatter(Tr4GWorld *w,const Tr4GDebris *d,int mesh){
 if(mesh<0||mesh>=4)return;const Tr4GCrumbleMesh *m=&w->crumble_meshes[mesh];int count=m->vertices>256?256:(int)m->vertices;if(!count)return;
 int16_t vertices[256][3];int32_t average[3]={0};FixedMatrix rotation=identity();rotate(w,&rotation,d->yaw,1);
 for(int j=0;j<count;j++)for(int a=0;a<3;a++){const int32_t *r=rotation.m+a*4;int32_t v=(int32_t)((uint32_t)r[0]*(uint32_t)m->positions[j][0]+(uint32_t)r[1]*(uint32_t)m->positions[j][1]+(uint32_t)r[2]*(uint32_t)m->positions[j][2])>>14;vertices[j][a]=(int16_t)v;average[a]+=v;}
 for(int a=0;a<3;a++)average[a]/=count;
 int emitted=0;for(uint32_t j=0;j<m->faces&&emitted<32;j++){
  const Tr4GCrumbleFace *f=&m->surface[j];if(f->indices[0]>=256||f->indices[1]>=256||f->indices[2]>=256)continue;Tr4GShardSeed s={0};int32_t center[3];
  for(int a=0;a<3;a++){center[a]=(vertices[f->indices[0]][a]+vertices[f->indices[1]][a]+vertices[f->indices[2]][a])/3;for(int k=0;k<3;k++)s.vertices[k*3+a]=(int16_t)(vertices[f->indices[k]][a]-center[a]);s.direction[a]=center[a]-average[a];}
  s.direction[1]=-2;s.position[0]=d->x+center[0];s.position[1]=d->y+center[1];s.position[2]=d->z+center[2];s.room=d->room;s.shade=0x4210;s.texture=((uint32_t)mesh<<16)|j;s.flags=f->flags;
  tr4g_shard_spawn(w,&w->shards,&s);emitted++;
 }
}
void tr4g_platform_collapse(Tr4GWorld *w,Tr4GItem *i){
 int32_t positions[5][3];if(w->crumble_mesh_base>=0&&tr4g_mesh_origins(w,&i->pose,w->crumble_bones,5,positions)==5)tr4g_debris_spawn(w,&w->debris,i->pose.room,w->crumble_mesh_base,positions);
 i->aux[1]=1; /* KillItem is deferred until the active-item pass ends. */
}
void tr4g_platform_effects_tick(Tr4GWorld *w){
 int at=w->debris.head;for(int guard=0;at!=-1&&guard<24;guard++){
  int next=w->debris.next[at];Tr4GDebris *d=&w->debris.pieces[at];int result=tr4g_debris_step(w,d);
  if(result){if(result==1)tr4g_platform_shatter(w,d,(w->debris.mesh[at]-w->crumble_mesh_base)/2-1);tr4g_debris_remove(&w->debris,at);if(result==1&&(d->flags&0x800)){Tr4GPlayer sound={.x=d->x,.y=d->y,.z=d->z};tr4g_sound_emit(w,67,&sound,0);}}
  at=next;
 }
}
