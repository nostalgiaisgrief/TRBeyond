/* Native TR3B snapshots. Versioned, checksummed and atomic; never process pointers.
   Geometry is immutable in TR3B: room permutations and item floor overlays plus
   mutable navigation boxes describe doors, blocks and flips completely. */
#include <windows.h>
typedef struct {uint32_t magic,version,size,identity,index,home_size,world_size,extra_size,rooms,checksum;} Tr3SaveHeader;
static uint32_t save_hash(const void *data,size_t n,uint32_t hash){const unsigned char *p=data;while(n--)hash=(hash^*p++)*16777619u;return hash;}
static size_t save_world_size(const Tr3Level *l){return sizeof(HomeWorld)+world_capacity(l)*sizeof(Tr3HomeItem)+HOME_CREATURES*(l->boxes.count+1)*sizeof(Tr3NavNode)+l->boxes.count*8;}
static void save_clear_callbacks(Tr3Home *h){h->level=NULL;h->sound_sink=NULL;h->sound_user=NULL;h->bubble_sink=NULL;h->water_sink=NULL;h->before_camera=NULL;h->frame_sink=NULL;h->light_sink=NULL;h->spark_sink=NULL;}
static uint32_t save_checksum(const Tr3SaveHeader *h,const void *data){return save_hash(data,h->size,save_hash(h,offsetof(Tr3SaveHeader,checksum),2166136261u));}
static unsigned char *save_read(const char *path,Tr3SaveHeader *head){
 FILE *f=fopen(path,"rb");if(!f)return NULL;
 if(fread(head,sizeof *head,1,f)!=1 || head->magic!=0x33534254 || (head->version<1 || head->version>11) || head->size>64*1024*1024 || head->size<sizeof(Tr3Home) || head->index>=32){fclose(f);return NULL;}
 unsigned char *data=malloc(head->size);int ok=data && fread(data,head->size,1,f)==1 && fgetc(f)==EOF && save_checksum(head,data)==head->checksum;
 fclose(f);if(!ok){free(data);return NULL;}return data;
}
int tr3_save_info(const char *path){Tr3SaveHeader h;unsigned char *p=save_read(path,&h);if(!p)return -1;free(p);return (int)h.index;}
static uintptr_t save_offset(const Tr3Level *l,const void *p){return p?(uintptr_t)((const uint8_t *)p-l->bytes)+1:0;}
static int save_sector_pointer(const Tr3Level *l,uintptr_t value){
 if(!value)return 1;for(unsigned i=0;i<l->room_count;i++){uintptr_t start=save_offset(l,l->rooms[i].sectors.data);if(value>=start && value-start<(size_t)l->rooms[i].sectors.count*8 && (value-start)%8==0)return 1;}return 0;
}
static void save_item_encode(const Tr3Level *l,Tr3HomeItem *p){for(int j=0;j<4;j++)p->door_sectors[j]=(const uint8_t *)save_offset(l,p->door_sectors[j]);}
static int save_item_decode(const Tr3Level *l,Tr3HomeItem *p){for(int j=0;j<4;j++){uintptr_t v=(uintptr_t)p->door_sectors[j];if(!save_sector_pointer(l,v))return 0;p->door_sectors[j]=v?l->bytes+v-1:NULL;}return 1;}
int tr3_save_write(const char *path,int index,const Tr3Home *home,const void *extra,size_t extra_size){
 const Tr3Level *l=home->level;const HomeWorld *world=l?l->home_world:NULL;if(!world || !world->enabled || world->completed || home->health<=0 || index<0 || index>=32 || extra_size>1024*1024)return 0;
 size_t wn=save_world_size(l),n=sizeof *home+wn+l->room_count*2*sizeof(uint32_t)+extra_size;unsigned char *data=calloc(1,n);if(!data)return 0;
 Tr3Home clean=*home;save_clear_callbacks(&clean);memcpy(data,&clean,sizeof clean);
 HomeWorld *w=(HomeWorld *)(data+sizeof clean);memcpy(w,world,wn);w->original_boxes=NULL;w->sound_sink=NULL;w->sound_user=NULL;
 w->flare.throw_pending=0;
 for(int i=0;i<HOME_CREATURES;i++)w->creatures[i].nodes=NULL;
 for(unsigned i=0;i<world_capacity(l);i++)save_item_encode(l,w->items+i);save_item_encode(l,&w->rifle);
 uint32_t *rooms=(uint32_t *)(data+sizeof clean+wn);
 for(unsigned i=0;i<l->room_count;i++){rooms[2*i]=(uint32_t)save_offset(l,l->rooms[i].sectors.data);rooms[2*i+1]=(uint32_t)(int32_t)l->rooms[i].alternate;}
 if(extra_size)memcpy(rooms+2*l->room_count,extra,extra_size);
 Tr3SaveHeader head={0x33534254,11,(uint32_t)n,save_hash(l->bytes,l->size,2166136261u),(unsigned)index,sizeof clean,(unsigned)wn,(unsigned)extra_size,l->room_count,0};head.checksum=save_checksum(&head,data);
 char directory[MAX_PATH],temp[MAX_PATH];snprintf(directory,sizeof directory,"%s",path);char *slash=strrchr(directory,'/'),*back=strrchr(directory,'\\');if(back && (!slash || back>slash))slash=back;if(slash)*slash=0;else strcpy(directory,".");
 if(!GetTempFileNameA(directory,"tr3",0,temp)){free(data);return 0;}
 FILE *f=fopen(temp,"wb");int ok=0;if(f){ok=fwrite(&head,sizeof head,1,f)==1 && fwrite(data,n,1,f)==1;if(fclose(f))ok=0;}free(data);
 if(ok && MoveFileExA(temp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return 1;DeleteFileA(temp);return 0;
}
int tr3_save_load(const char *path,int index,Tr3Home *home,void *extra,size_t extra_size){
 Tr3Level *l=home->level;HomeWorld *old=l?l->home_world:NULL;if(!old)return 0;
 Tr3SaveHeader head;unsigned char *data=save_read(path,&head);if(!data)return 0;
 size_t wn=save_world_size(l),n=sizeof *home+wn+l->room_count*2*sizeof(uint32_t)+extra_size;
 size_t history_growth=head.version<=9?sizeof old->history:0;wn-=history_growth;n-=history_growth;
 size_t puna_growth=head.version<=8?sizeof(Tr3Puna):0;wn-=puna_growth;n-=puna_growth;
 size_t bat_growth=head.version<=7?offsetof(HomeWorld,puna)-offsetof(HomeWorld,bats):0;wn-=bat_growth;n-=bat_growth;
 size_t kayak_growth=head.version<=6?sizeof(Tr3KayakWakes):0;wn-=kayak_growth;n-=kayak_growth;
 size_t creature_growth=(HOME_CREATURES-32)*sizeof(HomeCreature),node_growth=(HOME_CREATURES-32)*(l->boxes.count+1)*sizeof(Tr3NavNode);
 size_t boss_growth=sizeof(Tr3Tony),region_growth=8;
 size_t legacy_wn=wn-creature_growth-node_growth-boss_growth-region_growth,legacy_n=n-creature_growth-node_growth-boss_growth-region_growth;
 /* Version 2 adds the twelve non-LOT slots immediately after lot_slots.
    Preserve pre-Temple native saves; all following arena bytes remain unchanged. */
 if(head.version==1 && head.home_size==sizeof *home && head.world_size+56==legacy_wn && head.size+56==legacy_n){
  size_t at=sizeof *home+offsetof(HomeWorld,nonlot_slots)-creature_growth;unsigned char *grown=realloc(data,n);
  if(!grown){free(data);return 0;}data=grown;memmove(data+at+48,data+at,head.size-at);memset(data+at,0,48);head.size+=48;head.world_size+=48;
 }
 if(head.version<=2 && head.home_size==sizeof *home && head.world_size+8==legacy_wn && head.size+8==legacy_n){
  size_t at=sizeof *home+offsetof(HomeWorld,shiva_effect_joint)-creature_growth;unsigned char *grown=realloc(data,n);
  if(!grown){free(data);return 0;}data=grown;memmove(data+at+8,data+at,head.size-at);memset(data+at,0,8);head.size+=8;head.world_size+=8;
 }
 /* Version 4 expands per-item creature storage; original active LOT pool limits
    remain five/twelve. Keep existing creature indices and navigation nodes. */
 if(head.version<=3 && head.home_size==sizeof *home && head.world_size==legacy_wn && head.size==legacy_n){
  unsigned char *grown=realloc(data,n);if(!grown){free(data);return 0;}data=grown;
  size_t at=sizeof *home+offsetof(HomeWorld,creatures)+32*sizeof(HomeCreature);
  memmove(data+at+creature_growth,data+at,head.size-at);memset(data+at,0,creature_growth);head.size+=(uint32_t)creature_growth;head.world_size+=(uint32_t)creature_growth;
  HomeCreature *added=(HomeCreature *)(data+at);for(int i=32;i<HOME_CREATURES;i++){added[i-32].index=added[i-32].enemy=added[i-32].carried=-1;added[i-32].lot.head=added[i-32].lot.tail=2047;}
  at=sizeof *home+sizeof(HomeWorld)-boss_growth-region_growth-kayak_growth-bat_growth-puna_growth-history_growth+world_capacity(l)*sizeof(Tr3HomeItem)+32*(l->boxes.count+1)*sizeof(Tr3NavNode);
  memmove(data+at+node_growth,data+at,head.size-at);memset(data+at,0,node_growth);head.size+=(uint32_t)node_growth;head.world_size+=(uint32_t)node_growth;
 }
 /* Version 5 inserts pointer-free Tony state before the item arena. */
 if(head.version<=4 && head.home_size==sizeof *home && head.world_size+boss_growth+region_growth==wn && head.size+boss_growth+region_growth==n){
  size_t at=sizeof *home+offsetof(HomeWorld,tony);unsigned char *grown=realloc(data,n);if(!grown){free(data);return 0;}data=grown;
  memmove(data+at+boss_growth,data+at,head.size-at);memset(data+at,0,boss_growth);head.size+=(uint32_t)boss_growth;head.world_size+=(uint32_t)boss_growth;
 }
 /* Version 6 carries completed regions through world selection and later saves. */
 if(head.version<=5 && head.home_size==sizeof *home && head.world_size+region_growth==wn && head.size+region_growth==n){
  size_t at=sizeof *home+offsetof(HomeWorld,campaign_regions);unsigned char *grown=realloc(data,n);if(!grown){free(data);return 0;}data=grown;
  memmove(data+at+region_growth,data+at,head.size-at);memset(data+at,0,region_growth);head.size+=(uint32_t)region_growth;head.world_size+=(uint32_t)region_growth;
 }
 /* Version 7 adds saved kayak wakes immediately before the item arena. */
 if(kayak_growth && head.home_size==sizeof *home && head.world_size==wn && head.size==n){
  size_t at=sizeof *home+offsetof(HomeWorld,kayak_wakes);unsigned char *grown=realloc(data,n+kayak_growth);if(!grown){free(data);return 0;}data=grown;
  memmove(data+at+kayak_growth,data+at,head.size-at);memset(data+at,0,kayak_growth);head.size+=(uint32_t)kayak_growth;head.world_size+=(uint32_t)kayak_growth;
 }
 wn+=kayak_growth;n+=kayak_growth;
 /* Version 8 carries the original bat pool through saves and reloads. */
 if(bat_growth && head.home_size==sizeof *home && head.world_size==wn && head.size==n){
  size_t at=sizeof *home+offsetof(HomeWorld,bats);unsigned char *grown=realloc(data,n+bat_growth);if(!grown){free(data);return 0;}data=grown;
  memmove(data+at+bat_growth,data+at,head.size-at);memset(data+at,0,bat_growth);head.size+=(uint32_t)bat_growth;head.world_size+=(uint32_t)bat_growth;
 }
 wn+=bat_growth;n+=bat_growth;
 if(puna_growth && head.home_size==sizeof *home && head.world_size==wn && head.size==n){size_t at=sizeof *home+offsetof(HomeWorld,puna);unsigned char *grown=realloc(data,n+puna_growth);if(!grown){free(data);return 0;}data=grown;memmove(data+at+puna_growth,data+at,head.size-at);memcpy(data+at,&old->puna,puna_growth);head.size+=(uint32_t)puna_growth;head.world_size+=(uint32_t)puna_growth;}
 wn+=puna_growth;n+=puna_growth;
 if(history_growth && head.home_size==sizeof *home && head.world_size==wn && head.size==n){size_t at=sizeof *home+offsetof(HomeWorld,history);unsigned char *grown=realloc(data,n+history_growth);if(!grown){free(data);return 0;}data=grown;memmove(data+at+history_growth,data+at,head.size-at);memset(data+at,0,history_growth);head.size+=(uint32_t)history_growth;head.world_size+=(uint32_t)history_growth;}
 wn+=history_growth;n+=history_growth;
 if(head.index!=(unsigned)index || head.size!=n || head.home_size!=sizeof *home || head.world_size!=wn || head.extra_size!=extra_size || head.rooms!=l->room_count || head.identity!=save_hash(l->bytes,l->size,2166136261u)){free(data);return 0;}
 Tr3Home *h=(Tr3Home *)data;HomeWorld *w=(HomeWorld *)(data+sizeof *h);uint32_t *rooms=(uint32_t *)(data+sizeof *h+wn);
 Tr3Room *mapped=malloc(l->room_count*sizeof *mapped);unsigned char *seen=calloc(l->room_count,1);int ok=mapped && seen;
 for(unsigned i=0;ok && i<l->room_count;i++){
  unsigned j=0;for(;j<l->room_count;j++)if(save_offset(l,l->rooms[j].sectors.data)==rooms[2*i])break;
  int alt=(int32_t)rooms[2*i+1];if(j==l->room_count || seen[j] || alt< -1 || alt>=(int)l->room_count){ok=0;break;}seen[j]=1;mapped[i]=l->rooms[j];mapped[i].alternate=(int16_t)alt;
 }
 if(w->count<l->items.count || w->count>world_capacity(l) || (unsigned)h->room>=l->room_count || (unsigned)h->animation>=l->animations.count || h->health<=0 || w->flipped<0 || w->flipped>1 || w->completed || w->rifle_live<0 || w->rifle_live>1)ok=0;
 for(unsigned i=0;ok && i<world_capacity(l);i++){
  Tr3HomeItem *p=w->items+i;if(!save_item_decode(l,p)){ok=0;break;}
  if(i<w->count && ((unsigned)p->animation>=l->animations.count || p->room< -1 || (p->room>=(int)l->room_count && p->room!=255))){ok=0;break;}
 }
 if(!save_item_decode(l,&w->rifle))ok=0;
 for(int i=0;ok && i<HOME_CREATURES;i++){HomeCreature *c=w->creatures+i;if(c->index< -1 || c->index>=(int)w->count || c->lot.head< -1 || (c->lot.head!=2047 && c->lot.head>=(int)l->boxes.count) || c->lot.tail< -1 || (c->lot.tail!=2047 && c->lot.tail>=(int)l->boxes.count)){ok=0;}}
 int steps=0;for(int i=w->active.head;ok && i!=-1;i=w->active.next[i])if(i<0 || i>=(int)w->count || ++steps>(int)w->count){ok=0;break;}
 if(!ok){free(mapped);free(seen);free(data);return 0;}
 /* Earlier Kaliya saves predate Tony's creature/controller binding. Restore
    that missing binding without resetting existing cobras, inventory or geometry. */
 if(head.version<=4)for(unsigned i=0;i<w->count;i++)if(w->items[i].object==73){
  int present=0;for(int j=2;j<HOME_CREATURES;j++)if(w->creatures[j].index==(int)i)present=1;
  if(!present)for(int j=2;j<HOME_CREATURES;j++)if(w->creatures[j].index<0){
   for(int k=2;k<HOME_CREATURES;k++)if(old->creatures[k].index==(int)i){w->creatures[j]=old->creatures[k];w->creatures[j].nodes=NULL;break;}
   Tr3HomeItem *p=w->items+i;p->health=old->items[i].health;p->animation=old->items[i].animation;p->frame=old->items[i].frame;p->state=p->goal=0;memset(p->item_flags,0,sizeof p->item_flags);
   w->tony=old->tony;int carried=w->creatures[j].carried;if(carried>=0){Tr3HomeItem *q=w->items+carried;q->room=255;world_link_room(w,q);world_deactivate(w,q);}break;
  }
 }
 /* London saves written before these controllers had no creature binding.
    Repair only absent bindings; never revive an already bound dead enemy. */
 for(unsigned i=0;i<w->count;i++)if(w->items[i].object==49 || w->items[i].object==40 || w->items[i].object==44 || w->items[i].object==45 || w->items[i].object==46 || w->items[i].object==42 || w->items[i].object==50 || w->items[i].object==25 || w->items[i].object==26 || (w->items[i].object==22 || w->items[i].object==41) || (w->items[i].object==53 || w->items[i].object==65) || w->items[i].object==23 || w->items[i].object==27 || (w->items[i].object==56 || w->items[i].object==39) || w->items[i].object==60 || w->items[i].object==61 || w->items[i].object==62 || w->items[i].object==64 || w->items[i].object==51 || w->items[i].object==63 || w->items[i].object==58 || w->items[i].object==57){
  int present=0;for(int j=2;j<HOME_CREATURES;j++)if(w->creatures[j].index==(int)i)present=1;
  if(!present)for(int j=2;j<HOME_CREATURES;j++)if(w->creatures[j].index<0){
   for(int k=2;k<HOME_CREATURES;k++)if(old->creatures[k].index==(int)i){w->creatures[j]=old->creatures[k];w->creatures[j].nodes=NULL;break;}
   Tr3HomeItem *p=w->items+i,*fresh=old->items+i;p->health=fresh->health;p->animation=fresh->animation;p->frame=fresh->frame;p->state=fresh->state;p->goal=fresh->goal;p->yaw=fresh->yaw;if(p->object==49){p->open=fresh->open;p->other_room=fresh->other_room;}memcpy(p->item_flags,fresh->item_flags,sizeof p->item_flags);
   for(unsigned k=0;k<w->count;k++){Tr3HomeItem *q=w->items+k;if(q->object>=74 && q->object<79 && q->room==p->room && q->x==p->x && q->z==p->z){q->status=3;q->room=255;world_deactivate(w,q);world_link_room(w,q);}}
   int carried=w->creatures[j].carried;if(carried>=0 && (unsigned)carried<w->count){Tr3HomeItem *q=w->items+carried;if(q->status!=2 && q->status!=3){q->room=255;world_link_room(w,q);world_deactivate(w,q);}else if(p->object==39)w->creatures[j].carried=-1;}break;
  }
 }
 /* Pre-Madubu snapshots had no lizard AI or initialized kayak data. */ if(head.version<=8)for(unsigned i=0;i<w->count;i++)if(w->items[i].object==36){
  int present=0;for(int j=2;j<HOME_CREATURES;j++)if(w->creatures[j].index==(int)i)present=1;
  if(!present)for(int j=2;j<HOME_CREATURES;j++)if(w->creatures[j].index<0){
   for(int k=2;k<HOME_CREATURES;k++)if(old->creatures[k].index==(int)i){w->creatures[j]=old->creatures[k];w->creatures[j].nodes=NULL;break;}
   Tr3HomeItem *p=w->items+i;p->health=old->items[i].health;p->animation=old->items[i].animation;p->frame=old->items[i].frame;p->state=p->goal=0;memset(p->item_flags,0,sizeof p->item_flags);
   w->tony=old->tony;int carried=w->creatures[j].carried;if(carried>=0){Tr3HomeItem *q=w->items+carried;q->room=255;world_link_room(w,q);world_deactivate(w,q);}break;
  }
 }
 /* Pre-Madubu snapshots had no lizard AI or initialized kayak data. */
 if(head.version<=6)for(unsigned i=0;i<w->count;i++){
  Tr3HomeItem *p=w->items+i;
  if(p->object==14){p->timer=p->y;p->speed=p->fall=p->age=p->required=p->goal=p->open=0;memset(p->item_flags,0,sizeof p->item_flags);}
  if(p->object==35){int present=0;for(int j=2;j<HOME_CREATURES;j++)if(w->creatures[j].index==(int)i)present=1;
   if(!present)for(int j=2;j<HOME_CREATURES;j++)if(w->creatures[j].index<0){
    for(int k=2;k<HOME_CREATURES;k++)if(old->creatures[k].index==(int)i){w->creatures[j]=old->creatures[k];w->creatures[j].nodes=NULL;break;}
    p->health=old->items[i].health;break;
   }
  }
 }
 for(int i=0;i<32;i++)if((w->bats[i].flags&1) && ((unsigned)w->bats[i].angle>4095 || w->bats[i].phase>63)){free(mapped);free(seen);free(data);return 0;}
 if((unsigned)w->kayak_scrape>1){free(mapped);free(seen);free(data);return 0;}
 /* Pre-UPV saves contain the placed mesh but no vehicle data. */
 for(unsigned i=0;i<w->count;i++)if(w->items[i].object==19 && w->items[i].other_room!=0x555056){Tr3HomeItem *p=w->items+i;memset(p->item_flags,0,sizeof p->item_flags);p->age=p->required=0;p->open=2;p->other_room=0x555056;}
 for(unsigned i=0;i<w->count;i++)if(w->items[i].object==291 && !w->items[i].item_flags[2])world_area51_laser_init(w->items+i);
 /* Pre-Mines snapshots have only the placed cart mesh. */
 for(unsigned i=0;i<w->count;i++)if(w->items[i].object==17 && w->items[i].visual_active!=0x43415254){Tr3HomeItem *p=w->items+i;memset(p->item_flags,0,sizeof p->item_flags);p->health=p->box=p->age=p->required=p->open=p->fall=p->timer=p->other_room=0;p->visual_active=0x43415254;}
 /* Before Tinnos these objects had no controller state. Keep their trigger state. */
 for(unsigned i=0;i<w->count;i++)if((w->items[i].object==47 || w->items[i].object==282) && w->items[i].visual_active!=0x54494e4e){
  Tr3HomeItem *p=w->items+i,*fresh=old->items+i;memcpy(p->item_flags,fresh->item_flags,sizeof p->item_flags);p->health=fresh->health;p->animation=fresh->animation;p->frame=fresh->frame;p->state=fresh->state;p->goal=fresh->goal;p->visual_active=0x54494e4e;
  if(p->object==282 && p->timer>0){p->health=p->timer/30;p->timer=0;}
 }
 /* Preserve live bindings; all disk pointers are discarded or reconstructed. */
 Tr3Home restored=*h;restored.level=l;restored.sound_sink=home->sound_sink;restored.sound_user=home->sound_user;restored.bubble_sink=home->bubble_sink;restored.water_sink=home->water_sink;restored.before_camera=home->before_camera;restored.frame_sink=home->frame_sink;restored.light_sink=home->light_sink;restored.spark_sink=home->spark_sink;
 w->original_boxes=old->original_boxes;w->sound_sink=old->sound_sink;w->sound_user=old->sound_user;
 memcpy(old,w,wn);for(int i=0;i<HOME_CREATURES;i++)old->creatures[i].nodes=(Tr3NavNode *)(old->items+world_capacity(l))+i*(l->boxes.count+1);
 l->boxes.data=(const uint8_t *)((Tr3NavNode *)(old->items+world_capacity(l))+HOME_CREATURES*(l->boxes.count+1));
 memcpy(l->rooms,mapped,l->room_count*sizeof *mapped);*home=restored;
 if(extra_size)memcpy(extra,rooms+2*l->room_count,extra_size);
 free(mapped);free(seen);free(data);return 1;
}
