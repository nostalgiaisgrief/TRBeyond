/* Root EXE: AnimateItem 449b90, TriggerActive 44b620, SwitchTrigger 461b10,
   SwitchControl 461cf0, DoorControl 44e010, FloorSwitchCollision 462ae0.
   Angkor dry floor-levers, ordinary doors and ordinary pickups only. */
static int is_door(int object){return object>=322&&object<=329;}
/* The weapon flags and ammunition counters occupy separate fields in Lara's
   original inventory. Each row mirrors one award branch in 43eb80. */
typedef struct {int object,weapon,ammo,amount;} Tr4GEquipmentAward;
static const Tr4GEquipmentAward equipment_awards[]={
 {349,349,350,-1}, {351,351,352,30}, {352,0,352,30},
 {353,353,354,36}, {354,0,354,36}, {355,0,355,36},
 {356,356,357,10}, {357,0,357,10}, {358,0,358,10}, {359,0,359,10},
 {361,361,362,10}, {362,0,362,4}, {363,0,363,4}, {364,0,364,4},
 {366,366,367,6}, {367,0,367,6}, {373,0,373,12}
};
static const Tr4GEquipmentAward *equipment_award(int object){
 if(object<349||object>373)return NULL;
 for(unsigned j=0;j<sizeof equipment_awards/sizeof equipment_awards[0];j++)
  if(equipment_awards[j].object==object)return &equipment_awards[j];
 return NULL;
}
static int is_tool_pickup(int object){return object==246||object==296||object==300||object==370;}
static int is_pickup(int object){return (object>=175&&object<=214)||(object>=252&&object<=257)||object==247||object==368||object==369||is_tool_pickup(object)||equipment_award(object)!=NULL;}
/* Gameflow 451bc3. A normal exit snapshots Lara. A matching ResetHUB
   destination clears puzzle counts, combination bits and keys at 45a142. */
void tr4g_exit_inventory(const Tr4GWorld *w,int destination,int reset_destination,int inventory[465]){
 memcpy(inventory,w->inventory,sizeof w->inventory);
 if((w->level_flags&0x400)&&destination==reset_destination)memset(inventory+175,0,(214-175+1)*sizeof *inventory);
}
/* Puzzle counts wrap as bytes; puzzle-combination pieces are unique bits.
   Medipacks use signed shorts, with -1 representing unlimited (43eb80). */
void tr4g_inventory_add(Tr4GWorld *w,int object){
 if(object>=175&&object<=186)w->inventory[object]=(uint8_t)(w->inventory[object]+1);
 else if((object>=187&&object<=214)||(object>=252&&object<=257))w->inventory[object]=1;
 else if(is_tool_pickup(object)){
  /* 43ed94 skips the loose sight when any weapon already has one attached. */
  int mounted=w->inventory[349]|w->inventory[351]|w->inventory[353]|w->inventory[356]|w->inventory[361]|w->inventory[366];
  if(object!=370||!(mounted&4))w->inventory[object]=1;
 }
 else if((object==368||object==369)&&w->inventory[object]!=-1)w->inventory[object]=(int16_t)(w->inventory[object]+1);
 else{
  const Tr4GEquipmentAward *award=equipment_award(object);
  if(!award)return;
  if(award->weapon&&!(w->inventory[award->weapon]&1))w->inventory[award->weapon]=9;
  if(award->amount==-1)w->inventory[award->ammo]=-1;
  else if(w->inventory[award->ammo]!=-1)w->inventory[award->ammo]=(int16_t)(w->inventory[award->ammo]+award->amount);
 }
}
int tr4g_combine_equipment(Tr4GWorld *w,int first,int second){
 int weapon=first==370?second:first;
 if((first==370||second==370)&&(weapon==356||weapon==366)){
  if(!w->inventory[370]||!(w->inventory[weapon]&1)||(w->inventory[weapon]&4))return 0;
  w->inventory[370]=0;w->inventory[weapon]|=4;return weapon; /* 43e420 / 43e480 */
 }
 if(!((first==296&&second==300)||(first==300&&second==296)))return 0;
 /* 43e770: one denotes an empty skin. Transfer until the destination is full. */
 int capacity=second==296?3:5,amount=w->inventory[first]-1,space=capacity+1-w->inventory[second];
 if(w->inventory[second]<1||amount<=0||space<=0)return 0;
 int transfer=amount<space?amount:space;
 w->inventory[first]-=transfer;w->inventory[second]+=transfer;return second;
}
int tr4g_remove_sight(Tr4GWorld *w,int weapon){
 if((weapon!=356&&weapon!=366)||!(w->inventory[weapon]&4))return 0;
 w->inventory[weapon]&=~4;w->inventory[370]=1;return 1;
}
/* Lara's standing item-use routine at 424e90. The selected object encodes
   both the skin and its contents. The inventory byte counts from one. */
static int waterskin_action(Tr4GWorld *w,Tr4GPlayer *p,int wet){
 int selected=p->chosen_item;
 if(selected<296||selected>305||p->state!=2||p->animation!=103||p->gun_status)return 0;
 int small=selected<300,object=small?296:300,full=small?4:6;
 int amount=w->inventory[object];
 if(amount<1||amount>full||selected!=object+amount-1)return 0;
 int fill=wet&&amount<full;
 for(unsigned j=0;j<w->nitems;j++)if(w->items[j].object==0){
  w->items[j].aux[2]=25;
  if(!fill&&amount>1)w->items[j].aux[3]=(int16_t)(amount-1);
  break;
 }
 if(!fill&&amount==1)return 0;
 int animation=fill?401:400;
 if((unsigned)animation>=w->na)return 0;
 w->inventory[object]=fill?full:1;
 p->animation=(int16_t)animation;p->frame=w->animations[animation].base;
 p->state=p->goal=89;p->gun_status=1;p->chosen_item=-1;return 1;
}
static int use_selected_skin(Tr4GWorld *w,Tr4GPlayer *p){
 if(p->chosen_item<296||p->chosen_item>305)return 0;
 int32_t joints[7][3];int wet=0;
 if(tr4g_mesh_origins(w,p,&w->bones[0][0],7,joints)==7){
  for(int j=3;j<=6;j+=3){
   Tr4GQuery q=tr4g_query(w,p->room,joints[j][0],joints[j][1],joints[j][2]);
   if((unsigned)q.room<w->nr&&(w->rooms[q.room].flags&1))wet=1;
  }
 }
 return waterskin_action(w,p,wet);
}
/* Original combine table 4aead4 and callbacks 43e4e0..43e5c0. */
int tr4g_combine_puzzle(Tr4GWorld *w,int first,int second){
 if(first<187||first>202||second<187||second>202||((first-187)^1)!=second-187||!w->inventory[first]||!w->inventory[second])return 0;
 w->inventory[first]=w->inventory[second]=0;int result=175+(first-187)/2;w->inventory[result]=1;return result;
}
/* PuzzleDone 458690 reads the filled moveable from the object table. */
int tr4g_puzzle_convert(const Tr4GWorld *w,Tr4GItem *item){
 if(item->object<260||item->object>271)return 0;
 int object=item->object+12,animation=w->object_animation[object];
 if(animation<0||(unsigned)animation>=w->na)return 0;
 item->object=object;set_animation(w,&item->pose,animation);item->active=1;item->flags|=0x3e20;item->status=1;return 1;
}
/* Inventory use branches 43eaa0/43eaf7. */
int tr4g_use_medipack(Tr4GWorld *w,Tr4GPlayer *p,int object){
 if((object!=368&&object!=369)||!w->inventory[object]||((p->health<=0||p->health>=1000)&&!p->poison))return 0;
 if(w->inventory[object]!=-1)w->inventory[object]--;p->poison_target=0;int16_t health=(int16_t)(p->health+(object==369?500:1000));p->health=health>1000?1000:health;return 1;
}
/* ControlPhase 4498e5 and camera poison convergence 48ff41. */
void tr4g_poison_tick(Tr4GPlayer *p,unsigned phase){
 if(!p->poison)return;
 if(p->poison>4096)p->poison=4096;
 else {if(p->poison_target)p->poison_target=(int16_t)(p->poison_target+1);if(p->poison<256)return;}
 if(!(phase&255))p->health=(int16_t)(p->health-(p->poison>>8));
}
void tr4g_poison_settle(Tr4GPlayer *p){
 if(p->poison_target==p->poison)return;p->poison=(int16_t)(p->poison+((p->poison_target-p->poison)>>4));
 if(abs(p->poison_target-p->poison)<16)p->poison=p->poison_target;
}
/* Von Croy's scripted target lookup, root 418fa0. Preserve file order:
   duplicate sequence numbers are meaningful, and room 255 is disabled. */
int tr4g_guide_marker(const Tr4GWorld *w,int sequence,Tr4GAiMarker *target){
 for(uint32_t j=0;j<w->nai_markers;j++){
  const Tr4GAiMarker *m=&w->ai_markers[j];if(m->sequence!=sequence||m->room==255)continue;
  *target=*m;if(!(m->flags&32)){target->x+=mul_shift(tr4g_sin(w,m->yaw),256,14);target->z+=mul_shift(tr4g_cos(w,m->yaw),256,14);}return 1;
 }return 0;
}
/* AlterFloorHeight 44a0d0. The upper sector supplies the ceiling when
   reopening a column whose floor was marked solid. */
