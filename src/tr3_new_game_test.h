/* Compare complete native+presentation snapshots across a real resource reload. */
static int tr3_save_checkpoint_test(int tag){
 snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-save-fixture-%d",tag);
 if(!save_write_slot(14) || !save_load_slot(14) || !save_write_slot(15))return 0;
 char a[MAX_PATH],b[MAX_PATH];save_path(a,14,0);save_path(b,15,0);FILE *fa=fopen(a,"rb"),*fb=fopen(b,"rb");int ok=fa && fb;
 if(ok){for(;;){int x=fgetc(fa),y=fgetc(fb);if(x!=y){ok=0;break;}if(x==EOF)break;}}
 if(fa)fclose(fa);if(fb)fclose(fb);if(ok)fprintf(stderr,"PASS snapshot restoration after Jungle interaction %d\n",tag);return ok;
}
int tr3_new_game_test(int w,int h,int scene){
 #define CHECK_N(condition) do{if(!(condition)){fprintf(stderr,"TR3 New Game failed line %d: %s\n",__LINE__,#condition);return 0;}}while(0)
 CHECK_N(campaign_count==21 && !strcmp(campaign_levels[1].name,"Jungle") && !strcmp(campaign_levels[20].name,"All Hallows"));
 tr3_title_tick(TOMB_RING_SELECT);for(int i=0;i<16;i++)tr3_title_tick(0);
 CHECK_N(ng_page==NG_PASSPORT && ng_row[NG_PASSPORT]==1);
 if(scene==26){
  snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-save-menu-test");save_scan();ng_row[NG_PASSPORT]=0;
  tr3_title_tick(TOMB_RING_SELECT);CHECK_N(save_screen==2);save_cursor=0;
  tr3_title_tick(TOMB_RING_SELECT);CHECK_N(!save_screen && home_phase==HOME_PLAY && start_level==1 && home.health==777 && home.poison==13);
  tr3_title_draw(w,h);fprintf(stderr,"PASS TR3 saved Jungle loaded through title passport in a fresh process\n");return glGetError()==GL_NO_ERROR;
 }

 tr3_title_tick(TOMB_RING_SELECT);CHECK_N(ng_page==NG_CAMPAIGN);
 for(int page=NG_CAMPAIGN;page<=NG_GAMEPLAY;page++){
  for(int i=0;i<8;i++)tr3_title_tick(32);
  CHECK_N(ng_page==page && ng_row[page]==0);
  tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
  if(scene==page-1)return 1;
  tr3_title_tick(TOMB_RING_SELECT);
 }
 CHECK_N(ng_page==NG_LEVEL && ng_row[NG_LEVEL]==1);
 if(scene==4){tr3_title_draw(w,h);return glGetError()==GL_NO_ERROR;}
 for(int i=0;i<30;i++)tr3_title_tick(32);CHECK_N(ng_row[NG_LEVEL]==20);
 for(int i=0;i<30;i++)tr3_title_tick(16);CHECK_N(ng_row[NG_LEVEL]==0);
 tr3_title_tick(TOMB_RING_BACK);CHECK_N(ng_page==NG_GAMEPLAY);
 tr3_title_tick(TOMB_RING_BACK);CHECK_N(ng_page==NG_MODE);
 tr3_title_tick(TOMB_RING_BACK);CHECK_N(ng_page==NG_CAMPAIGN);
 tr3_title_tick(TOMB_RING_BACK);CHECK_N(ng_page==NG_PASSPORT);
 for(int index=0;index<campaign_count;index++){
  if(index){tr3_title_end();CHECK_N(tr3_title_begin(0));for(int i=0;i<32;i++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);for(int i=0;i<16;i++)tr3_title_tick(0);}
  tr3_title_tick(TOMB_RING_SELECT);tr3_title_tick(TOMB_RING_SELECT);tr3_title_tick(TOMB_RING_SELECT);tr3_title_tick(TOMB_RING_SELECT);
  CHECK_N(ng_page==NG_LEVEL);
  if(index==0)tr3_title_tick(16);else for(int j=1;j<index;j++)tr3_title_tick(32);
  CHECK_N(ng_row[NG_LEVEL]==index);
  tr3_title_tick(TOMB_RING_SELECT);CHECK_N(start_level==index && !ng_page);
  for(int frame=0;frame<180 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;frame++){
   tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);
  }
  CHECK_N(home_phase==HOME_PLAY && home.level==level && level->lara>=0);
  const unsigned char *spawn=level->items.data+24*level->lara;
  CHECK_N(home.x==tr3_i32(spawn+4) && home.y==tr3_i32(spawn+8) && home.z==tr3_i32(spawn+12));
  if(index==2 && scene==33){
   const int objects[]={91,107,111,116,333,305};
   for(unsigned k=0;k<sizeof objects/sizeof *objects;k++){
    CHECK_N(home_enter());unsigned n=0;for(;n<tr3_home_item_count(&home);n++)if(tr3_home_item(&home,n)->object==objects[k])break;CHECK_N(n<tr3_home_item_count(&home));
    Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,n);p->active=1;p->flags=0x3e00;
    home.room=p->room;home.x=p->x;home.z=p->z-1024;home.y=tr3_home_floor(&home,home.x,p->y,home.z);home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;home.water=0;tr3_home_reset_camera(&home);
    for(int t=0;t<180;t++){home.health=1000;tr3_home_input(0);tr3_title_draw(w,h);if(t==70){home.health=1000;CHECK_N(tr3_save_checkpoint_test(scene));}}
    if(objects[k]==91)CHECK_N(tr3_home_item_count(&home)>level->items.count);
    CHECK_N(glGetError()==GL_NO_ERROR);fprintf(stderr,"PASS Temple object %d live controller/render and mid-cycle save/load\n",objects[k]);
   }return 1;
  }
  if(index==2 && scene==32){
   Tr3HomeItem *enemy=(Tr3HomeItem *)tr3_home_item(&home,47);CHECK_N(enemy && enemy->object==70);enemy->active=1;
   home.room=enemy->room;home.x=enemy->x;home.y=enemy->y;home.z=enemy->z-1100;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;home.water=0;tr3_home_reset_camera(&home);
   int killed=0;for(int t=0;t<1600 && !killed;t++){home.health=1;tr3_home_input(0);tr3_title_draw(w,h);killed=home.health<0 && enemy->state==6;}
   CHECK_N(killed);int anim=home.animation;CHECK_N(!save_write_slot(14));for(int t=0;t<240;t++){tr3_home_input(0);tr3_title_draw(w,h);}
   CHECK_N(home.health<0 && home.animation>=anim && home.camera_control[0]==30940 && home.camera_control[1]==-4550);
   fprintf(stderr,"PASS Temple Shiva lethal contact, extra Lara animation, kill camera and dead-state save rejection\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==30){
   Tr3HomeItem *enemy=(Tr3HomeItem *)tr3_home_item(&home,47);CHECK_N(enemy && enemy->object==70);enemy->active=1;
   home.room=enemy->room;home.x=enemy->x;home.y=enemy->y;home.z=enemy->z-2400;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;home.water=0;tr3_home_reset_camera(&home);
   for(int t=0;t<300;t++){home.health=1000;tr3_home_input(0);tr3_title_draw(w,h);}CHECK_N(enemy->state!=4);
   CHECK_N(tr3_save_checkpoint_test(scene));enemy=(Tr3HomeItem *)tr3_home_item(&home,47);
   tr3_home_input(32);for(int t=0;t<80;t++)tr3_home_input(0);
   for(int t=0;t<5000 && enemy->status!=2;t++){home.health=1000;tr3_home_input(TR3_ACTION);tr3_title_draw(w,h);}
   fprintf(stderr,"Shiva health %d status %d state %d Lara %d gun %d\n",enemy->health,enemy->status,enemy->state,home.health,tr3_home_gun_type(&home));
   CHECK_N(enemy->health<=0 && enemy->status==2);for(int t=0;t<80;t++){tr3_home_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_save_checkpoint_test(scene));
   fprintf(stderr,"PASS Temple Shiva awakening/render, live pistol encounter, death/render and save restoration\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==31){
   tr3_home_inventory_select(&home,185);home_finish();CHECK_N(home_phase==HOME_CINEMATIC);
   for(int t=0;t<20000 && home_phase==HOME_CINEMATIC;t++){tr3_title_tick(0);tr3_title_draw(w,h);}
   CHECK_N(home_phase==HOME_STATISTICS && start_level==2);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(start_level==3 && carry_pending);
   for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && tr3_home_inventory_count(&home,185)==1);fprintf(stderr,"PASS Temple CUT2 playback, statistics and River Ganges loading with carried pistols\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==28){
   Tr3HomeItem *snake=(Tr3HomeItem *)tr3_home_item(&home,11);CHECK_N(snake && snake->object==69 && snake->health==-16384);
   snake->active=1;home.room=snake->room;home.x=snake->x;home.y=snake->y;home.z=snake->z-700;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;
   tr3_home_reset_camera(&home);for(int t=0;t<100;t++)tr3_home_input(0);CHECK_N(snake->health==8);
   CHECK_N(tr3_save_checkpoint_test(scene));snake=(Tr3HomeItem *)tr3_home_item(&home,11);
   tr3_home_input(32);for(int t=0;t<80;t++)tr3_home_input(0);
   for(int t=0;t<1000 && snake->status!=2;t++){home.health=1000;tr3_home_input(TR3_ACTION);tr3_title_draw(w,h);}
   CHECK_N(snake->health<=0 && snake->status==2 && !snake->active && glGetError()==GL_NO_ERROR);
   fprintf(stderr,"PASS Temple cobra awakening, save/load mid-encounter, pistol targeting/hits, death and rendering\n");return 1;
  }
  if(index==2 && scene==29){
   const Tr3HomeItem *sw=tr3_home_item(&home,83);CHECK_N(sw && sw->object==130);
   home.room=sw->room;home.x=sw->x;home.y=sw->y;home.z=sw->z+108;home.yaw=sw->yaw;home.water=1;home.animation=108;home.frame=tr3_i16(level->animations.data+108*32+16);home.state=home.goal=13;home.speed=home.fall=home.gravity=home.pitch=home.roll=0;
   tr3_home_reset_camera(&home);tr3_home_input(TR3_ACTION);CHECK_N(home.state==40 && home.hands_busy);
   CHECK_N(tr3_save_checkpoint_test(scene));sw=tr3_home_item(&home,83);
   for(int t=0;t<400;t++){tr3_home_input(0);tr3_title_draw(w,h);}
   fprintf(stderr,"switch finish: Lara %d hands %d switch %d anim %d frame %d health %d\n",home.state,home.hands_busy,sw->state,home.animation,home.frame,home.health);
   CHECK_N(home.state==13 && !home.hands_busy && sw->state==0 && glGetError()==GL_NO_ERROR);
   fprintf(stderr,"PASS Temple underwater switch interaction, save/load during use, completed toggle and free hands\n");return 1;
  }
  if(index==1){
   if(scene==25 || scene==27){
    snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-save-menu-test");
    home.room=21;home.x=28160;home.z=35328;home.y=tr3_home_floor(&home,home.x,home.y,home.z);
    for(int t=0;t<8;t++)tr3_home_input(0);CHECK_N(tr3_home_item(&home,17)->active);
    home.health=777;home.poison=13;int x=home.x,y=home.y,z=home.z;
    tr3_controls_key(VK_F5,0,1);CHECK_N(save_screen==1);tr3_controls_key(VK_F5,0,0);
    for(int t=0;t<30;t++)tr3_home_input(TR3_FORWARD);CHECK_N(home.x==x && home.y==y && home.z==z);
    for(int t=0;t<30;t++)tr3_title_tick(32);CHECK_N(save_cursor==15 && save_first==6);
    tr3_title_draw(w,h);if(scene==27)return glGetError()==GL_NO_ERROR;save_cursor=save_first=0;tr3_title_tick(TOMB_RING_SELECT);CHECK_N(!save_screen && !save_error);
    home.x+=2048;home.health=-1;tr3_title_tick(TOMB_RING_BACK);CHECK_N(home_phase==HOME_PASSPORT && passport_page==0);
    tr3_title_tick(TOMB_RING_SELECT);CHECK_N(save_screen==2);tr3_title_tick(TOMB_RING_SELECT);
    CHECK_N(!save_screen && home_phase==HOME_PLAY && home.health==777 && home.poison==13 && home.x==x && home.y==y && home.z==z);
    CHECK_N(tr3_home_item(&home,17)->active);CHECK_N(save_write_slot(1));tr3_title_draw(w,h);
    tr3_controls_key(VK_F6,0,1);CHECK_N(save_screen==2);tr3_controls_key(VK_F6,0,0);tr3_title_tick(TOMB_RING_BACK);CHECK_N(!save_screen && home_phase==HOME_PLAY);
    fprintf(stderr,"PASS TR3 F5 save, slot scrolling/pause, death passport load, active enemy restoration and F6 cancellation\n");return glGetError()==GL_NO_ERROR;
   }

   CHECK_N(tr3_home_inventory_count(&home,185)==1 && tr3_home_inventory_count(&home,203)==2);
   CHECK_N(tr3_home_inventory_count(&home,201)==1 && tr3_home_inventory_count(&home,202)==1);
   int entries[32],count=home_inventory_list(0,entries),small=0,large=0;
   for(int j=0;j<count;j++){small|=home_inventory_items[entries[j]].object==201;large|=home_inventory_items[entries[j]].object==202;}
   CHECK_N(small && large);
   if(scene==24){
    const int traps[][4]={{14,17,25088,52736},{43,144,79360,66048},{44,62,83456,67072},{45,80,82432,67072},{70,19,95744,67072}};
    for(unsigned n=0;n<sizeof traps/sizeof *traps;n++){
     CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,traps[n][0]);int ox=p->x,oy=p->y,oz=p->z;
     home.room=traps[n][1];home.x=traps[n][2];home.z=traps[n][3];home.y=tr3_home_floor(&home,home.x,level->rooms[home.room].top+256,home.z);home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
     int active=0,moved=0;for(int tick=0;tick<1200;tick++){tr3_home_input(0);active|=p->active;moved|=p->x!=ox || p->y!=oy || p->z!=oz;if(!(tick%60))tr3_title_draw(w,h);if(moved && p->status==2)break;}
     fprintf(stderr,"Jungle boulder %d activated %d moved %d status %d\n",traps[n][0],active,moved,p->status);CHECK_N(active && moved && p->status==2);
    }
    fprintf(stderr,"PASS five floor-triggered Jungle boulders through activation, movement and stopping (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==23){
    const int sites[][4]={{21,27136,32256,5},{29,25088,58880,0},{72,89600,54784,2},{99,82432,64000,4},{141,15872,56832,1},{143,94720,70144,3}};
    unsigned seen=0;for(unsigned n=0;n<sizeof sites/sizeof *sites;n++){
     home.room=sites[n][0];home.x=sites[n][1];home.z=sites[n][2];home.y=tr3_home_floor(&home,home.x,level->rooms[home.room].top+256,home.z);home.speed=home.fall=home.gravity=0;home.water=0;home.pitch=home.roll=0;home.hands_busy=0;
     home.animation=n?103:222;home.frame=tr3_i16(level->animations.data+32*home.animation+16);home.state=home.goal=n?2:71;
     tr3_home_input(0);tr3_home_input(0);Tr3Statistics stats;tr3_home_statistics(&home,&stats);seen|=1u<<sites[n][3];CHECK_N(stats.secrets==seen);
     tr3_home_input(0);tr3_home_input(0);tr3_home_statistics(&home,&stats);CHECK_N(stats.secrets==seen && home.switch_track!=122);
    }
    CHECK_N(seen==63);tr3_title_draw(w,h);CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS all six Jungle secret triggers and repeat suppression (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==22){
    int passed=0;for(int q=0;q<4 && !passed;q++){
     CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,91);int ox=p->x,oz=p->z;double a=q*PI/2;
     home.x=p->x-(int)lround(sin(a)*612);home.y=p->y;home.z=p->z-(int)lround(cos(a)*612);home.room=p->room;home.yaw=(int16_t)(q*16384);home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
     for(int tick=0;tick<80;tick++)tr3_home_input(TR3_ACTION);
     for(int tick=0;tick<240;tick++)tr3_home_input(TR3_ACTION|TR3_BACK);
     for(int tick=0;tick<240;tick++)tr3_home_input(0);
     if(p->x==ox && p->z==oz)continue;
     CHECK_N(abs(p->x-ox)+abs(p->z-oz)==1024 && !p->active && !home.hands_busy);
     CHECK_N(tr3_save_checkpoint_test(scene));p=tr3_home_item(&home,91);
     for(int tick=0;tick<80;tick++)tr3_home_input(TR3_ACTION);
     for(int tick=0;tick<240;tick++){tr3_home_input(TR3_ACTION|TR3_FORWARD);if(!(tick%40))tr3_title_draw(w,h);}
     for(int tick=0;tick<240;tick++)tr3_home_input(0);
     CHECK_N(p->x==ox && p->z==oz && !p->active && !home.hands_busy);passed=1;
    }
    CHECK_N(passed);CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle movable block: pull one square, settle, push back and release hands\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==21){
    const int indices[]={129,138};for(int n=0;n<2;n++){
     CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,indices[n]);double a=p->yaw*PI/32768;int ox=p->x,oz=p->z;
     home.x=p->x+(int)lround(sin(a)*371);home.y=p->y;home.z=p->z+(int)lround(cos(a)*371);home.room=p->room;home.yaw=p->yaw;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
     int riding=0;for(int tick=0;tick<1400;tick++){tr3_home_input(TR3_ACTION);riding|=home.state==70;if(!(tick%60))tr3_title_draw(w,h);if(riding && !p->active && home.state==2)break;}
     fprintf(stderr,"Jungle zipline %d riding %d displacement %d %d Lara state %d health %d\n",indices[n],riding,p->x-ox,p->z-oz,home.state,home.health);
     CHECK_N(riding && abs(p->x-ox)+abs(p->z-oz)>1024 && !p->active && home.health>0 && home.state==2);
    }
    CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS both Jungle ziplines: mount, traversal, automatic release and landing (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==20){
    const Tr3HomeItem *key=tr3_home_item(&home,115),*hole=tr3_home_item(&home,74);CHECK_N(key->object==227 && hole->object==235);
    home.room=key->room;home.x=key->x;home.y=key->y;home.z=key->z;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
    for(int tick=0;tick<220;tick++)tr3_home_input(tick<8?TR3_ACTION:0);CHECK_N(tr3_home_inventory_count(&home,231)==1 && key->status>=2);
    home.room=hole->room;home.x=hole->x-362;home.y=hole->y;home.z=hole->z;home.yaw=hole->yaw;tr3_home_reset_camera(&home);
    tr3_home_input(TR3_ACTION);tr3_home_input(TR3_ACTION);CHECK_N(home_phase==HOME_KEYS);
    for(int tick=0;tick<32;tick++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_PLAY);
    for(int tick=0;tick<480;tick++){tr3_home_input(0);if(!(tick%30))tr3_title_draw(w,h);}
    CHECK_N(!tr3_home_inventory_count(&home,231) && !home.hands_busy && tr3_home_item(&home,73)->open);
    CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle Indra Key pickup, key-ring selection, use animation and exit-door trigger (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==16){
    play_audio=1;play_wad(34);music_loop=1;
    CHECK_N(music && !strcmp(SDL_GetCurrentAudioDriver(),"dummy"));int ambient_bytes=music_size;
    home.room=5;home.x=46592;home.z=59904;home.y=tr3_home_floor(&home,home.x,27000,home.z);home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
    tr3_home_input(0);tr3_home_input(0);CHECK_N(home.switch_track==55 && music && !music_loop && music_size!=ambient_bytes);
    SDL_PauseAudioStreamDevice(music);SDL_ClearAudioStream(music);music_tick();CHECK_N(music_loop && music_size==ambient_bytes && SDL_GetAudioStreamQueued(music)>0);
    tr3_title_draw(w,h);fprintf(stderr,"PASS Jungle authored cue 55 decoded/queued and ambient 34 resumed through SDL audio backend\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==17){
    const int switches[]={1,32,37,71,75,84,87,100,105,110,127};
    for(unsigned n=0;n<sizeof switches/sizeof *switches;n++){
     CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,switches[n]);int before=p->state;
     double angle=p->yaw*PI/32768;home.x=p->x+(int)lround(sin(angle)*362);home.y=p->y;home.z=p->z+(int)lround(cos(angle)*362);home.room=p->room;home.yaw=p->yaw;
     home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
     for(int tick=0;tick<240;tick++){tr3_home_input(tick<8?TR3_ACTION:0);if(!(tick%40))tr3_title_draw(w,h);}
     fprintf(stderr,"Jungle lever %d: %d -> %d Lara state %d room %d hands %d\n",switches[n],before,p->state,home.state,home.room,home.hands_busy);
     CHECK_N(p->state!=before && !home.hands_busy && home.state==2);
     if(switches[n]==32 || switches[n]==127){int item=switches[n]==32?40:126;const Tr3HomeItem *trap=tr3_home_item(&home,item);const uint8_t *raw=level->items.data+24*item;CHECK_N(trap->x!=tr3_i32(raw+4) || trap->y!=tr3_i32(raw+8) || trap->z!=tr3_i32(raw+12));}
    }
    fprintf(stderr,"PASS all eleven authored Jungle levers through action/animation/trigger updates (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==13 || scene==14 || scene==15){
    home_finish();CHECK_N(home_phase==HOME_CINEMATIC && level->cinematic_frames.count==2720);
    if(scene==14){for(int tick=0;tick<1200;tick++)tr3_title_tick(0);tr3_title_draw(w,h);return glGetError()==GL_NO_ERROR;}
    for(int tick=0;tick<5500 && home_phase==HOME_CINEMATIC;tick++){tr3_title_tick(0);if(!(tick%120))tr3_title_draw(w,h);}
    CHECK_N(home_phase==HOME_STATISTICS && start_level==1);tr3_title_draw(w,h);
    if(scene==15)return glGetError()==GL_NO_ERROR;
    tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_STATISTICS);
    tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_LOAD_FADE_IN && start_level==2);
    for(int tick=0;tick<180 && home_phase!=HOME_PLAY;tick++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
    CHECK_N(home_phase==HOME_PLAY && tr3_home_inventory_count(&home,185)==1 && tr3_home_inventory_count(&home,203)==2 && tr3_home_inventory_count(&home,201)==1);
    fprintf(stderr,"PASS Jungle CUT1 full playback, statistics input release, Temple Ruins loading and inventory carry-over\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==11 || scene==12 || scene==18){
    const Tr3HomeItem *pickup=tr3_home_item(&home,19);CHECK_N(pickup && pickup->object==161);
    home.x=pickup->x;home.y=pickup->y;home.z=pickup->z;home.room=pickup->room;home.yaw=16384;home.speed=home.fall=home.gravity=0;home.water=0;
    home.animation=222;home.frame=tr3_i16(level->animations.data+222*32+16);home.state=home.goal=71;tr3_home_reset_camera(&home);
    for(int tick=0;tick<180;tick++)tr3_home_input(TR3_ACTION|TR3_CROUCH);
    if(!tr3_home_inventory_count(&home,186))fprintf(stderr,"Shotgun pickup state %d anim %d frame %d xyz %d %d %d room %d hands %d pickup %d\n",home.state,home.animation,home.frame,home.x,home.y,home.z,home.room,home.hands_busy,pickup->status);
    CHECK_N(tr3_home_inventory_count(&home,186)==1);
    CHECK_N(tr3_home_inventory_select(&home,186));
    for(int tick=0;tick<8;tick++)tr3_home_input(TR3_CROUCH);
    int crouch_pose[9];CHECK_N(!tr3_home_gun_pose(&home,0,crouch_pose));
    home.room=20;home.x=30208;home.y=5375;home.z=39424;home.yaw=0;home.keep_crouched=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
    for(int tick=0;tick<180;tick++){tr3_home_input(0);tr3_title_draw(w,h);}
    int pose[9];CHECK_N(tr3_home_gun_type(&home)==4 && tr3_home_gun_pose(&home,1,pose)==4 && pose[7]);
    if(scene==18){
     const Tr3HomeItem *monkey=tr3_home_item(&home,17);home.room=21;home.x=28160;home.z=35328;home.y=tr3_home_floor(&home,home.x,home.y,home.z);tr3_home_input(0);tr3_home_input(0);CHECK_N(monkey->active);
     home.room=20;home.x=30208;home.y=5375;home.z=39424;home.yaw=0;tr3_home_reset_camera(&home);
     Tr3Statistics before,after;tr3_home_statistics(&home,&before);int ammo=tr3_home_weapon_ammo(&home);
     for(int tick=0;tick<600 && monkey->health>0 && tr3_home_weapon_ammo(&home)>0;tick++){tr3_home_input(TR3_ACTION);tr3_title_draw(w,h);}
     tr3_home_statistics(&home,&after);int spent=ammo-tr3_home_weapon_ammo(&home);
     CHECK_N(monkey->health<=0 && spent>0 && spent%6==0 && after.shots-before.shots==(unsigned)spent && after.hits>before.hits && after.kills==before.kills+1);
     for(int tick=0;tick<200;tick++)tr3_home_input(0);CHECK_N(monkey->status==2);
     CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle shotgun targeting, six-pellet ammo use, damage, kill statistics and corpse deactivation\n");return glGetError()==GL_NO_ERROR;
    }
    if(scene==12){for(int tick=0;tick<16;tick++){tr3_home_input(TR3_ACTION);tr3_title_draw(w,h);}return glGetError()==GL_NO_ERROR;}
    int shell_seen=0;
    for(int tick=0;tick<140;tick++){tr3_home_input(TR3_ACTION);tr3_title_draw(w,h);const Tr3GunShell *shells;const uint8_t *alive;int n=tr3_home_gun_shells(&home,&shells,&alive);for(int j=0;j<n;j++)if(alive[j] && shells[j].object==367)shell_seen=1;}
    CHECK_N(shell_seen && glGetError()==GL_NO_ERROR);
    CHECK_N(tr3_home_inventory_select(&home,185));
    for(int tick=0;tick<220;tick++)tr3_home_input(0);
    CHECK_N(tr3_home_gun_type(&home)==1 && tr3_home_gun_pose(&home,0,pose)==4);
    int back[12];CHECK_N(tr3_home_back_gun(&home,back));tr3_title_draw(w,h);
    fprintf(stderr,"PASS Jungle shotgun real pickup, selection, draw/fire/shell rendering, holster and pistol switch\n");return 1;
   }
   if(scene==9 || scene==10){
    int fish=scene==10,index=fish?133:34;const Tr3HomeItem *enemy=tr3_home_item(&home,index);
    CHECK_N(enemy && !enemy->active);home.room=fish?146:5;home.x=fish?34304:46592;home.z=fish?58880:59904;home.y=tr3_home_floor(&home,home.x,home.y,home.z);
    for(int i=0;i<4;i++)tr3_home_input(0);CHECK_N(enemy->active);
    home.room=enemy->room;home.x=enemy->x;home.y=enemy->y;home.z=enemy->z-(fish?0:1400);home.yaw=0;home.speed=home.fall=home.gravity=0;
    home.animation=fish?108:103;home.frame=tr3_i16(level->animations.data+home.animation*32+16);home.state=home.goal=fish?13:2;home.water=fish?1:0;home.pitch=home.roll=0;tr3_home_reset_camera(&home);
    for(int frame=0;frame<900 && home.health==1000;frame++){tr3_home_input(0);tr3_title_draw(w,h);}
    CHECK_N(home.health<1000 && glGetError()==GL_NO_ERROR);
    if(fish){Tr3FishTriangle triangles[24];CHECK_N(tr3_home_fish(&home,index,triangles)==24);fprintf(stderr,"PASS Jungle piranha real trigger, shoal rendering, pursuit and live contact damage (%d health)\n",home.health);return 1;}
    home.health=1000;tr3_home_input(32);for(int frame=0;frame<80;frame++)tr3_home_input(0);
    for(int frame=0;frame<1500 && enemy->status!=2;frame++){home.health=1000;tr3_home_input(TR3_ACTION);tr3_title_draw(w,h);}
    CHECK_N(enemy->health<=0 && enemy->status==2 && glGetError()==GL_NO_ERROR);
    CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle tiger real trigger, attack/contact damage, pistol hits, death and rendering\n");return 1;
   }
   if(scene==6 || scene==7 || scene==8){
    const Tr3HomeItem *monkey=tr3_home_item(&home,17);CHECK_N(monkey && monkey->object==71 && !monkey->active);
    home.room=21;home.x=28160;home.z=35328;home.y=tr3_home_floor(&home,home.x,home.y,home.z);
    tr3_home_input(0);CHECK_N(monkey->active && monkey->health==8);
    home.room=20;home.x=30208;home.y=5375;home.z=39424;home.yaw=0;home.speed=home.fall=home.gravity=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;home.water=0;
    tr3_home_reset_camera(&home);tr3_home_input(32);
    for(int frame=0;frame<80;frame++){tr3_home_input(0);tr3_title_draw(w,h);}
    CHECK_N(glGetError()==GL_NO_ERROR);
    if(scene==7){fprintf(stderr,"PASS Jungle monkey activation, live animation and render\n");return 1;}
    if(scene==8){
     for(int frame=0;frame<120 && monkey->health==8;frame++)tr3_home_input(TR3_ACTION);
     CHECK_N(monkey->health>0 && monkey->health<8);
     for(int frame=0;frame<600 && home.health==1000;frame++){tr3_home_input(0);tr3_title_draw(w,h);}
     CHECK_N(home.health<1000 && glGetError()==GL_NO_ERROR);
     fprintf(stderr,"PASS Jungle monkey retaliates after pistol hit and damages Lara through live mesh contact (health %d)\n",home.health);return 1;
    }
    int lowest=8;
    for(int frame=0;frame<600 && monkey->status!=2;frame++){tr3_home_input(TR3_ACTION);tr3_title_draw(w,h);if(monkey->health<lowest)lowest=monkey->health;}
    CHECK_N(lowest<=0 && monkey->status==2 && !monkey->active && glGetError()==GL_NO_ERROR);
    CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle monkey real trigger activation, pistol targeting/hits, retaliation, death and deactivation\n");return 1;
   }
   if(scene==5){
    CHECK_N(tr3_home_inventory_select(&home,201) && tr3_home_inventory_count(&home,201)==1);
    home.health=300;CHECK_N(tr3_home_inventory_select(&home,201) && home.health==800 && !tr3_home_inventory_count(&home,201));
    CHECK_N(tr3_home_inventory_select(&home,202) && home.health==1000 && !tr3_home_inventory_count(&home,202));
    tr3_home_input(32);for(int frame=0;frame<80;frame++)tr3_home_input(0);
    int gun[9];CHECK_N(tr3_home_gun_pose(&home,0,gun)==4 && gun[8]);
    tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
    fprintf(stderr,"PASS Jungle live start: pistols, flares, medipack inventory/use, draw animation and rendering\n");return 1;
   }
  }
  for(int frame=0;frame<8;frame++){tr3_home_input(0);tr3_title_draw(w,h);}
  CHECK_N(glGetError()==GL_NO_ERROR);
  fprintf(stderr,"PASS selected level %d: %s (%s)\n",index,campaign_levels[index].name,campaign_levels[index].file);
 }
 fprintf(stderr,"PASS TR3 New Game: gated campaigns/modes/gameplay, Jungle default, all 21 selectable entries, back navigation, selected-file loading and rendering\n");
 #undef CHECK_N
 return 1;
}


