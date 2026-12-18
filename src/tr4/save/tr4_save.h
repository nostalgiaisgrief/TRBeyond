/* Native snapshot format, not the original game's save-file format.
   No addresses are persisted. Asset fingerprint and structure sizes prevent
   loading a snapshot against incompatible data or a changed runtime layout. */
/* Save number uses the formerly zero-filled alignment padding. */
typedef struct {char magic[8];uint32_t sizes[4],level,nr,ni,nb,nm,number;uint64_t assets;} SaveHeader;
_Static_assert(sizeof(SaveHeader)==56,"Native save header layout changed");
typedef struct {Tr4GPlayer player;Tr4GTutorial tutorial;int inventory[465],flip_flags[32],flipped[32];uint8_t secrets,bits;int next,start,flip_status;Tr4GDart darts[256];int dart_free,dart_head;Tr4GFireParticle fire_particles[20];Tr4GFlame flames[32];int fire_cursor,effects_enabled;uint32_t nflames;Tr4GRope ropes[5];int nropes;Tr4GPendulum pendulum,rope_idle;Tr4GRopeControl rope_control;Tr4GCameraScript camera_script;uint32_t race_timer;Tr4GDebrisPool debris;Tr4GShardPool shards;Tr4GPickupAlign pickup_align;uint32_t cut_played;Tr4GFlyby fly;} SaveState;
static uint64_t save_asset_hash(const char *path){
 FILE *f=fopen(path,"rb");if(!f)return 0;uint64_t h=UINT64_C(14695981039346656037);unsigned char b[4096];size_t n;
 while((n=fread(b,1,sizeof b,f)))for(size_t j=0;j<n;j++)h=(h^b[j])*UINT64_C(1099511628211);
 int failed=ferror(f);fclose(f);return failed?0:h;
}
static int save_header(FILE *f,SaveHeader *h){
 return read_bytes(f,h,sizeof *h)&&!memcmp(h->magic,"TR4SAVE2",8)&&h->sizes[0]==sizeof(Tr4GPlayer)&&h->sizes[1]==sizeof(Tr4GItem)&&h->sizes[2]==sizeof(SaveState)&&h->sizes[3]==sizeof(Tr4GNavNode)&&h->level>0&&h->level<256;
}
int tr4g_saved_level(const char *path){FILE *f=fopen(path,"rb");if(!f)return 0;SaveHeader h;int result=save_header(f,&h)?(int)h.level:0;fclose(f);return result;}
int tr4g_saved_time(const char *path,uint32_t *seconds){FILE *f=fopen(path,"rb");if(!f)return 0;SaveHeader h;Tr4GPlayer p;int ok=save_header(f,&h)&&read_bytes(f,&p,sizeof p);fclose(f);if(ok)*seconds=p.ticks/30;return ok;}
uint32_t tr4g_saved_number(const char *path){FILE *f=fopen(path,"rb");if(!f)return 0;SaveHeader h;uint32_t number=save_header(f,&h)?h.number:0;fclose(f);return number;}
int tr4g_save_game(const Tr4GWorld *w,const Tr4GPlayer *p,const char *path,const char *cache,int level){return tr4g_save_game_numbered(w,p,path,cache,level,0);}
int tr4g_save_game_numbered(const Tr4GWorld *w,const Tr4GPlayer *p,const char *path,const char *cache,int level,uint32_t number){
 if(w->cut&&w->cut->phase)return 0;
 uint64_t hash=save_asset_hash(cache);if(!hash)return 0;
 FILE *f=fopen(path,"wb");if(!f)return 0;int ok=1;uint64_t checksum=UINT64_C(14695981039346656037);
#define SAVE(v,n) do {const unsigned char *b_=(const unsigned char *)(v);size_t n_=(n);for(size_t k_=0;k_<n_;k_++)checksum=(checksum^b_[k_])*UINT64_C(1099511628211);if(fwrite(b_,1,n_,f)!=n_)ok=0;}while(0)
 SaveHeader h={0};memcpy(h.magic,"TR4SAVE2",8);h.sizes[0]=sizeof(Tr4GPlayer);h.sizes[1]=sizeof(Tr4GItem);h.sizes[2]=sizeof(SaveState);h.sizes[3]=sizeof(Tr4GNavNode);h.level=(uint32_t)level;h.nr=w->nr;h.ni=w->nitems;h.nb=w->nboxes;h.nm=w->nai_markers;h.assets=hash;h.number=number;SAVE(&h,sizeof h);
 SaveState s={0};s.player=*p;s.tutorial=w->tutorial;memcpy(s.inventory,w->inventory,sizeof s.inventory);memcpy(s.flip_flags,w->flip_flags,sizeof s.flip_flags);memcpy(s.flipped,w->flipped,sizeof s.flipped);s.secrets=w->secrets;s.bits=w->secret_bits;s.flip_status=w->flip_status;s.next=w->next_level;s.start=w->next_level_timer;memcpy(s.darts,w->darts,sizeof s.darts);s.dart_free=w->dart_free;s.dart_head=w->dart_head;
 memcpy(s.fire_particles,w->fire_particles,sizeof s.fire_particles);memcpy(s.flames,w->flames,sizeof s.flames);s.fire_cursor=w->fire_cursor;s.effects_enabled=w->effects_enabled;s.nflames=w->nflames;memcpy(s.ropes,w->ropes,sizeof s.ropes);s.nropes=w->nropes;s.pendulum=w->pendulum;s.rope_idle=w->rope_idle;s.rope_control=w->rope_control;s.camera_script=w->camera_script;s.race_timer=w->race_timer;s.debris=w->debris;s.shards=w->shards;s.pickup_align=w->pickup_align;s.cut_played=w->cut_played;s.fly=w->fly;SAVE(&s,sizeof s);
 for(uint32_t j=0;j<w->nr;j++){const Tr4GRoom *r=&w->rooms[j];SAVE(r->sectors,(size_t)r->nx*r->nz*sizeof(Tr4GSector));}
 SAVE(w->floor,w->nfloor*sizeof *w->floor);
 for(uint32_t j=0;j<w->nsinks;j++)SAVE(&w->sinks[j].flags,2);
 for(uint32_t j=0;j<w->nboxes;j++)SAVE(&w->boxes[j].overlap,2);
 SAVE(w->ai_markers,w->nai_markers*sizeof(Tr4GAiMarker));
 for(uint32_t j=0;j<w->nitems;j++){
  const Tr4GItem *i=&w->items[j];Tr4GItem disk=*i;int32_t refs[8];uint32_t nav=i->guide.nav.nodes!=NULL;
  disk.guide.nav.nodes=NULL;memset(disk.door_sector,0,sizeof disk.door_sector);
  for(int k=0;k<4;k++){
   refs[k*2]=refs[k*2+1]=-1;if(!i->door_sector[k])continue;
   for(uint32_t r=0;r<w->nr;r++){uintptr_t a=(uintptr_t)w->rooms[r].sectors,b=(uintptr_t)i->door_sector[k];size_t count=(size_t)w->rooms[r].nx*w->rooms[r].nz;if(b>=a&&b<a+count*sizeof(Tr4GSector)){refs[k*2]=(int32_t)r;refs[k*2+1]=(int32_t)((b-a)/sizeof(Tr4GSector));break;}}
   if(refs[k*2]<0)ok=0;
  }
  SAVE(&disk,sizeof disk);SAVE(refs,sizeof refs);SAVE(&nav,sizeof nav);if(nav)SAVE(i->guide.nav.nodes,w->nboxes*sizeof(Tr4GNavNode));
 }
 if(w->script_level==3||w->script_level==4||w->script_level==36||w->script_level==37||w->script_level==38){SAVE("GUN1",4);SAVE(&w->pistols,sizeof w->pistols);}
 if((w->script_level==3||w->script_level==4)||w->script_level==38){SAVE("HFX1",4);SAVE(&w->horus_effects,sizeof w->horus_effects);}
 if(w->script_level==36){SAVE("TOR1",4);SAVE(&w->torch,sizeof w->torch);}
 if((w->script_level==3||w->script_level==4)){SAVE("SPK1",4);SAVE(w->fire_sparks,sizeof w->fire_sparks);SAVE(&w->fire_spark_cursor,4);SAVE(&w->fire_draw_random,4);SAVE(w->blood,sizeof w->blood);SAVE(&w->blood_cursor,4);}
 if(w->hub){
  SAVE("HUB4",4);SAVE(&w->hub->item_count,4);SAVE(w->hub->pickups,sizeof w->hub->pickups);
  SAVE(w->hub->levels,sizeof w->hub->levels);
  SAVE(w->hub->records,w->hub->item_count*sizeof(Tr4GHubRecord));
 }
#undef SAVE
 if(fwrite(&checksum,1,sizeof checksum,f)!=sizeof checksum)ok=0;
 if(fclose(f))ok=0;return ok;
}
static int save_pose_valid(const Tr4GWorld *w,const Tr4GPlayer *p){return p->room>=0&&(uint32_t)p->room<w->nr&&p->animation>=0&&(uint32_t)p->animation<w->na;}
static int save_darts_valid(const Tr4GWorld *w,const SaveState *s){
 unsigned char seen[256]={0};int count=0;
 for(int active=0;active<2;active++){for(int at=active?s->dart_head:s->dart_free;at!=-1;at=s->darts[at].next){
  if(at<0||at>=256||(uint32_t)at<w->nitems||seen[at]||s->darts[at].active!=active)return 0;
  seen[at]=1;count++;if(active&&(s->darts[at].room<0||(uint32_t)s->darts[at].room>=w->nr))return 0;
 }}return count==(w->nitems<256?256-(int)w->nitems:0);
}
int tr4g_load_game(Tr4GWorld *w,Tr4GPlayer *p,const char *path,const char *cache,int level){
 FILE *f=fopen(path,"rb");if(!f)return 0;SaveHeader h;SaveState s;Tr4GWorld fresh={0};int ok=0;
 if(fseek(f,0,SEEK_END))goto done;long length=ftell(f);if(length<(long)(sizeof h+sizeof s+8)||length>64000000)goto done;rewind(f);
 uint64_t checksum=UINT64_C(14695981039346656037),stored;for(long j=0;j<length-8;j++){int c=fgetc(f);if(c==EOF)goto done;checksum=(checksum^(unsigned char)c)*UINT64_C(1099511628211);}if(!read_bytes(f,&stored,8)||stored!=checksum)goto done;rewind(f);
 if(!save_header(f,&h)||h.level!=(uint32_t)level||h.assets!=save_asset_hash(cache)||!read_bytes(f,&s,sizeof s))goto done;
 if(!tr4g_load(&fresh,cache))goto done;
 if(h.nr!=fresh.nr||h.ni!=fresh.nitems||h.nb!=fresh.nboxes||h.nm!=fresh.nai_markers||!save_pose_valid(&fresh,&s.player))goto done;
 if(s.flip_status!=0&&s.flip_status!=1)goto done;
 if(s.camera_script.bounce< -128||s.camera_script.bounce>4)goto done;
 if(s.fly.active){
  if(s.fly.first<0||s.fly.last<s.fly.first||(unsigned)s.fly.last>=fresh.nfly_cameras||s.fly.current<s.fly.first||s.fly.current>s.fly.last||s.fly.progress<0||s.fly.progress>65536)goto done;
  for(int n=0;n<4;n++){
   if(s.fly.knots[n]==-1&&!(fresh.fly_cameras[s.fly.first].flags&1)&&s.fly.current<=s.fly.first+1)continue;
   if(n>=2&&s.fly.knots[n]==-n&&s.fly.current==s.fly.last&&!(fresh.fly_cameras[s.fly.first].flags&0x40))continue;
   if(s.fly.knots[n]<s.fly.first||s.fly.knots[n]>s.fly.last)goto done;
  }
 }
 if(s.camera_script.type<0||s.camera_script.type>5||s.camera_script.number< -1||s.camera_script.last< -1||(s.camera_script.number>=0&&(unsigned)s.camera_script.number>=fresh.nsinks)||(s.camera_script.last>=0&&(unsigned)s.camera_script.last>=fresh.nsinks)||s.camera_script.item< -1||s.camera_script.last_item< -1||(s.camera_script.item>=0&&(unsigned)s.camera_script.item>=fresh.nitems)||(s.camera_script.last_item>=0&&(unsigned)s.camera_script.last_item>=fresh.nitems))goto done;
 if(!save_darts_valid(&fresh,&s))goto done;
 {unsigned char seen[24]={0};int total=0;for(int active=0;active<2;active++)for(int at=active?s.debris.head:s.debris.free;at!=-1;at=s.debris.next[at]){if(at<0||at>=24||seen[at])goto done;seen[at]=1;total++;if(active){int mesh=s.debris.mesh[at]-fresh.crumble_mesh_base;if(mesh<2||mesh>8||(mesh&1)||s.debris.pieces[at].room<0||(uint32_t)s.debris.pieces[at].room>=fresh.nr)goto done;}}if(total!=24)goto done;}
 if(s.shards.cursor<0||s.shards.cursor>=256)goto done;
 for(int j=0;j<256;j++)if(s.shards.shards[j].active){const Tr4GShard *d=&s.shards.shards[j];unsigned mesh=d->texture>>16,face=d->texture&65535;if(mesh>=4||face>=fresh.crumble_meshes[mesh].faces||d->room<0||(uint32_t)d->room>=fresh.nr)goto done;}
 if(s.nropes<0||s.nropes>5||s.rope_control.rope< -1||s.rope_control.rope>=s.nropes||s.rope_control.segment>22||s.pendulum.rope< -1||s.pendulum.rope>=s.nropes||s.pendulum.node< -1||s.pendulum.node>23)goto done;
 if(s.rope_idle.node!=0||s.rope_idle.rope!=-1)goto done;
 if(s.fire_cursor<1||s.fire_cursor>=20||s.nflames>32||(s.effects_enabled!=0&&s.effects_enabled!=1))goto done;
 for(int j=0;j<32;j++){if(s.flipped[j]!=0&&s.flipped[j]!=1)goto done;if(s.flipped[j])tr4g_flip(&fresh,j);}
 for(uint32_t j=0;j<fresh.nr;j++){Tr4GRoom *r=&fresh.rooms[j];if(!read_bytes(f,r->sectors,(size_t)r->nx*r->nz*sizeof(Tr4GSector)))goto done;}
 if(!read_bytes(f,fresh.floor,fresh.nfloor*sizeof *fresh.floor))goto done;
 for(uint32_t j=0;j<fresh.nsinks;j++){int16_t flags;if(!read_bytes(f,&flags,2)||((flags^fresh.sinks[j].flags)&~0x100))goto done;fresh.sinks[j].flags=flags;}
 for(uint32_t j=0;j<fresh.nboxes;j++){uint16_t overlap;if(!read_bytes(f,&overlap,2)||((overlap^fresh.boxes[j].overlap)&~0x4000))goto done;fresh.boxes[j].overlap=overlap;}
 if(!read_bytes(f,fresh.ai_markers,fresh.nai_markers*sizeof(Tr4GAiMarker)))goto done;
 for(uint32_t j=0;j<fresh.nitems;j++){
  Tr4GItem disk;int32_t refs[8];uint32_t nav;
  if(!read_bytes(f,&disk,sizeof disk)||!read_bytes(f,refs,sizeof refs)||!read_bytes(f,&nav,sizeof nav))goto done;
  if(disk.guide.nav.nodes||nav>1||(disk.object!=fresh.seeds[j].object&&!(fresh.seeds[j].object>=260&&fresh.seeds[j].object<=271&&disk.object==fresh.seeds[j].object+12&&fresh.object_animation[disk.object]>=0))||!save_pose_valid(&fresh,&disk.pose))goto done;
  for(int k=0;k<4;k++){
   if(disk.door_sector[k])goto done;int r=refs[k*2],at=refs[k*2+1];if(r==-1&&at==-1)continue;
   if(disk.door_box[k]!=2047&&(disk.door_box[k]<0||(unsigned)disk.door_box[k]>=fresh.nboxes))goto done;
   if(r<0||(uint32_t)r>=fresh.nr||at<0||at>=fresh.rooms[r].nx*fresh.rooms[r].nz)goto done;
   disk.door_sector[k]=fresh.rooms[r].sectors+at;
  }
  fresh.items[j]=disk;
  if(nav){fresh.items[j].guide.nav.nodes=calloc(fresh.nboxes,sizeof(Tr4GNavNode));if(!fresh.items[j].guide.nav.nodes||!read_bytes(f,fresh.items[j].guide.nav.nodes,fresh.nboxes*sizeof(Tr4GNavNode)))goto done;}
 }
 char tag[4]={0};
 int has_tag=ftell(f)<length-8;if(has_tag&&!read_bytes(f,tag,4))goto done;
 fresh.pistols.target=-1;
 if(has_tag&&!memcmp(tag,"GUN1",4)){
  if((fresh.script_level!=3&&fresh.script_level!=4&&fresh.script_level!=36&&fresh.script_level!=37&&fresh.script_level!=38)||!read_bytes(f,&fresh.pistols,sizeof fresh.pistols))goto done;
  if(fresh.pistols.target< -1||fresh.pistols.target>=(int)fresh.nitems)goto done;
  for(int k=0;k<2;k++)if((unsigned)fresh.pistols.frame[k]>32||fresh.pistols.locked[k]>1||fresh.pistols.drawn[k]>1)goto done;
  has_tag=ftell(f)<length-8;if(has_tag&&!read_bytes(f,tag,4))goto done;
 }
 if(has_tag&&!memcmp(tag,"HFX1",4)){
  if((fresh.script_level!=3&&fresh.script_level!=4&&fresh.script_level!=38)||!read_bytes(f,&fresh.horus_effects,sizeof fresh.horus_effects))goto done;
  if((unsigned)fresh.horus_effects.burning>1)goto done;
  for(int j=0;j<24;j++){Tr4GSethBolt *b=&fresh.horus_effects.bolts[j];if(b->active>1||b->type>1||(b->active&&(unsigned)b->room>=fresh.nr))goto done;}
  for(int j=0;j<16;j++){Tr4GHorusWave *a=&fresh.horus_effects.waves[j];if(a->life&&((unsigned)a->room>=fresh.nr||a->type>1||a->harmful>1))goto done;}
  has_tag=ftell(f)<length-8;if(has_tag&&!read_bytes(f,tag,4))goto done;
 }
 if(has_tag&&!memcmp(tag,"TOR1",4)){
  if(fresh.script_level!=36||!read_bytes(f,&fresh.torch,sizeof fresh.torch))goto done;
  if((unsigned)fresh.torch.held>1||(unsigned)fresh.torch.lit>1||(unsigned)fresh.torch.phase>3||(unsigned)fresh.torch.frame>41||fresh.torch.item< -1||fresh.torch.item>=(int)fresh.nitems)goto done;
  has_tag=ftell(f)<length-8;if(has_tag&&!read_bytes(f,tag,4))goto done;
 }
 if(has_tag&&!memcmp(tag,"SPK1",4)){
  if((fresh.script_level!=3&&fresh.script_level!=4)||!read_bytes(f,fresh.fire_sparks,sizeof fresh.fire_sparks)||!read_bytes(f,&fresh.fire_spark_cursor,4)||!read_bytes(f,&fresh.fire_draw_random,4)||!read_bytes(f,fresh.blood,sizeof fresh.blood)||!read_bytes(f,&fresh.blood_cursor,4)||fresh.fire_spark_cursor>=256||fresh.blood_cursor>=32)goto done;
  for(int j=0;j<256;j++){const Tr4GFireSpark *a=&fresh.fire_sparks[j];if(a->active>1||(a->active&&(!a->life||a->life>a->life_start||!a->fade||a->scalar>2||a->sprite>2)))goto done;}
  for(int j=0;j<32;j++){const struct Tr4Blood *a=&fresh.blood[j];if(a->active>1||(a->active&&(!a->life||a->life>a->life_start||!a->fade)))goto done;}
  has_tag=ftell(f)<length-8;if(has_tag&&!read_bytes(f,tag,4))goto done;
 }
 if(has_tag){
  uint32_t count=0;
  int has_actors=!memcmp(tag,"HUB4",4);
  int has_levels=has_actors||!memcmp(tag,"HUB3",4);
  if(has_levels||!memcmp(tag,"HUB2",4)){if(!read_bytes(f,&count,4)||count>40*1024)goto done;}
  else if(memcmp(tag,"HUP1",4))goto done;
  fresh.hub=calloc(1,sizeof *fresh.hub+count*sizeof(Tr4GHubRecord));
  if(!fresh.hub||!read_bytes(f,fresh.hub->pickups,sizeof fresh.hub->pickups))goto done;
  if(has_levels&&!read_bytes(f,fresh.hub->levels,sizeof fresh.hub->levels))goto done;
  for(int j=0;j<40;j++)if(fresh.hub->levels[j].visited>1||(fresh.hub->levels[j].flips&~0x3ff))goto done;

  fresh.hub->item_count=count;
  for(unsigned j=0;j<count;j++){
   Tr4GHubRecord *r=&fresh.hub->records[j];if(!read_bytes(f,r,has_actors?sizeof *r:sizeof r->item))goto done;
   Tr4GHubItem *d=&r->item;
   if(!d->level||d->level>=40||d->item>=1024||(!hub_animated_object(d->object)&&!hub_flags_object(d->object)&&!hub_creature(d->level,d->object))||d->animation<0||d->active>1||d->status>3)goto done;
  }
  for(int level_id=0;level_id<40;level_id++)for(int j=0;j<1024;j++){
   uint32_t v=fresh.hub->pickups[level_id][j];if(v&&v!=0x10000&&(v>>16)!=2&&(v>>16)!=6)goto done;
  }
 }
 if(ftell(f)!=length-8||ferror(f))goto done;
 fresh.pickup_align=s.pickup_align;fresh.cut_played=s.cut_played;fresh.fly=s.fly;fresh.debris=s.debris;fresh.shards=s.shards;fresh.race_timer=s.race_timer;fresh.camera_script=s.camera_script;fresh.flip_status=s.flip_status;fresh.tutorial=s.tutorial;memcpy(fresh.inventory,s.inventory,sizeof s.inventory);memcpy(fresh.flip_flags,s.flip_flags,sizeof s.flip_flags);fresh.secrets=s.secrets;fresh.secret_bits=s.bits;fresh.next_level=s.next;fresh.next_level_timer=s.start;
 memcpy(fresh.darts,s.darts,sizeof s.darts);fresh.dart_free=s.dart_free;fresh.dart_head=s.dart_head;
 memcpy(fresh.fire_particles,s.fire_particles,sizeof s.fire_particles);memcpy(fresh.flames,s.flames,sizeof s.flames);fresh.fire_cursor=s.fire_cursor;fresh.effects_enabled=s.effects_enabled;fresh.nflames=s.nflames;memcpy(fresh.ropes,s.ropes,sizeof s.ropes);fresh.nropes=s.nropes;fresh.pendulum=s.pendulum;fresh.rope_idle=s.rope_idle;fresh.rope_control=s.rope_control;
 if(w->cut&&!tr4g_cut_bind(&fresh,w->cut->archive,w->cut->archive_bytes))goto done;
 tr4g_free(w);*w=fresh;memset(&fresh,0,sizeof fresh);*p=s.player;ok=1;
done:tr4g_free(&fresh);fclose(f);return ok;
}