static void alter_block_floor(Tr4GWorld *w,const Tr4GItem *i,int delta){
 const Tr4GPlayer *p=&i->pose;Tr4GQuery lower=tr4g_query(w,p->room,p->x,p->y,p->z);
 if(lower.room<0||(unsigned)lower.room>=w->nr||lower.sector<0)return;
 Tr4GQuery upper=tr4g_query(w,lower.room,p->x,p->y+delta-1024,p->z);
 if(upper.room<0||(unsigned)upper.room>=w->nr||upper.sector<0)return;
 Tr4GSector *s=&w->rooms[lower.room].sectors[lower.sector];
 int ceiling=w->rooms[upper.room].sectors[upper.sector].ceiling;
 if(s->floor==-127)s->floor=(int8_t)(ceiling+delta/256);
 else{s->floor=(int8_t)(s->floor+delta/256);if(s->floor==ceiling)s->floor=-127;}
 unsigned box=(s->box>>4)&2047;
 if(box<w->nboxes&&(w->boxes[box].overlap&0x8000)){
  if(delta<0)w->boxes[box].overlap|=0x4000;else w->boxes[box].overlap&=~0x4000;
 }
}
void tr4g_flip(Tr4GWorld *w,int group){
 if(group<0||group>=32)return;
 for(uint32_t j=0;j<w->nr;j++){Tr4GRoom *r=&w->rooms[j];if(r->alternate<0||r->group!=group)continue;int alternate=r->alternate;Tr4GRoom tmp=*r;*r=w->rooms[alternate];w->rooms[alternate]=tmp;r->alternate=alternate;w->rooms[alternate].alternate=-1;
  for(unsigned k=0;k<w->nitems;k++){Tr4GItem *i=&w->items[k];if(i->pose.room==(int)j&&i->aux[1]&&(i->object==151||i->object==152))alter_block_floor(w,i,i->object==151?-1024:-2048);}
 }
 w->flipped[group]^=1;w->flip_status=w->flipped[group]; /* 44c62d: last changed group, not any active group. */
 for(uint32_t j=0;j<w->nitems;j++)if(w->items[j].guide.nav.nodes)w->items[j].guide.nav.target=2047;
}
int tr4g_trigger_active(Tr4GItem *i){
 int active=!(i->flags&0x4000);
 if((i->flags&0x3e00)!=0x3e00)return !active;
 if(i->timer>0){if(!--i->timer)i->timer=-1;}
 else if(i->timer< -1){if(++i->timer==-1)i->timer=0;}
 return i->timer<=-1?!active:active;
}
void tr4g_item_animate(const Tr4GWorld *w,Tr4GItem *i){
 Tr4GPlayer *p=&i->pose;if(p->animation<0||(uint32_t)p->animation>=w->na)return;
 const Tr4GAnimation *a=&w->animations[p->animation];p->frame++;
 for(int j=0;p->state!=p->goal&&j<a->num_states;j++){
  int si=a->states+j;if(si<0||(uint32_t)si>=w->ns)break;const int16_t *s=w->states+si*3;if(s[0]!=p->goal)continue;
  for(int k=0;k<s[1];k++){int di=s[2]+k;if(di<0||(uint32_t)di>=w->nd)break;const int16_t *d=w->dispatches+di*4;
   if(p->frame>=d[0]&&p->frame<=d[1]&&d[2]>=0&&(uint32_t)d[2]<w->na){p->animation=d[2];p->frame=d[3];a=&w->animations[p->animation];p->state=a->state;if(i->guide.required==p->state)i->guide.required=0;goto item_changed;}}
  break;
 }
item_changed:
 if(p->frame>a->end){
  unsigned ci=(uint16_t)a->commands;
  for(int j=0;j<a->num_commands&&ci<w->nc;j++){int c=w->commands[ci++],n=c==1?3:c==2||c==5||c==6?2:0;if(ci+(unsigned)n>w->nc)return;
   if(c==1){int x=w->commands[ci],z=w->commands[ci+2],sn=tr4g_sin(w,p->yaw),cs=tr4g_cos(w,p->yaw);p->x+=(x*cs+z*sn)>>14;p->z+=(z*cs-x*sn)>>14;p->y+=w->commands[ci+1];}
   else if(c==2){p->fall=w->commands[ci];p->speed=w->commands[ci+1];p->gravity=1;}
   else if(c==4)i->status=2;
   ci+=(unsigned)n;
  }
  if(a->next<0||(uint32_t)a->next>=w->na)return;p->animation=a->next;p->frame=a->next_frame;a=&w->animations[p->animation];if(p->state!=a->state)p->state=p->goal=a->state;
 }
 /* 449d43: the currently reconstructed guide, boar, lever and door objects
    do not have the aquatic-object flag. Other object families are not yet
    dispatched here until their root initialization/control is reconstructed. */
 int scenery_audio=(i->object>=427&&i->object<=449)||(i->object>=451&&i->object<=457);
 int seth_audio=w->script_level==3&&(i->object==106||i->object==272||i->object==273);
 if(w->sound_event&&(scenery_audio||seth_audio||i->object==39||i->object==73||i->object==306||i->object==315||i->object==317||i->object==318||is_door(i->object))&&p->room>=0&&(uint32_t)p->room<w->nr){
  unsigned ci=(uint16_t)a->commands;int wet=w->rooms[p->room].flags&1;
  for(int j=0;j<a->num_commands&&ci<w->nc;j++){int cmd=w->commands[ci++],n=cmd==1?3:cmd==2||cmd==5||cmd==6?2:0;if(ci+(unsigned)n>w->nc)break;
   if(cmd==5&&w->commands[ci]==p->frame){unsigned code=(uint16_t)w->commands[ci+1],kind=code&0xc000;if(!kind||kind==(wet?0x8000u:0x4000u))tr4g_sound_emit(w,code&0x3fff,p,0);}ci+=(unsigned)n;
  }
 }
 int lateral=0;if(p->gravity){p->fall=(int16_t)(p->fall+(p->fall>=128?1:6));p->y+=p->fall;}
 else {p->speed=(int16_t)anim_speed(a,p->frame);lateral=(int32_t)((uint32_t)a->lateral+(uint32_t)a->lateral_acceleration*(uint32_t)(p->frame-a->base))>>16;}
 p->x+=mul_shift(tr4g_sin(w,p->yaw),p->speed,14)+mul_shift(tr4g_sin(w,p->yaw+16384),lateral,14);
 p->z+=mul_shift(tr4g_cos(w,p->yaw),p->speed,14)+mul_shift(tr4g_cos(w,p->yaw+16384),lateral,14);
}
static int door_nav_box(const Tr4GWorld *w,Tr4GSector *s,int x,int z){
 int room=door(w,s),index;if(room!=255){Tr4GSector *other=sector_at(w,room,x,z,0,&index);if(other)s=other;}
 int box=(s->box>>4)&2047;return (unsigned)box<w->nboxes&&(w->boxes[box].overlap&0x8000)?box:2047;
}
static void door_open(const Tr4GWorld *w,Tr4GItem *i,int open){
 for(int j=0;j<4;j++)if(i->door_sector[j]){Tr4GSector *s=i->door_sector[j];if(open)*s=i->saved[j];else {s->data=0;s->box|=0x7ff0;s->floor=s->ceiling=-127;s->pit=s->sky=255;}
  int box=i->door_box[j];if((unsigned)box<w->nboxes){if(open)w->boxes[box].overlap&=~0x4000;else w->boxes[box].overlap|=0x4000;for(uint32_t k=0;k<w->nitems;k++)if(w->items[k].guide.nav.nodes)w->items[k].guide.nav.target=2047;}
 }
 i->open=open;
}
void tr4g_scene_start(Tr4GWorld *w,Tr4GPlayer *p){
 w->cut_played=0;
 memset(&w->horus_effects,0,sizeof w->horus_effects);
 memset(&w->pistols,0,sizeof w->pistols);w->pistols.target=-1;
 memset(&w->torch,0,sizeof w->torch);w->torch.item=-1;
 memset(&w->fly,0,sizeof w->fly);w->fly.fov=0x38e0;w->fly.eye[3]=w->start[4];
 if(w->cut){const uint8_t *data=w->cut->archive;size_t bytes=w->cut->archive_bytes;memset(w->cut,0,sizeof *w->cut);w->cut->archive=data;w->cut->archive_bytes=bytes;}
 w->race_timer=0;
 w->pickup_align=(Tr4GPickupAlign){.bounds={-256,256,-640,640,-511,0,-1820,1820,-5460,5460,0,0},.target={0,0,-460}};
 w->camera_script=(Tr4GCameraScript){.number=-1,.last=-1,.speed=10,.item=-1,.last_item=-1};memcpy(w->sinks,w->sinks_initial,w->nsinks*sizeof *w->sinks);
 tr4g_darts_reset(w);
 memset(&w->debris,0,sizeof w->debris);tr4g_debris_pool_reset(&w->debris);memset(&w->shards,0,sizeof w->shards);
 memset(w->fire_particles,0,sizeof w->fire_particles);w->fire_cursor=1;
 w->nflames=0;
 memset(w->fire_sparks,0,sizeof w->fire_sparks);w->fire_spark_cursor=0;w->fire_draw_random=w->random_seed;
 memset(w->blood,0,sizeof w->blood);w->blood_cursor=0;
 w->temple_light_count=0;w->temple_flash=0;
 memcpy(w->floor,w->floor_initial,w->nfloor*2);
 for(int g=0;g<32;g++)if(w->flipped[g])tr4g_flip(w,g);memset(w->flip_flags,0,sizeof w->flip_flags);w->flip_status=0;
 /* Restore sectors before resetting item data (Home can be used repeatedly). */
 for(uint32_t j=0;j<w->nitems;j++)if(is_door(w->items[j].object))door_open(w,&w->items[j],1);
 for(unsigned j=0;j<w->nr;j++){Tr4GRoom *r=&w->rooms[j];for(int k=0;k<r->nx*r->nz;k++)r->sectors[k].floor=r->original_floors[k];}
 for(uint32_t j=0;j<w->nboxes;j++)if(w->boxes[j].overlap&0x8000)w->boxes[j].overlap|=0x4000;
 for(uint32_t j=0;j<w->nitems;j++)free(w->items[j].guide.nav.nodes);
 w->secrets=w->secret_bits=0;w->next_level=w->next_level_timer=0;
 memset(w->items,0,w->nitems*sizeof *w->items);memset(w->inventory,0,sizeof w->inventory);w->inventory[369]=3;w->inventory[368]=1;tr4g_reset(w,p); /* 45c091,45c097 */
 /* InitializeLara 45c07d..45c0a0. */
 w->inventory[349]=9;w->inventory[350]=-1;w->inventory[371]=1;w->inventory[373]=3;
 int guide_enabled=w->tutorial.enabled;memset(&w->tutorial,0,sizeof w->tutorial);w->tutorial.enabled=guide_enabled;w->tutorial.random=w->random_seed;w->tutorial.active_track=w->tutorial.play_track=w->tutorial.pending_effect=-1;
 w->tutorial.ambient_track=w->ambient_track;w->tutorial.play_loop=1;w->tutorial.play_track=w->ambient_track;
 w->tutorial.speech_progress=0x80; /* No speech gate before Lara's first floor-trigger pass. */
 for(uint32_t j=0;j<w->nai_markers;j++)w->ai_markers[j].room=w->ai_rooms[j];
 for(uint32_t j=0;j<w->nitems;j++){
  Tr4GItem *i=&w->items[j];Tr4GItemSeed *s=&w->seeds[j];i->object=s->object;i->flags=s->flags;i->trigger=s->trigger;
  i->room_order=j+1; /* InitializeItem prepends each item to its room list. */
  i->pose.x=s->x;i->pose.y=s->y;i->pose.z=s->z;i->pose.yaw=i->pose.move_angle=(int16_t)s->yaw;i->pose.room=(int16_t)s->room;set_animation(w,&i->pose,s->animation);
  if(i->object==39){set_animation(w,&i->pose,s->animation+11);i->pose.health=15;i->guide.mesh_swap=0x40080;i->guide.max_turn=182;} /* 419560, 455470 */
  if(i->object==172&&w->script_level==3){set_animation(w,&i->pose,s->animation+1);i->pose.state=i->pose.goal=2;i->aux[2]=(int16_t)abs(i->trigger);} /* 4535f0 */
  if(i->object==73){set_animation(w,&i->pose,s->animation+6);i->pose.state=i->pose.goal=1;i->pose.health=40;} /* 41bf00 */
  if(i->object==47&&w->script_level==4){set_animation(w,&i->pose,s->animation+(i->trigger==2?12:19));i->pose.state=i->pose.goal=(int16_t)(i->trigger==2?8:0);i->pose.health=15;i->hidden=i->trigger!=2;i->status=i->trigger==2?2:3;}
  if(i->object==102&&w->script_level==37){
   i->pose.health=80;i->pose.state=i->pose.goal=1;i->hidden=1;i->status=3;
   i->aux[0]=(int16_t)(s->x>>10);i->aux[1]=(int16_t)(s->y>>8);i->aux[2]=(int16_t)(s->z>>10);
  }
  if(i->object==45&&w->script_level==38){
   set_animation(w,&i->pose,s->animation+4);i->pose.state=i->pose.goal=12;i->pose.health=500;i->hidden=1;i->status=3;
  }
  if(i->object==90&&(w->script_level==36||w->script_level==37)){
   set_animation(w,&i->pose,s->animation+5);i->pose.state=i->pose.goal=6;i->pose.health=5;i->hidden=1;i->status=3;
  }
  if(i->object==91&&(w->script_level==3||w->script_level==4||w->script_level==36)){
   set_animation(w,&i->pose,s->animation+(i->trigger?1:8));i->pose.state=i->pose.goal=1;i->pose.health=16;i->hidden=!i->trigger;i->status=i->trigger?2:3;
  }
  if((i->object==41||i->object==43)&&w->script_level==36){
   set_animation(w,&i->pose,w->object_animation[43]+(i->trigger==4?62:18));
   i->pose.state=i->pose.goal=(int16_t)(i->trigger==4?39:0);
   if(i->trigger==4){i->pose.x+=mul_shift(tr4g_sin(w,i->pose.yaw),256,14);i->pose.z+=mul_shift(tr4g_cos(w,i->pose.yaw),256,14);}
   i->pose.health=(int16_t)(i->object==41?25:35);i->aux[1]=-1;i->aux[2]=(int16_t)(i->object==41?24:0);
   i->guide.mesh_swap=i->object==41?0x7fc010:0x880;i->guide.local=-1;i->hidden=1;i->status=3;
  }
  if(i->object==106&&w->script_level==3){
   set_animation(w,&i->pose,s->animation+2);
   i->pose.state=i->pose.goal=1;
   i->pose.health=8;
   i->hidden=1;i->status=3;
  }
  if(i->object==37&&w->script_level==3){
   /* InitializeGuide 405f20: the cave guide starts in animation +4, state 1. */
   set_animation(w,&i->pose,s->animation+4);i->pose.state=i->pose.goal=1;i->pose.health=-16384;i->active=i->status=1;i->guide.mesh_swap=0x40000;
   for(uint32_t k=0;k<w->nai_markers;k++){Tr4GAiMarker *m=&w->ai_markers[k];if(m->object<403&&m->room==i->pose.room&&m->x==i->pose.x&&m->z==i->pose.z){i->guide.sequence=m->sequence;m->room=255;}}
  }
  if(is_pickup(i->object)&&((i->trigger&63)==0||(i->trigger&63)==3||(i->trigger&63)==4))i->pose.y-=frame_bound(w,&i->pose,3);
  if(i->flags&0x100){i->hidden=1;i->status=3;i->flags-=0x100;}
  if((i->flags&0x3e00)==0x3e00){i->flags=(i->flags-0x3e00)|0x4020;i->active=1;i->status=1;}
  tr4g_trap_start(i);
  if(i->object==134&&w->script_level==3){ /* 453370: pendulum pivot, offset from placed mesh. */
   i->pose.x+=tr4g_sin(w,i->pose.yaw+16384)>>5;i->pose.z+=tr4g_cos(w,i->pose.yaw+16384)>>5;
   i->aux[0]=(int16_t)(i->pose.x>>8);i->aux[1]=(int16_t)((i->pose.y-4608)>>8);i->aux[2]=(int16_t)(i->pose.z>>8);i->aux[3]=50;
  }
  if(i->object==321){i->aux[3]=(int16_t)i->trigger;i->trigger=abs(i->trigger);if(i->status==3){i->status=0;i->aux[1]=1;}}
  if(i->object==151||i->object==152){
   Tr4GQuery q=tr4g_query(w,i->pose.room,i->pose.x,i->pose.y,i->pose.z);
   if(q.sector>=0&&(unsigned)q.room<w->nr){unsigned box=(w->rooms[q.room].sectors[q.sector].box>>4)&2047;if(box<w->nboxes)w->boxes[box].overlap&=~0x4000;}
   if(i->trigger==2){i->flags|=0x3e20;i->active=i->status=1;}
  }
 }
 for(uint32_t j=0;j<w->nitems;j++)if(w->items[j].object==408){int active=w->items[j].active;w->items[j].active=1;tr4g_trap_tick(w,&w->items[j],p);w->items[j].active=active;}
 /* Save both portal faces before shutting any door; do not lose shared data. */
 for(uint32_t j=0;j<w->nitems;j++){
  Tr4GItem *i=&w->items[j];for(int k=0;k<4;k++)i->door_box[k]=2047;if(!is_door(i->object))continue;Tr4GPlayer *q=&i->pose;
  int dx=q->yaw==16384?-1024:q->yaw==-16384?1024:0,dz=q->yaw==0?-1024:q->yaw==-32768?1024:0,idx;
  Tr4GSector *a=sector_at(w,q->room,q->x+dx,q->z+dz,0,&idx);if(!a)continue;i->door_sector[0]=a;i->saved[0]=*a;i->door_box[0]=(int16_t)door_nav_box(w,a,q->x+dx,q->z+dz);
  int alt=w->rooms[q->room].alternate;if(alt>=0){Tr4GSector *b=sector_at(w,alt,q->x+dx,q->z+dz,0,&idx);if(b){i->door_sector[2]=b;i->saved[2]=*b;i->door_box[2]=(int16_t)door_nav_box(w,b,q->x+dx,q->z+dz);}}
  int dest=door(w,a);if(dest!=255){Tr4GSector *b=sector_at(w,dest,q->x,q->z,0,&idx);if(b){i->door_sector[1]=b;i->saved[1]=*b;i->door_box[1]=(int16_t)door_nav_box(w,b,q->x,q->z);}alt=w->rooms[dest].alternate;if(alt>=0){b=sector_at(w,alt,q->x,q->z,0,&idx);if(b){i->door_sector[3]=b;i->saved[3]=*b;i->door_box[3]=(int16_t)door_nav_box(w,b,q->x,q->z);}}}
 }
 for(uint32_t j=0;j<w->nitems;j++)if(is_door(w->items[j].object))door_open(w,&w->items[j],0);
 if(w->tutorial.enabled)for(uint32_t j=0;j<w->nitems;j++)if(w->items[j].object==39&&(w->script_level!=2||w->items[j].active))tr4g_guide_start(w,&w->items[j]);
 tr4g_ropes_start(w);
}
/* Level load arrival marker, root 45be15. Exit setup byte is one-based. */
void tr4g_level_arrival(const Tr4GWorld *w,Tr4GPlayer *p,unsigned index){
 if(!index||index>w->nai_markers)return;const Tr4GAiMarker *m=&w->ai_markers[index-1];
 if(m->room<0||(uint32_t)m->room>=w->nr)return;p->x=m->x;p->y=m->y;p->z=m->z;p->yaw=m->yaw;p->room=m->room;
}
static int switch_ready(Tr4GItem *i,int timer){
 if(i->status!=2)return i->status!=0&&(i->flags&0x100)!=0;
 int timed_state=i->object==319?1:0; /* SwitchTrigger 461b41 tests the reverse state for slot 0x13f. */
 if(i->pose.state==timed_state&&timer>0){i->timer=timer==1?1:timer*30;i->status=1;}
 else {i->active=0;i->status=0;if(i->aux[0]||i->one_shot)i->flags|=0x100;}
 return 1;
}
/* KeyTrigger 458710: animation effects can gate camera-only activation. */
int tr4g_key_trigger(Tr4GPlayer *p,Tr4GItem *item){
 if(!((item->status==1&&p->gun_status!=1)||(p->key_trigger&&p->gun_status==1)))return -1;
 int result=p->key_trigger;if(!result)item->status=2;p->key_trigger=0;return result;
}
static void trigger_source(Tr4GWorld *w,Tr4GPlayer *p,unsigned index,int heavy,int heavy_flags){
 if(!index||index>=w->nfloor)return;unsigned at=index;uint16_t h=0;
 for(unsigned n=0;n<32&&at<w->nfloor;n++){
  h=word(w,at++);int t=h&31;if(t==4)break;
  if(t==20&&!(h&0x20))return; /* 44ac5b: closed trigger-triggerer gate */
  if(t==1||floor_shape(t)||ceiling_shape(t))at++;
  if(h&0x8000)return;
 }
 if((h&31)!=4||at>=w->nfloor)return;
 int type=(h>>8)&63;unsigned setup=word(w,at++);int timer=(int8_t)setup;
 if(w->camera_script.type!=5)tr4g_camera_refresh(&w->camera_script,w->sinks,w->nsinks,w->floor+at,w->nfloor-at,NULL,w->nitems);
 int switch_off=0,key_gate=0;
 if(heavy){
  if(type!=5&&type!=10&&type!=11)return;
  if(type==10){if(!heavy_flags)return;if(heavy_flags<0)setup=(unsigned)((setup|0x3e00)+heavy_flags);else if((int)(setup&0x3e00)!=heavy_flags)return;}
 }
 else if(type==1||type==6){Tr4GQuery q=tr4g_query(w,p->room,p->x,p->y,p->z);if(p->y!=q.floor)return;}
 else if(type==2){unsigned id=word(w,at++)&1023;if(id>=w->nitems)return;Tr4GItem *i=&w->items[id];if(setup&0x100)i->aux[0]=1;if(!switch_ready(i,timer))return;switch_off=i->pose.state==1;}
 else if(type==4){unsigned id=word(w,at++)&1023;if(id>=w->nitems||!w->items[id].hidden)return;}
 else if(type==3){unsigned id=word(w,at++)&1023;if(id>=w->nitems)return;key_gate=tr4g_key_trigger(p,&w->items[id]);if(key_gate<0)return;}
 else if(type!=0&&type!=9)return;
 int flip=-1,effect=-1,flip_action=0,camera_item=-1;
 for(unsigned n=0;n<256&&at<w->nfloor;n++){
  unsigned action=word(w,at++),kind=(action>>10)&15,id=action&1023;
  if(kind==0&&id<w->nitems&&key_gate<2){Tr4GItem *i=&w->items[id];
   if(!((type==2&&(i->flags&0x40))||((type==6||type==9||type==11)&&(i->flags&0x80))||(type!=2&&type!=6&&type!=9&&type!=11&&(i->flags&0x100)))){
    i->timer=timer==1?1:timer*30;
    if(type==2||type==10){if(heavy_flags>=0||((i->flags^setup)&0x3e00)==0x3e00){i->flags^=setup&0x3e00;if(setup&0x100)i->flags|=0x40;}}
    else if(type==6||type==9||type==11){i->flags&=0x81ff;if(setup&0x100)i->flags|=0x80;}
    else i->flags|=setup&0x3e00;
    if((i->flags&0x3e00)==0x3e00){
     if(is_pickup(i->object)&&!i->active&&!i->removed)i->hidden=0;
     i->flags|=0x20;if(setup&0x100)i->flags|=0x100;i->active=1;i->status=1;i->hidden=0;if(i->object==73)tr4g_ground_creature_start(w,i);else if(((i->object==106||i->object==91)&&w->script_level==3)||((i->object==91||i->object==47)&&w->script_level==4)||((i->object==41||i->object==43||i->object==90||i->object==91)&&w->script_level==36)||((i->object==102||i->object==90)&&w->script_level==37)||(i->object==45&&w->script_level==38)){i->hidden=0;tr4g_ground_creature_start(w,i);}else if(i->object==39&&w->script_level==2)tr4g_guide_start(w,i);
    }
   }
  }else if(kind==2&&id<w->nsinks)p->current=(int16_t)(id+1);
  else if(kind==3&&id<32){int *flags=&w->flip_flags[id];if(!(*flags&0x100)){if(type==2)*flags^=setup&0x3e00;else *flags|=setup&0x3e00;int enabled=(*flags&0x3e00)==0x3e00;if(enabled&&(setup&0x100))*flags|=0x100;if(enabled!=w->flipped[id])flip=(int)id;}}
  else if((kind==4||kind==5)&&id<32){flip_action=1;if((w->flip_flags[id]&0x3e00)==0x3e00&&w->flipped[id]!=(kind==4))flip=(int)id;}
  else if(kind==7||kind==8||kind==10)tr4g_progress_action(w,(int)kind,id,setup);
  else if(kind==9){effect=(int)id;w->tutorial.effect_timer=timer;}
  else if(kind==1){if(at>=w->nfloor)break;action=word(w,at++);tr4g_camera_trigger(&w->camera_script,w->sinks,w->nsinks,(int)id,action,type,timer,switch_off,heavy,key_gate);}
  else if(kind==6&&id<w->nitems)camera_item=(int)id;
  else if(kind==13&&w->script_level==2&&(id==7||id==8)&&!(w->cut&&w->cut->phase)&&!(w->cut_played&(1u<<id))){
   /* 44b4ac / 44b56e: Von Croy's heavy trigger marks a loss; Lara's
      trigger selects the result. Both mark bit 8 before playback. */
   if(id==8)w->cut_played|=1u<<8;
   else {int clip=(w->cut_played&(1u<<8))?8:7;w->cut_played|=1u<<8;tr4g_cut_request(w,clip);}
  }
  else if(kind==13&&((id==14&&w->script_level==4)||(id==23&&w->script_level==37)||(id==27&&w->script_level==38&&p->room==55))&&!(w->cut_played&(1u<<id)))tr4g_cut_request(w,(int)id);
  else if(kind==12){
   /* 44b1e1: the parameter word carries the end-of-trigger flag. */
   if(at>=w->nfloor)break;
   action=word(w,at++);
   tr4g_fly_trigger(w,p,id,action,type,key_gate);
  }
  if(action&0x8000)break;
 }
 if(camera_item>=0&&(w->camera_script.type==1||w->camera_script.type==5))w->camera_script.item=camera_item;
 if(flip>=0)tr4g_flip(w,flip);
 if(effect>=0&&(flip!=0||!flip_action))w->tutorial.pending_effect=effect;
}
/* Secret awards 44b427, finish 44b3f7, music masks 44c790. */
void tr4g_progress_action(Tr4GWorld *w,int kind,unsigned id,unsigned setup){
 Tr4GTutorial *t=&w->tutorial;
 if(kind==7){w->next_level=(uint8_t)id;w->next_level_timer=(uint8_t)setup;}
 else if(kind==10){uint8_t bit=(uint8_t)(1u<<(id&31));if(!(w->secret_bits&bit)){w->secret_bits|=bit;w->secrets++;t->play_track=5;t->play_loop=0;}}
 else if(kind==8&&id<128){
  if((id>=105&&id<=111)||id==102||id==97){if(t->ambient_track!=(int)id){t->ambient_track=(int)id;if(t->play_loop){t->play_track=(int)id;t->play_loop=1;}}}
  else {unsigned mask=(setup>>8)&63;if((t->music_flags[id]&mask)!=mask){t->music_flags[id]|=(uint8_t)mask;t->play_track=(int)id;t->play_loop=0;}}
 }
}
void tr4g_trigger(Tr4GWorld *w,Tr4GPlayer *p,unsigned index){trigger_source(w,p,index,0,0);}
void tr4g_heavy_trigger(Tr4GWorld *w,Tr4GPlayer *p,unsigned index,int flags){trigger_source(w,p,index,1,flags);}
/* Flip effects 30 / 45, root 437850 / 437880. */
void tr4g_tutorial_effect(Tr4GWorld *w){
 Tr4GTutorial *t=&w->tutorial;
 if(t->pending_effect==30){t->progress=(uint8_t)t->effect_timer;if((int8_t)t->progress>(int8_t)t->furthest)t->furthest=t->progress;t->pending_effect=-1;}
 else if(t->pending_effect==45){t->speech_progress=t->progress=(uint8_t)t->effect_timer;t->pending_effect=-1;}
}
void tr4g_item_control(const Tr4GWorld *w,Tr4GItem *i){
 if(!i->active)return;
 /* Controller 4564e0. All placed slots 423 through 425 share this callback. */
 if(i->object>=423&&i->object<=425){
  if(tr4g_trigger_active(i)){
   i->status=1;
   i->hidden=0;
   if(i->trigger==668)tr4g_sound_emit(w,344,&i->pose,0);
   else if(i->trigger==777)tr4g_sound_emit(w,79,&i->pose,0);
  }else if(i->trigger==2||i->trigger==668){
   i->status=3;
   i->hidden=1;
  }
  return;
 }
 /* 45e6df and 45e6fb register the scenery controller 456050. */
 int scenery=(i->object>=427&&i->object<=449)||(i->object>=451&&i->object<=457);
 if(scenery||(i->object>=260&&i->object<=283)){
  if(tr4g_trigger_active(i)){
   i->status=1;i->hidden=0;tr4g_item_animate(w,i);
   if(i->trigger==666){
    scenery_joint_sound(w,&i->pose);
    if(i->pose.frame==w->animations[i->pose.animation].end)i->flags&=~0x3e00;
   }
  }
  else if(i->trigger==2){i->status=3;i->hidden=1;}
  return;
 }
 if(i->object==306||i->object==315||i->object==318||i->object==321){i->flags|=0x3e00;if(!tr4g_trigger_active(i)&&!(i->flags&0x100)){i->pose.goal=1;i->timer=0;}tr4g_item_animate(w,i);}
 else if(is_door(i->object)&&i->trigger==1){ /* 44e044: pulley-driven lift door. */
  int32_t base=(int32_t)((uint16_t)i->aux[2]|((uint32_t)(uint16_t)i->aux[3]<<16));
  if(i->aux[0]){i->pose.y-=12;i->aux[0]--;int limit=base+frame_bound(w,&i->pose,2)-256;if(i->pose.y<limit){i->pose.y=limit;i->aux[0]=0;}if(!i->open)door_open(w,i,1);}
  else {if(i->pose.y<base)i->pose.y+=4;if(i->pose.y>=base){i->pose.y=base;if(i->open)door_open(w,i,0);}}
 }
 else if(is_door(i->object)){
  if(tr4g_trigger_active(i)){if(i->pose.state==0)i->pose.goal=1;else if(!i->open)door_open(w,i,1);}
  else {if(i->pose.state==1)i->pose.goal=0;else if(i->open)door_open(w,i,0);}
  tr4g_item_animate(w,i);
 }
}
static int target_angle(const Tr4GWorld *w,int x,int z){
 if(!x&&!z)return 0;int octant=0;if(x<0){octant=4;x=-x;}if(z<0){octant+=2;z=-z;}if(z>x){int t=x;x=z;z=t;octant++;}
 while(z>32767){z>>=1;x>>=1;}int angle=w->angle_base[octant]+w->atan_table[(z<<11)/x];return (uint16_t)-abs(angle);
}
/* MoveLaraPosition 4483e0, horizontal placement offset in item space. */
static int move_to_item_height(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *item,int offset,int target_y,int target_pitch){
 int x=item->x+mul_shift(tr4g_sin(w,item->yaw),offset,14);
 int z=item->z+mul_shift(tr4g_cos(w,item->yaw),offset,14);
 int dx=x-p->x,dy=target_y-p->y,dz=z-p->z;
 int distance=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz);
 if(distance<=12){p->x=x;p->y=target_y;p->z=z;}
 else{p->x+=dx*12/distance;p->y+=dy*12/distance;p->z+=dz*12/distance;}
 p->yaw=(int16_t)(p->yaw+clamp((int16_t)(item->yaw-p->yaw),-364,364));
 p->pitch=(int16_t)(p->pitch+clamp((int16_t)(target_pitch-p->pitch),-364,364));
 p->roll=(int16_t)(p->roll+clamp((int16_t)(item->roll-p->roll),-364,364));
 if(!p->moving){
  int quad=(((target_angle(w,p->x-x,p->z-z)+8192)>>14)-((uint16_t)(item->yaw+8192)>>14))&3;
  const int animations[]={65,1,67,40};set_animation(w,p,animations[quad]);p->moving=1;p->gun_status=1;
 }
 return p->x==x&&p->y==target_y&&p->z==z&&p->yaw==item->yaw&&p->pitch==target_pitch&&p->roll==item->roll;
}
static int move_to_item(const Tr4GWorld *w,Tr4GPlayer *p,const Tr4GPlayer *item,int offset){
 return move_to_item_height(w,p,item,offset,p->y,p->pitch);
}
#include "tr4_movable_block.h"
static int keyhole_ready(const Tr4GPlayer *p,int id,unsigned input){
 return (p->moving&&p->interaction==id)||(((input&TR_ACTION)||p->chosen_item!=-1)&&!p->gun_status&&p->state==2&&p->animation==103);
}
/* KeyHoleCollision 458090 uses fixed bounds and a 362-unit offset. */
static void keyhole(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 if(!keyhole_ready(p,id,input))return;
 const Tr4GPlayer *s=&i->pose;int dx=p->x-s->x,dz=p->z-s->z,sn=tr4g_sin(w,s->yaw),cs=tr4g_cos(w,s->yaw);
 int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
 if(abs(x)>256||z<0||z>412||p->y!=s->y||abs((int16_t)(p->pitch-s->pitch))>1820||abs((int16_t)(p->yaw-s->yaw))>5460||abs((int16_t)(p->roll-s->roll))>1820){
  if(p->moving&&p->interaction==id){p->moving=0;p->gun_status=0;}
  return;
 }
 int key=i->object-284+203;
 if(!p->moving){
  if(i->status)return;
  if(p->chosen_item==-1){if(w->inventory[key])p->requested_item=(int16_t)key;return;}
  if(p->chosen_item!=key)return;
 }
 if(move_to_item_height(w,p,s,362,s->y,s->pitch)){
  /* RemoveInventoryItem 43f0c0 clears keys through 213. Key 214 is reusable. */
  if(key<214)w->inventory[key]=0;
  int goal=p->goal;set_animation(w,p,131);p->state=42;p->goal=(int16_t)goal;
  p->moving=0;p->gun_status=1;i->status=1;
 }else p->interaction=id;
 p->chosen_item=-1;
}
/* PuzzleHoleCollision 4582a0: ordinary, custom-animation and cutscene use. */
static void puzzle_hole(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 int movie=i->trigger>1024;
 if(i->trigger>0&&i->trigger!=999&&!movie)return;
 int animation=i->trigger<0?-i->trigger:134;
 if((unsigned)animation>=w->na)return;
 int ready=((input&TR_ACTION)||p->chosen_item!=-1)&&!p->gun_status&&p->state==2&&p->animation==103;
 if(ready||(p->moving&&p->interaction==id)){
  int yaw=movie?p->yaw:i->pose.yaw;
  int dx=p->x-i->pose.x,dy=p->y-i->pose.y,dz=p->z-i->pose.z,sn=tr4g_sin(w,yaw),cs=tr4g_cos(w,yaw);
  int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
  int minz=frame_bound(w,&i->pose,4);
  int margin=movie?1280:256;
  int valid=x>=(int16_t)(frame_bound(w,&i->pose,0)-margin)&&x<=(int16_t)(frame_bound(w,&i->pose,1)+margin)&&dy>=-256&&dy<=256&&z>=(int16_t)(minz-margin)&&z<=(int16_t)(frame_bound(w,&i->pose,5)+margin)&&abs((int16_t)(p->pitch-i->pose.pitch))<=1820&&abs((int16_t)(p->yaw-yaw))<=5460&&abs((int16_t)(p->roll-i->pose.roll))<=1820;
  if(!valid){if(p->moving&&p->interaction==id){p->moving=0;p->gun_status=0;}return;}
  int object=i->object-260+175;
  if(!p->moving){if(p->chosen_item==-1){if(w->inventory[object])p->requested_item=(int16_t)object;return;}if(p->chosen_item!=object)return;}
  if(movie&&!tr4g_cut_request(w,i->trigger-1024))return;
  if(movie||move_to_item_height(w,p,&i->pose,minz-100,i->pose.y,i->pose.pitch)){
   int goal=p->goal;
   w->inventory[object]=(uint8_t)(w->inventory[object]-1);
   if(!movie)set_animation(w,p,animation);
   p->goal=(int16_t)goal;p->moving=0;p->gun_status=1;
   if(movie){p->frame=w->animations[p->animation].base;tr4g_puzzle_convert(w,i);}
   else if(i->trigger<0){p->state=89;if(animation!=423)tr4g_puzzle_convert(w,i);}
   else{p->state=43;i->aux[0]=1;}
   i->flags|=0x20;
  }
  p->interaction=id;p->chosen_item=-1;
 }else if(p->interaction==id&&p->state==43&&p->frame==w->animations[134].base+80&&i->aux[0]){tr4g_puzzle_convert(w,i);i->aux[0]=0;}
 else if(p->interaction==id&&p->state==89&&p->animation==423&&p->frame==w->animations[423].base+180)tr4g_puzzle_convert(w,i);
}
static void collect_pickup(Tr4GWorld *w,Tr4GItem *item,int underwater){
 tr4g_inventory_add(w,item->object);
 if(!underwater&&(item->trigger&0x100)){
  for(uint32_t j=0;j<w->nitems;j++)if(w->items[j].object==item->object){
   w->items[j].removed=w->items[j].hidden=1;w->items[j].status=3;w->items[j].active=0;
  }
 }
 item->hidden=1;item->status=3;
 if(item->trigger&0xc0){item->flags|=0x20;item->aux[3]=1;}
 else{item->removed=1;item->active=0;}
}
/* PickupCollision 457b1b: reach into the wall opening, animation 325. */
static void wall_pickup(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *item,int id,unsigned input){
 int ready=(input&TR_ACTION)&&((p->state==2&&p->animation==103&&!p->gun_status)||
   (p->state==71&&p->animation==222&&!p->gun_status)||(p->state==80&&p->animation==263));
 if(ready||(p->moving&&p->interaction==id)){
  const Tr4GPlayer *target=&item->pose;
  int dx=p->x-target->x,dz=p->z-target->z,dy=p->y-target->y;
  int sn=tr4g_sin(w,target->yaw),cs=tr4g_cos(w,target->yaw);
  int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14;
  int z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
  if(p->ducked||abs(x)>256||abs(dy)>100||z< -800||z> -256||abs(p->pitch)>1820||abs((int16_t)(p->yaw-target->yaw))>5460||p->roll){
   if(p->moving&&p->interaction==id){p->gun_status=0;p->moving=0;}return;
  }
  p->interaction=id;
  if(move_to_item_height(w,p,target,-690,target->y,0)){
   int goal=p->goal;set_animation(w,p,325);p->state=98;p->goal=(int16_t)goal;p->moving=0;p->gun_status=1;
  }
 }
}
static void underwater_pickup(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 int sn=tr4g_sin(w,p->yaw),cs=tr4g_cos(w,p->yaw),sp=tr4g_sin(w,-4550),cp=tr4g_cos(w,-4550);
 int m[9]={cs,mul_shift(sn,sp,14),mul_shift(sn,cp,14),0,cp,-sp,-sn,mul_shift(cs,sp,14),mul_shift(cs,cp,14)};
 int dx=p->x-i->pose.x,dy=p->y-i->pose.y,dz=p->z-i->pose.z;
 int x=(dx*m[0]+dy*m[3]+dz*m[6])>>14,y=(dx*m[1]+dy*m[4]+dz*m[7])>>14,z=(dx*m[2]+dy*m[5]+dz*m[8])>>14;
 int ready=(input&TR_ACTION)&&p->state==13&&!p->gun_status;
 if(ready||(p->moving&&p->interaction==id)){
  if(abs(x)>512||abs(y)>512||abs(z)>512||abs((int16_t)(p->pitch+4550))>8190||abs(p->roll)>8190){if(p->moving&&p->interaction==id){p->moving=0;p->gun_status=0;}return;}
  int tx=i->pose.x+((-200*m[1]-350*m[2])>>14),ty=i->pose.y+((-200*m[4]-350*m[5])>>14),tz=i->pose.z+((-200*m[7]-350*m[8])>>14);
  dx=tx-p->x;dy=ty-p->y;dz=tz-p->z;int d=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz);
  if(d<=12){p->x=tx;p->y=ty;p->z=tz;}else{p->x+=dx*12/d;p->y+=dy*12/d;p->z+=dz*12/d;}
  p->pitch=(int16_t)(p->pitch+clamp((int16_t)(-4550-p->pitch),-364,364));p->roll=(int16_t)(p->roll+clamp(-p->roll,-364,364));p->moving=1;p->interaction=id;
  if(p->x==tx&&p->y==ty&&p->z==tz&&p->pitch==-4550&&!p->roll){set_animation(w,p,130);p->goal=13;p->moving=0;p->gun_status=1;}
 }else if(p->interaction==id&&p->state==39&&p->frame==w->animations[130].base+18)collect_pickup(w,i,1);
}
/* GetPickupBounds 457f30: the support's bounds change pedestal reach. */
static int pickup_support(const Tr4GWorld *w,const Tr4GItem *item,int out[6]){
 const Tr4GPlayer *p=&item->pose;const int16_t *b=collision_frame(w,p);if(!b)return 0;
 if(p->room<0||(unsigned)p->room>=w->nr)return 0;
 int variant=w->rooms[p->room].variant;
 for(uint32_t j=0;j<w->nstatic;j++){const Tr4GStatic *s=&w->statics[j];if(s->room!=variant||s->x!=p->x||s->z!=p->z)continue;
  const int32_t *a=s->bounds;if(b[0]>a[1]||b[1]<a[0]||b[4]>a[5]||b[5]<a[4]||(!a[0]&&!a[1]))continue;for(int k=0;k<6;k++)out[k]=a[k];return 1;}
 for(uint32_t j=w->nitems;j>0;j--){const Tr4GItem *i=&w->items[j-1];if(i==item||is_pickup(i->object)||i->pose.room!=p->room||i->pose.x!=p->x||i->pose.z!=p->z||i->pose.y<p->y)continue;const int16_t *a=collision_frame(w,&i->pose);if(!a)return 0;for(int k=0;k<6;k++)out[k]=a[k];return 1;}
 return 0;
}
static void pedestal_pickup(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 int ready=(input&TR_ACTION)&&((p->state==2&&p->animation==103&&!p->gun_status)||(p->state==71&&p->animation==222&&!p->gun_status)||(p->state==80&&p->animation==263));
 if(ready||(p->moving&&p->interaction==id)){
  int support[6];Tr4GPickupAlign *a=&w->pickup_align;if(pickup_support(w,i,support)){a->bounds[0]=(int16_t)support[0];a->bounds[1]=(int16_t)support[1];a->bounds[5]=(int16_t)(support[5]+320);a->target[2]=-200-support[5];}
  a->bounds[3]=(int16_t)(p->y-i->pose.y+100);int sn=tr4g_sin(w,p->yaw),cs=tr4g_cos(w,p->yaw),dx=p->x-i->pose.x,dz=p->z-i->pose.z,x=(dx*cs-dz*sn)>>14,z=(dx*sn+dz*cs)>>14,y=p->y-i->pose.y;
  int valid=x>=a->bounds[0]&&x<=a->bounds[1]&&y>=a->bounds[2]&&y<=a->bounds[3]&&z>=a->bounds[4]&&z<=a->bounds[5]&&p->pitch>=a->bounds[6]&&p->pitch<=a->bounds[7]&&!p->roll;
  if(!valid){if(p->moving&&p->interaction==id){p->moving=0;p->gun_status=0;}return;}
  a->target[1]=y;Tr4GPlayer target=i->pose;target.yaw=p->yaw;p->interaction=id;int reached=move_to_item(w,p,&target,a->target[2]);
  if(reached){int goal=p->goal;set_animation(w,p,(i->trigger&63)==3?424:425);p->goal=(int16_t)goal;p->state=39;p->moving=0;p->gun_status=1;}
 }
}
#include "tr4_lift_switch.h"
#include "tr4_pulley.h"
/* Wall switch, root 461d60; bounds are taken from the original object frame. */
static void wall_switch(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 int ready=(input&TR_ACTION)&&p->state==2&&p->animation==103&&!p->gun_status&&!i->status&&!(i->flags&0x100)&&i->trigger>=0;
 if(!ready&&!(p->moving&&p->interaction==id))return;
 if(i->trigger==3&&i->pose.state==1)return;
 const Tr4GPlayer *target=&i->pose;int dx=p->x-target->x,dz=p->z-target->z,sn=tr4g_sin(w,target->yaw),cs=tr4g_cos(w,target->yaw);
 int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14;
 int margin=i->trigger?512:200,minz=frame_bound(w,target,4);
 int valid=x>=frame_bound(w,target,0)-256&&x<=frame_bound(w,target,1)+256&&p->y==target->y&&z>=minz-margin&&z<=frame_bound(w,target,5)+margin&&abs((int16_t)(p->pitch-target->pitch))<=1820&&abs((int16_t)(p->yaw-target->yaw))<=5460&&abs((int16_t)(p->roll-target->roll))<=1820;
 if(!valid){if(p->moving&&p->interaction==id){p->moving=0;p->gun_status=0;}return;}
 int offset=minz-(i->trigger==3?256:i->trigger?128:64);
 int reached=move_to_item(w,p,target,offset);p->pitch=(int16_t)(p->pitch+clamp((int16_t)(target->pitch-p->pitch),-364,364));
 reached=reached&&p->pitch==target->pitch;
 if(!reached){p->interaction=id;return;}
 int goal=p->goal,on=i->pose.state!=1,animation=i->trigger?(i->trigger==3&&on?413:325):(on?64:63);
 set_animation(w,p,animation);p->goal=(int16_t)goal;p->moving=0;p->gun_status=1;i->pose.goal=(int16_t)on;i->active=1;i->status=1;i->flags|=0x20;tr4g_item_animate(w,i);
}
/* Two-sided underwater switch 462100; original bounds 4afe84/4afe9c. */
static void underwater_switch(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *i,int id,unsigned input){
 int ready=(input&TR_ACTION)&&p->water_status==1&&p->state==13&&p->animation==108&&!p->gun_status&&!i->pose.state;
 if(!ready&&!(p->moving&&p->interaction==id))return;
 int sn=tr4g_sin(w,i->pose.yaw),cs=tr4g_cos(w,i->pose.yaw),dx=p->x-i->pose.x,dz=p->z-i->pose.z;
 int x=(int32_t)((uint32_t)dx*cs-(uint32_t)dz*sn)>>14,z=(int32_t)((uint32_t)dx*sn+(uint32_t)dz*cs)>>14,y=p->y-i->pose.y;
 int common=x>=-256&&x<=256&&y>=-1280&&y<=-512&&abs(p->pitch)<=14560&&abs(p->roll)<=14560;
 int reverse=0;if(!(common&&z>=-512&&z<=0&&abs((int16_t)(p->yaw-i->pose.yaw))<=14560)){
  if(!(common&&z>=0&&z<=512&&abs((int16_t)(p->yaw+32768-i->pose.yaw))<=14560))return;reverse=1;p->yaw=(int16_t)(p->yaw+32768);
 }
 int offset=reverse?416:-416,tx=i->pose.x+mul_shift(sn,offset,14),ty=i->pose.y-736,tz=i->pose.z+mul_shift(cs,offset,14);dx=tx-p->x;int dy=ty-p->y;dz=tz-p->z;int distance=(int)sqrt((double)dx*dx+(double)dy*dy+(double)dz*dz);
 if(distance<=12){p->x=tx;p->y=ty;p->z=tz;}else{p->x+=dx*12/distance;p->y+=dy*12/distance;p->z+=dz*12/distance;}
 p->moving=1;p->pitch=(int16_t)(p->pitch+clamp(-p->pitch,-364,364));p->roll=(int16_t)(p->roll+clamp(-p->roll,-364,364));p->yaw=(int16_t)(p->yaw+clamp((int16_t)(i->pose.yaw-p->yaw),-364,364));
 int reached=p->x==tx&&p->y==ty&&p->z==tz&&!p->pitch&&!p->roll&&p->yaw==i->pose.yaw;if(reverse)p->yaw=(int16_t)(p->yaw+32768);
 if(!reached){p->interaction=id;return;}
 int goal=p->goal;set_animation(w,p,415);p->state=40;p->goal=(int16_t)goal;p->fall=0;p->moving=0;p->gun_status=1;i->pose.goal=1;i->status=1;i->active=1;i->flags|=0x20;
 int angle=i->pose.yaw+16380;w->camera_script.forced_position[0]=i->pose.x-mul_shift(tr4g_sin(w,angle),4096,16);w->camera_script.forced_position[1]=i->pose.y-1024;w->camera_script.forced_position[2]=i->pose.z-mul_shift(tr4g_cos(w,angle),4096,16);w->camera_script.forced_position[3]=i->pose.room;
}
static int interaction_nearby(const Tr4GWorld *w,const Tr4GPlayer *lara,const Tr4GPlayer *item){
 if(lara->room<0||(unsigned)lara->room>=w->nr||abs(lara->x-item->x)>=3072||abs(lara->y-item->y)>=3072||abs(lara->z-item->z)>=3072)return 0;
 if(lara->room==item->room)return 1;
 const Tr4GRoom *room=&w->rooms[lara->room];
 for(unsigned j=0;j<room->nneighbors;j++)if(room->neighbors[j]==item->room)return 1;
 return 0;
}
/* 4570f0 requests item 179 and dispatches the stand's own heavy-trigger
   mask when Lara reaches frame 45 of animation 424. */
