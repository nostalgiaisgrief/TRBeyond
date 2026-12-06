/* SaveLevelData(0) 45a4b0 and RestoreLevelData(0) 45b230. A killed placed
   item uses a removal record. A collected trigger-64/128 pickup retains its
   status and fourth item flag instead. */
static int hub_animated_object(int object){
 return is_door(object)||(object>=260&&object<=283)||object==113||object==118||object==135||object==154||object==155||object==306||object==315||object==317||object==318||
        (object>=427&&object<=449)||(object>=451&&object<=457);
}
static int hub_flags_object(int object){return is_pickup(object)||object==132||object==144||object==348||(object>=150&&object<=152)||(object>=284&&object<=295);}
static int hub_creature(int level,int object){
 return (level==3&&object==106)||(level==36&&(object==41||object==43||object==90||object==91))||(level==37&&object==102)||((level==1||level==2)&&object==73);
}
static int hub_positioned(int level,int object){
 return is_pickup(object)||hub_creature(level,object)||object==118||object==150;
}
static int hub_item_changed(const Tr4GWorld *w,const Tr4GItem *i){
 return (hub_creature(w->script_level,i->object)||hub_animated_object(i->object)||hub_flags_object(i->object))&&(i->flags&0xbf20);
}
int tr4g_hub_store(Tr4GWorld *w){
 unsigned count=0;
 if(w->hub)for(unsigned j=0;j<w->hub->item_count;j++)count+=w->hub->records[j].item.level!=w->script_level;
 for(unsigned j=0;j<w->nitems;j++)count+=hub_item_changed(w,&w->items[j])!=0;
 Tr4GHub *next=calloc(1,sizeof *next+count*sizeof(Tr4GHubRecord));if(!next)return 0;
 if(w->hub){
  memcpy(next->pickups,w->hub->pickups,sizeof next->pickups);
  memcpy(next->levels,w->hub->levels,sizeof next->levels);
  for(unsigned j=0;j<w->hub->item_count;j++){
   const Tr4GHubRecord *r=&w->hub->records[j];if(r->item.level!=w->script_level)next->records[next->item_count++]=*r;
  }
 }
 free(w->hub);w->hub=next;
 for(unsigned j=0;j<w->nitems;j++){
  const Tr4GItem *i=&w->items[j];if(!hub_item_changed(w,i))continue;
  Tr4GHubRecord *r=&next->records[next->item_count++];Tr4GHubItem *d=&r->item;
  *d=(Tr4GHubItem){.level=(uint16_t)w->script_level,.item=(uint16_t)j,.object=(uint16_t)i->object,.flags=(uint16_t)i->flags,
   .animation=i->pose.animation,.frame=i->pose.frame,.state=i->pose.state,.goal=i->pose.goal,.required=i->guide.required,
   .timer=(int16_t)i->timer,.active=(uint8_t)i->active,.status=(uint8_t)i->status};
  memcpy(d->aux,i->aux,sizeof d->aux);
  if(hub_positioned(w->script_level,i->object)){
   const Tr4GPlayer *p=&i->pose;
   r->x=p->x;r->y=p->y;r->z=p->z;r->room=p->room;r->yaw=p->yaw;r->pitch=p->pitch;r->roll=p->roll;
   r->speed=p->speed;r->fall=p->fall;r->gravity=!!p->gravity;r->health=p->health;
   r->has_ai=i->guide.nav.nodes!=NULL;r->max_turn=i->guide.max_turn;r->attack=i->guide.attack;
   r->creature_flags=i->guide.flags;r->mood=i->guide.mood;memcpy(r->joints,i->guide.joints,sizeof r->joints);
   if(i->object==73){d->aux[2]=i->guide.local;d->aux[3]=i->guide.sequence;}
  }
 }
 uint32_t *row=next->pickups[w->script_level];
 memset(row,0,sizeof next->pickups[0]);
 for(unsigned j=0;j<w->nitems;j++){
  const Tr4GItem *i=&w->items[j];if(!is_pickup(i->object))continue;
  if(i->removed)row[j]=0x10000;
  else if(i->hidden&&i->aux[3]==1)row[j]=0x20000|(i->active?0x40000:0)|(uint16_t)i->flags;
 }
 Tr4GHubLevel *level=&next->levels[w->script_level];memset(level,0,sizeof *level);
 level->visited=1;
 level->pending_effect=w->tutorial.pending_effect;level->flip_status=w->flip_status;
 memcpy(level->music_flags,w->tutorial.music_flags,sizeof level->music_flags);
 level->fly_once=(uint8_t)w->fly.once;
 for(int j=0;j<10;j++){level->flips|=(uint16_t)(!!w->flipped[j]<<j);level->flip_flags[j]=(uint16_t)(w->flip_flags[j]>>8);}
 for(unsigned j=0;j<w->nsinks&&j<1024;j++)if(w->sinks[j].flags&0x100)level->camera_once[j>>3]|=(uint8_t)(1u<<(j&7));
 return 1;
}
void tr4g_hub_restore(Tr4GWorld *w){
 if(!w->hub)return;
 const Tr4GHubLevel *level=&w->hub->levels[w->script_level];
 if(level->visited){
  for(int j=0;j<10;j++){
   if(((level->flips>>j)&1)!=w->flipped[j])tr4g_flip(w,j);
   w->flip_flags[j]=(int)level->flip_flags[j]<<8;
  }
  w->flip_status=level->flip_status;w->tutorial.pending_effect=level->pending_effect;
  memcpy(w->tutorial.music_flags,level->music_flags,sizeof level->music_flags);
  w->fly.once=level->fly_once;
  for(unsigned j=0;j<w->nsinks&&j<1024;j++)if(level->camera_once[j>>3]&(1u<<(j&7)))w->sinks[j].flags|=0x100;
 }
 for(unsigned j=0;j<w->hub->item_count;j++){
  const Tr4GHubRecord *r=&w->hub->records[j];const Tr4GHubItem *d=&r->item;if(d->level!=w->script_level||d->item>=w->nitems)continue;
  Tr4GItem *i=&w->items[d->item];int socket=i->object>=260&&i->object<=271;
  if((i->object!=d->object&&!(socket&&i->object+12==d->object))||(unsigned)d->animation>=w->na)continue;
  if(d->flags&0x8000){
   free(i->guide.nav.nodes);i->guide.nav.nodes=NULL;i->flags|=0x8100;i->active=0;i->status=2;i->hidden=i->removed=1;continue;
  }
  int positioned=hub_positioned(w->script_level,i->object);
  if(positioned&&(unsigned)r->room>=w->nr)continue;
  i->flags=d->flags;i->active=d->active;i->status=d->status;i->hidden=i->status==3;i->timer=d->timer;
  if(!hub_flags_object(i->object)){
   int animation=d->animation;
   if(socket&&(i->status==1||i->status==2)){
    /* 45b99f applies the stored relative animation to the filled model. */
    int filled=i->object+12;
    animation=w->object_animation[filled]+(uint8_t)(animation-w->object_animation[d->object]);
    if((unsigned)animation>=w->na)continue;
    i->object=filled;
   }
   i->pose.animation=(int16_t)animation;i->pose.frame=d->frame;i->pose.state=d->state;i->pose.goal=d->goal;i->guide.required=d->required;
  }
  memcpy(i->aux,d->aux,sizeof i->aux);
  if(positioned){
   Tr4GPlayer *p=&i->pose;p->x=r->x;p->y=r->y;p->z=r->z;p->room=r->room;p->yaw=r->yaw;p->pitch=r->pitch;p->roll=r->roll;
   p->gravity=r->gravity;p->speed=r->speed;p->fall=r->fall;
   if(hub_creature(w->script_level,i->object))p->health=r->health;
   if(r->has_ai){tr4g_ground_creature_start(w,i);i->guide.max_turn=r->max_turn;i->guide.attack=r->attack;
    i->guide.flags=r->creature_flags;i->guide.mood=r->mood;memcpy(i->guide.joints,r->joints,sizeof r->joints);}
   if(i->object==73){i->guide.local=d->aux[2];i->guide.sequence=d->aux[3];}
  }
  if((i->object==151||i->object==152)&&i->aux[1])alter_block_floor(w,i,i->object==151?-1024:-2048);
  /* 45b230 restores the animation. The first 44e010 update opens the sectors. */
 }
 for(unsigned j=0;j<w->nitems;j++){
  Tr4GItem *i=&w->items[j];uint32_t record=w->hub->pickups[w->script_level][j];
  if(!record||!is_pickup(i->object))continue;
  i->hidden=1;
  if(record==0x10000){i->removed=1;i->active=0;i->status=2;i->flags|=0x8100;}
  else{i->aux[3]=1;i->flags=(uint16_t)record;i->status=3;i->active=!!(record&0x40000);}
 }
}