static void horus_stand(Tr4GWorld *w,Tr4GPlayer *p,Tr4GItem *stand,unsigned input){
 if((input&TR_ACTION)&&p->state==2&&p->animation==103&&!p->gravity&&!p->gun_status&&!stand->trigger&&!stand->aux[0]&&!stand->aux[1]){
  int dx=p->x-stand->pose.x,dz=p->z-stand->pose.z,dy=p->y-stand->pose.y;
  int sn=tr4g_sin(w,p->yaw),cs=tr4g_cos(w,p->yaw),x=(dx*cs-dz*sn)>>14,z=(dx*sn+dz*cs)>>14;
  int front=frame_bound(w,&stand->pose,4);
  if(x>=frame_bound(w,&stand->pose,0)&&x<=frame_bound(w,&stand->pose,1)&&dy>=-64&&dy<=0&&z>=front-200&&z<=front+200&&abs(p->pitch)<=1820&&abs(p->roll)<=1820&&w->inventory[179]){
   p->requested_item=179;stand->aux[1]=1;
  }
 }else if(stand->aux[1]&&p->chosen_item==179){
  p->animation=424;p->frame=w->animations[424].base;p->state=89;
 }else if(p->animation==424&&p->frame==w->animations[424].base+45){
  const Tr4GPlayer *s=&stand->pose;
  tr4g_heavy_trigger(w,p,floor_record_at(w,s->room,s->x,s->y,s->z),stand->flags&0x3e00);
  stand->aux[0]=1;w->inventory[179]=(uint8_t)(w->inventory[179]-1);
 }else stand->aux[1]=0;
}
#include "../combat/tr4_torch.h"
void tr4g_interact(Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 /* The room list prepends each placement. At Karnak the key and puzzle
    piece share a pedestal, so this order determines which Lara picks up. */
 for(uint32_t pos=w->nitems;pos>0;pos--){
  uint32_t j=pos-1;
  if(w->script_level==36&&w->items[j].object==144){if(interaction_nearby(w,p,&w->items[j].pose))torch_flame_contact(w,p,&w->items[j],(int)j,input);continue;}
  if(w->items[j].object==148&&(w->script_level==37||w->script_level==38)){
   Tr4GItem *pole=&w->items[j];if(!interaction_nearby(w,p,&pole->pose))continue;
   int aligning=p->moving&&p->interaction==(int)j;
   if(((input&TR_ACTION)&&!p->gun_status&&p->state==2&&p->animation==103)||aligning){
    Tr4GPlayer target=pole->pose;target.yaw=p->yaw;
    int dx=p->x-target.x,dz=p->z-target.z,sn=tr4g_sin(w,p->yaw),cs=tr4g_cos(w,p->yaw);
    if(abs((dx*cs-dz*sn)>>14)<=256&&abs((dx*sn+dz*cs)>>14)<=512&&p->y==target.y&&abs(p->pitch)<=1820&&abs(p->roll)<=1820){
     if(move_to_item(w,p,&target,-208)){p->animation=326;p->frame=w->animations[326].base;p->state=99;p->gun_status=1;p->moving=0;}else p->interaction=(int)j;
    }else if(aligning){p->moving=0;p->gun_status=0;}
   }else if((input&TR_ACTION)&&!p->gun_status&&p->gravity&&p->fall>0&&(p->state==11||p->state==28)&&
            tr4g_object_bounds(w,&pole->pose,p,100)&&tr4g_object_touch(w,pole,p)){
    /* Aerial reach and upward jump use different vertical alignment offsets at 45629a. */
    p->x=pole->pose.x;p->z=pole->pose.z;p->y+=p->state==11?10:66;
    p->animation=p->state==11?331:337;p->frame=w->animations[p->animation].base;
    p->gravity=p->fall=0;p->state=99;p->gun_status=1;
   }
   continue;
  }
  if(w->items[j].object==348&&!w->items[j].hidden){
   if(interaction_nearby(w,p,&w->items[j].pose))horus_stand(w,p,&w->items[j],input);
   continue;
  }
  if(w->items[j].object>=284&&w->items[j].object<=295&&!w->items[j].hidden){if(interaction_nearby(w,p,&w->items[j].pose))keyhole(w,p,&w->items[j],(int)j,input);continue;}
  if(w->items[j].object>=260&&w->items[j].object<=271&&!w->items[j].hidden){if(interaction_nearby(w,p,&w->items[j].pose))puzzle_hole(w,p,&w->items[j],(int)j,input);continue;}
  if(w->items[j].object==118&&w->script_level==2&&!(w->items[j].flags&0x8000)){tr4g_crumble_contact(w,&w->items[j],p);continue;}
  if(w->items[j].object==306&&!w->items[j].hidden){wall_switch(w,p,&w->items[j],(int)j,input);continue;}
  if(w->items[j].object==315&&!w->items[j].hidden){underwater_switch(w,p,&w->items[j],(int)j,input);continue;}
  if(w->items[j].object==317&&!w->items[j].hidden){if(interaction_nearby(w,p,&w->items[j].pose))lift_switch_contact(w,p,&w->items[j],(int)j,input);continue;}
  if(w->items[j].object==321&&!w->items[j].hidden){if(interaction_nearby(w,p,&w->items[j].pose))pulley_contact(w,p,&w->items[j],(int)j,input);continue;}
  Tr4GItem *i=&w->items[j];if(i->hidden||(!is_pickup(i->object)&&i->object!=318))continue;
  if(is_pickup(i->object)&&!interaction_nearby(w,p,&i->pose))continue;
  Tr4GPlayer target=i->pose;int pickup=is_pickup(i->object);if(pickup)target.yaw=p->yaw;
  if(p->water_status==1){if(pickup)underwater_pickup(w,p,i,(int)j,input);continue;}
  if(p->water_status!=0&&p->water_status!=4)continue;
  /* 457d4a compares absolute frames across the entire pickup table. Some
     levels reuse frame ranges between standing and pedestal animations. */
  if(pickup&&!p->moving&&p->interaction==(int)j&&(p->state==39||p->state==98)){
   static const int marks[][2]={{135,15},{291,22},{291,20},{425,29},{424,45},{325,42},{419,123}};
   for(unsigned k=0;k<sizeof marks/sizeof marks[0];k++){
    int anim=marks[k][0];if((unsigned)anim>=w->na||(anim==419&&p->animation!=419))continue;
    if(p->frame==w->animations[anim].base+marks[k][1]){if(i->object==247)torch_collect(w,p,i,(int)j);else collect_pickup(w,i,0);break;}
   }
   continue;
  }
  if(pickup&&(i->trigger&63)==1){wall_pickup(w,p,i,(int)j,input);continue;}
  if(pickup&&((i->trigger&63)==3||(i->trigger&63)==4)){pedestal_pickup(w,p,i,(int)j,input);continue;}
  int dx=p->x-target.x,dz=p->z-target.z;if(abs(dx)>1024||abs(dz)>1024||abs(p->y-target.y)>200)continue;
  int x=(dx*tr4g_cos(w,target.yaw)-dz*tr4g_sin(w,target.yaw))>>14,z=(dx*tr4g_sin(w,target.yaw)+dz*tr4g_cos(w,target.yaw))>>14;
  int ready=(input&TR_ACTION)&&((p->state==2&&p->animation==103&&!p->gun_status)||(pickup&&((p->state==71&&p->animation==222&&!p->gun_status)||(p->state==80&&p->animation==263))));
  if(ready||(p->moving&&p->interaction==(int)j)){
   int reverse=!pickup&&i->pose.state==1;int angle=(int16_t)(p->yaw-target.yaw-(reverse?32768:0));
   int valid=abs(x)<=256&&(pickup?abs(z)<=256:(p->y==target.y&&abs(angle)<=5460&&(reverse?z>=512&&z<=768:z>=-768&&z<=-512)));
   if(!valid){if(p->interaction==(int)j){p->moving=0;p->gun_status=0;}continue;}
   p->interaction=(int)j;
   if(pickup&&p->state==80){p->goal=71;continue;}
   if(pickup&&p->state==71){p->x=target.x+mul_shift(tr4g_sin(w,target.yaw),-100,14);p->z=target.z+mul_shift(tr4g_cos(w,target.yaw),-100,14);int goal=p->goal;set_animation(w,p,291);p->goal=(int16_t)goal;p->gun_status=1;p->moving=0;continue;}
   if(reverse)p->yaw=(int16_t)(p->yaw+32768);
   int reached=move_to_item(w,p,&target,pickup?-100:reverse?550:-550);
   if(reverse)p->yaw=(int16_t)(p->yaw+32768);
   if(reached){p->moving=0;p->gun_status=1;int goal=p->goal;set_animation(w,p,pickup?135:324);if(pickup)p->goal=(int16_t)goal;if(!pickup){i->pose.goal=(int16_t)(reverse?0:1);i->active=1;i->status=1;i->flags|=0x20;tr4g_item_animate(w,i);}}
  }
 }
}
/* Temple of Horus scales. 401ac0 temporarily turns the interaction bounds
   to the cardinal direction Lara faces, independently of the scale's yaw. */
static void scale_pour(Tr4GWorld *w,Tr4GItem *scale,Tr4GPlayer *p){
 int16_t yaw=(int16_t)((p->yaw+8192)&0xc000);
 int dx=p->x-scale->pose.x,dz=p->z-scale->pose.z,sn=tr4g_sin(w,yaw),cs=tr4g_cos(w,yaw);
 int x=(dx*cs-dz*sn)>>14,z=(dx*sn+dz*cs)>>14;
 if(x< -1408||x> -640||z< -512||z>0||p->y!=scale->pose.y||
    abs(p->pitch)>1820||abs(p->roll)>1820||abs((int16_t)(p->yaw-yaw))>5460)return;
 if(p->animation==400){
  p->animation=402;p->frame=w->animations[402].base;return;
 }
 int frame=p->frame-w->animations[402].base;
 if(frame==51)tr4g_sound_emit(w,97,p,0);
 if(frame==74){
  for(unsigned j=0;j<w->nitems;j++)if(w->items[j].object==0){
   int amount=w->items[j].aux[3];
   scale->active=scale->status=1;scale->flags|=0x20;
   scale->pose.goal=(int16_t)(amount==scale->trigger?2:amount<scale->trigger?4:3);
   break;
  }
 }
}
static int horus_revive(Tr4GWorld *w,int id){
 if((unsigned)id>=w->nitems)return 0;
 Tr4GItem *i=&w->items[id];Tr4GPlayer *s=&i->pose;
 if(i->object!=102||s->state!=7||s->frame!=w->animations[s->animation].end)return 0;
 s->x=(uint16_t)i->aux[0]*1024+512;s->y=(uint16_t)i->aux[1]*256;s->z=(uint16_t)i->aux[2]*1024+512;
 s->room=(int16_t)tr4g_cut_room(w,s->x,s->y,s->z,s->room);
 set_animation(w,s,w->object_animation[102]);s->state=s->goal=1;s->health=80;
 i->flags=(i->flags&~0x100)|0x20;i->active=i->status=1;i->hidden=i->removed=0;
 tr4g_ground_creature_start(w,i);i->trigger=1;return 1;
}
static void scale_control(Tr4GWorld *w,Tr4GItem *i,Tr4GPlayer *p){
 if(!i->active)return;
 Tr4GPlayer *s=&i->pose;
 if(s->frame==w->animations[s->animation].end){
  if(s->state!=1&&!i->aux[1]){
   if(s->state==2)i->active=i->status=0;
   else i->aux[1]=1;
   unsigned at=floor_record_at(w,s->room,s->x,s->y,s->z);
   tr4g_heavy_trigger(w,p,at,s->state==2?-512:-1024);
  }else if(s->animation==w->object_animation[i->object]){
   i->active=i->status=0;i->aux[1]=0;
  }else if(horus_revive(w,p->interaction)){
   /* 461bd0 returns object actions on this sector. 401930 walks the
      returned list backwards to the first object other than the flame. */
   unsigned at=floor_record_at(w,s->room,s->x,s->y,s->z);int door=-1;
   if(at+2<w->nfloor&&(w->floor[at]&31)==4){
    for(at+=2;at<w->nfloor;at++){unsigned action=w->floor[at],id=action&1023;
     if(((action>>10)&15)==0&&id<w->nitems&&w->items[id].object!=144)door=(int)id;
     if(action&0x8000)break;
    }
   }
   if(door>=0)w->items[door].flags=0x400;
   s->goal=1;
  }
 }
 tr4g_item_animate(w,i);
}
void tr4g_scene_tick(Tr4GWorld *w,Tr4GPlayer *p,unsigned input){
 if(w->fly.track_repeat)w->fly.active=0; /* 449423: the sector must request tracking again. */
 if(w->fly.locked)input&=512;
 w->rope_control.camera_distance=1536;w->rope_control.camera_elevation=0;
 w->nflames=0;
 w->temple_light_count=0;w->temple_flash=0;
 tr4g_darts_tick(w,p);
 if((w->script_level==3||w->script_level==4)&&w->horus_effects.burning){
  tr4g_lara_fire(w,p);
  int surface=tr4g_water_height(w,p->room,p->x,p->z);
  if(surface!=TR_NO_HEIGHT&&p->y>surface)w->horus_effects.burning=0;
  else{tr4g_sound_emit(w,150,p,0);p->health-=7;}
 }
 if(w->script_level==38)tr4g_seth_bolts_tick(w,p);
 tr4g_ropes_tick(w);
 for(uint32_t j=0;j<w->nitems;j++){
  Tr4GItem *light=&w->items[j];
  if(light->object==394&&(w->script_level==36||w->script_level==37||w->script_level==38)){
   /* Pulsing light 4572d0, including the Pyramid's one-shot variant. */
   if(!light->active||!tr4g_trigger_active(light)||(!w->flipped[4]&&(w->level_flags&256)))continue;
   if(light->trigger==1){light->trigger=0;w->temple_flash=2;w->camera_script.bounce=-128;tr4g_sound_emit(w,122,NULL,0);tr4g_sound_emit(w,106,NULL,0);}
   else if(light->trigger==2){tr4g_sound_emit(w,355,&light->pose,0);if(!w->temple_flash)w->temple_flash=1;}
   light->aux[0]=(int16_t)(light->aux[0]-2048);
   int amount=abs(tr4g_sin(w,light->aux[0]+4*(light->pose.y&0x3fff))>>6);
   if(amount>255)amount=255;
   if(w->temple_light_count<32){
    unsigned n=w->temple_light_count++;
    w->temple_lights[n].x=light->pose.x;w->temple_lights[n].y=light->pose.y;w->temple_lights[n].z=light->pose.z;
    w->temple_lights[n].red=amount*64>>9;w->temple_lights[n].cyan=amount*255>>9;
   }
  }else if(w->items[j].object==247&&w->script_level==36)torch_world_tick(w,&w->items[j]);
  else if(w->items[j].object==317)lift_switch_tick(w,p,&w->items[j],input);
  else tr4g_item_control(w,&w->items[j]);
 }
 for(uint32_t j=0;j<w->nitems;j++)tr4g_trap_tick(w,&w->items[j],p);
 /* A controller added by the scales' heavy trigger joins the head of the
    active list and receives its first tick on the following frame. */
 if(w->script_level==37||w->script_level==38)for(unsigned j=0;j<w->nitems;j++)if(w->items[j].object==113)scale_control(w,&w->items[j],p);
 if(w->tutorial.enabled)for(uint32_t j=0;j<w->nitems;j++)if(w->items[j].object==39){if(w->script_level==1)tr4g_guide_tick(w,&w->items[j],p,input);else tr4g_race_guide_tick(w,&w->items[j],p);}
 for(uint32_t j=0;j<w->nitems;j++)if(w->items[j].object==73){tr4g_boar_tick(w,&w->items[j],p);w->items[j].hit=0;}
 if(w->script_level==3)for(uint32_t j=0;j<w->nitems;j++){if(w->items[j].object==106)tr4g_seth_creature_tick(w,&w->items[j],p);else if(w->items[j].object==91)tr4g_pyramid_jackal_tick(w,&w->items[j],p);else if(w->items[j].object==37)tr4g_cave_guide_tick(w,&w->items[j],p);}
 if(w->script_level==4)for(uint32_t j=0;j<w->nitems;j++){if(w->items[j].object==91)tr4g_pyramid_jackal_tick(w,&w->items[j],p);else if(w->items[j].object==47)tr4g_mummy_tick(w,&w->items[j],p);}
 if(w->script_level==36||w->script_level==37)for(unsigned j=0;j<w->nitems;j++){
  if(w->items[j].object==102)tr4g_ahmet_tick(w,&w->items[j],p);
  else if(w->items[j].object==90)tr4g_horus_bat_tick(w,&w->items[j],p);
  else if(w->items[j].object==91)tr4g_pyramid_jackal_tick(w,&w->items[j],p);
  else if(w->items[j].object==41||w->items[j].object==43)tr4g_pyramid_guard_tick(w,&w->items[j],p);
 }
 if(w->script_level==38)for(unsigned j=0;j<w->nitems;j++)if(w->items[j].object==45)tr4g_horus_seth_tick(w,&w->items[j],p);
 for(uint32_t j=0;j<w->nitems;j++){Tr4GItem *i=&w->items[j];if(i->object==118&&w->script_level==2&&i->aux[1]){i->flags|=0x8000;i->active=0;i->hidden=1;i->aux[1]=0;}}
 tr4g_platform_effects_tick(w);
 if(w->cut&&w->cut->phase>=2){
  p->ticks++;
  if(w->effects_enabled)tr4g_fire_template_tick(w,p->ticks*4);
  for(int j=0;j<256;j++)tr4g_shard_step(w,&w->shards.shards[j]);
  tr4g_cut_flow_tick(w,p);return;
 }
 tr4g_poison_tick(p,p->ticks*4);
 /* LaraControl 4302a7 restores free hands after returning to standing idle. */
 if(p->gun_status==1&&p->state==2&&p->goal==2&&p->animation==103&&!p->gravity)p->gun_status=0;
 /* State 89, 42785c..42789c: release Lara's hands one frame before
    the animation end so the next inventory interaction can begin. */
 if(p->state==89&&(unsigned)p->animation<w->na&&p->frame==w->animations[p->animation].end-1)p->gun_status=0;
 if(p->state==89&&p->animation==422&&p->frame==w->animations[422].base+120){
  /* 42780a: Hall of Demetrius' custom insertion plays track 6. */
  w->tutorial.play_track=6;w->tutorial.play_loop=0;
 }
 if(w->tutorial.locked)input=0;
 else if(!w->fly.locked)w->tutorial.speech_progress=0x80; /* LaraControl 430297 */
 if(p->moving&&p->water_status!=1&&p->water_status!=2){int x=p->x,y=p->y,z=p->z;tr4g_animate(w,p);p->x=x;p->y=y;p->z=z;p->ticks++;tr4g_interact(w,p,input);}
 else tr4g_tick_internal(w,w,p,input);
 p->chosen_item=-1; /* ControlPhase 4499e4: selection is offered for one tick. */
 if(w->script_level==36&&w->torch.held)tr4g_torch_tick(w,p,input);
 else if(w->script_level==3||w->script_level==4||w->script_level==36||w->script_level==37||w->script_level==38)tr4g_pistols_tick(w,p,input);
 int probe_y=p->y+(p->water_status==1?0:p->water_status==2?100:-381);
 tr4g_trigger(w,p,floor_record_at(w,p->room,p->x,probe_y,p->z));
 tr4g_tutorial_effect(w);
 tr4g_poison_settle(p);
 if(w->effects_enabled){tr4g_fire_template_tick(w,p->ticks*4);tr4g_fire_sparks_tick(w);tr4g_blood_tick(w);}
 for(int j=0;j<256;j++)tr4g_shard_step(w,&w->shards.shards[j]);
 w->race_timer=tr4g_race_clock(w->race_timer,0,w->tutorial.locked);
 tr4g_fly_tick(w,p,input);
 if(w->cut)tr4g_cut_flow_tick(w,p);
}
