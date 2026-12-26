static int page_frame(void){return ring_id(title_selection)==133?14+5*title_choice:menu_descriptor(ring_id(title_selection))->open;}
static int page_ready(void){const RingItem *i=ring_items+ring_id(title_selection);return i->lift==16 && i->yaw==menu_descriptor(ring_id(title_selection))->yaw && i->frame==page_frame();}
static int item_busy(void){return ring_switch || turn_ticks || turning || return_item || ring_exit || ring_open<1 || (title_page && !page_ready());}
static int level_enabled(int index){return index==0?(!gold_only() && home_available):level_available[index];}
static int default_level(void){
 if(level_available[1])return 1;
 for(int i=0;i<(int)level_count;i++)if(level_enabled(i))return i;
 return -1;
}
static void refresh_levels(void){
 expansion_available=gold_available();
 for(int i=0;i<(int)level_count;i++){
  const char *files[]={level_files[i],"sine.bin","atan.bin",level_movie[i]>=0?flow_movies[level_movie[i]]:NULL};
  level_available[i]=1;
  for(int j=0;j<4 && files[j];j++){
   char path[MAX_PATH];snprintf(path,sizeof path,"%s/%s",j==3?source_roots[source_selected[2]]:level_root(i),files[j]);
   FILE *file=fopen(path,"rb");if(file)fclose(file);else level_available[i]=0;
  }
 }
 home_available=!gold_only() && level_available[0];
}
static int campaign_change(int selected){
 if(selected<0 || selected>=CAMPAIGN_COUNT || (selected && !gold_available()))return 0;
 if(selected==campaign_selected)return 1;
 int previous=campaign_selected;title_close();campaign_selected=selected;
 snprintf(asset_root,sizeof asset_root,"%s",campaign_root(selected));
 if(!title_init() || !flow_read() || !audio_reload_bank()){
  title_close();campaign_selected=previous;
  snprintf(asset_root,sizeof asset_root,"%s",campaign_root(previous));
  if(!title_init() || !flow_read())return 0;
 }
 refresh_levels();scan_slots();
 if(config_path[0])WritePrivateProfileStringA("Game","Campaign",combined()?"2":gold_only()?"1":"0",config_path);
 return campaign_selected==selected;
}
static void new_game_input(int back,int up,int down,int sideways,int confirm){
 if(back){
  if(new_game_page==ENHANCEMENTS)new_game_page=GAMEPLAY;
  else if(new_game_page==STARTING_LEVEL && gameplay_row==GAMEPLAY_CUSTOMISE)new_game_page=ENHANCEMENTS;
  else new_game_page--;menu_sound(112);return;}
 if(new_game_page==CAMPAIGN){
  if(up || down){
   int step=down-up;
   if(step)for(int i=campaign_cursor+step;i>=0 && i<CAMPAIGN_COUNT;i+=step)
    if(campaign_enabled(i)){campaign_cursor=i;break;}
  }
  int changed=campaign_cursor!=campaign_selected;
  if(confirm && campaign_enabled(campaign_cursor) && campaign_change(campaign_cursor)){
   if(changed || combined())selected_level=default_level();menu_sound(111);
   if(campaign_load){new_game_page=PASSPORT;open_slots(0);}
   else new_game_page=MODE;
  }
 }else if(new_game_page==GAMEPLAY){
  if(up || down)gameplay_row=clamp(gameplay_row+down-up,0,GAMEPLAY_COUNT-1);
  if(confirm){new_game_page=gameplay_row==GAMEPLAY_CUSTOMISE?ENHANCEMENTS:STARTING_LEVEL;menu_sound(111);}
 }else if(new_game_page==MODE){
  if(up || down)selected_mode=clamp(selected_mode+down-up,0,1);
  if(confirm){new_game_page=GAMEPLAY;menu_sound(111);}
 }else if(new_game_page==ENHANCEMENTS){
  int last=start_cheats==2?FUN_COUNT:start_cheats==1?CHEAT_COUNT+7:ENHANCEMENT_COUNT;
  enhancement_row=clamp(enhancement_row+down-up,-1,last);
  if(enhancement_row<0){if(sideways || confirm){start_cheats=(start_cheats+(sideways<0?2:1))%3;menu_sound(108);}return;}
  if(start_cheats==2 && enhancement_row<last && (sideways || confirm)){
   selected_options^=fun_bits[enhancement_row];menu_sound(108);return;
  }
  if(start_cheats==1 && enhancement_row<last && (sideways || confirm)){
   if(enhancement_row<CHEAT_COUNT){cheat_change(&selected_options,enhancement_row,sideways<0);menu_sound(108);return;}
   unsigned char *choice=starting_weapons+enhancement_row-CHEAT_COUNT;
   *choice=(unsigned char)((*choice+(sideways<0?2:1))%3);menu_sound(108);return;
  }
  if(enhancement_row==last && confirm){new_game_page=STARTING_LEVEL;menu_sound(111);}
  else if(!start_cheats && enhancement_row<ENHANCEMENT_COUNT && (sideways || confirm)){selected_options^=enhancement_bits[enhancement_row];menu_sound(108);}
 }else if(new_game_page==STARTING_LEVEL){
  int step=down-up;
  if(step)for(int i=selected_level+step;i>=0 && i<(int)level_count;i+=step){
   if(level_enabled(i)){selected_level=i;menu_sound(108);break;}
  }
  if(confirm && level_enabled(selected_level)){
   if(gameplay_row==GAMEPLAY_CUSTOMISE)memcpy(launch_weapons,starting_weapons,sizeof launch_weapons);else memset(launch_weapons,0,sizeof launch_weapons);
   launch_options=gameplay_row==GAMEPLAY_CUSTOMISE?selected_options:gameplay_row==GAMEPLAY_QUALITY_OF_LIFE?
       TR2_AUTOSAVE|TR2_CONSISTENT_WEAPONS|TR2_SHOW_LEVEL_NAME:0;
   launch_mode=selected_mode;launch_level=selected_level;launch_campaign_home=selected_level==0;new_game_page=PASSPORT;title_page=0;return_frame=0;
   return_item=1;ring_exit=3;ring_held_key=0;menu_sound(111);
  }
 }else if(confirm){new_game_page++;menu_sound(111);}
}
static void new_game_draw(void){
 static const char *const campaigns[]={"Tomb Raider II","Golden Mask","Combined","Custom"};
 static const char *const headings[]={"","Select Campaign","Select Mode","Select Gameplay","Choose Starting Level","Enhancements"};
 int rows=new_game_page==ENHANCEMENTS?(start_cheats==2?FUN_COUNT+1:start_cheats==1?CHEAT_COUNT+8:ENHANCEMENT_COUNT+1):new_game_page==STARTING_LEVEL?(int)level_count-gold_only():new_game_page==GAMEPLAY?GAMEPLAY_COUNT:4;
 static int level_first;
 MenuList list=menu_list(rows,new_game_page==STARTING_LEVEL?selected_level-gold_only():0,&level_first);
 int wide=new_game_page==ENHANCEMENTS && start_cheats==1;
 if(new_game_page==ENHANCEMENTS)list=menu_list_frame(rows,0);
 int visible=list.visible,top=list.top;
 menu_frame(level,textures,wide?30:130,top,wide?580:380,list.height,1);
 menu_frame(level,textures,wide?32:132,top+2,wide?576:376,20,1);if(new_game_page==ENHANCEMENTS){
  if(enhancement_row<0)menu_frame(level,textures,wide?40:140,top+4,wide?560:360,16,1);
  title_text(top+18,custom_headings[start_cheats],0);
 }else title_text(top+18,headings[new_game_page],0);
 if(level_first)title_text(menu_arrow_up(list),"[",0);
 if(level_first+visible<rows)title_text(menu_arrow_down(list),"]",0);
 for(int row=0;row<visible;row++){
  int y=menu_row(list,row);
  int index=level_first+row+(new_game_page==STARTING_LEVEL?gold_only():0);
  int enabled=new_game_page==STARTING_LEVEL?level_enabled(index):new_game_page==GAMEPLAY || new_game_page==ENHANCEMENTS || (new_game_page==MODE?row<2:campaign_enabled(row));
  int selected=new_game_page==STARTING_LEVEL?selected_level-gold_only():new_game_page==GAMEPLAY?gameplay_row:new_game_page==ENHANCEMENTS?enhancement_row:new_game_page==MODE?selected_mode:campaign_cursor;
  const char *name=new_game_page==CAMPAIGN?campaigns[row]:new_game_page==MODE?new_game_modes[row]:new_game_page==GAMEPLAY?new_game_gameplay[row]:new_game_page==ENHANCEMENTS?"":level_names[index];
  char option[80];
  if(new_game_page==ENHANCEMENTS){
   if(row==(start_cheats==2?FUN_COUNT:start_cheats==1?CHEAT_COUNT+7:ENHANCEMENT_COUNT))name="Start Game";
   else if(start_cheats==2){snprintf(option,sizeof option,"%s: %s",fun_names[row],selected_options&fun_bits[row]?"On":"Off");name=option;}
   else if(start_cheats==1 && row<CHEAT_COUNT){snprintf(option,sizeof option,"%s: %s",cheat_names[row],cheat_value(selected_options,row));name=option;}
   else if(start_cheats==1){static const char *const modes[]={"Default","On","Off"};snprintf(option,sizeof option,"Start with %s: %s",gun_names[row-CHEAT_COUNT],modes[starting_weapons[row-CHEAT_COUNT]]);name=option;}
   else{snprintf(option,sizeof option,"%s: %s",enhancement_names[row],selected_options&enhancement_bits[row]?"On":"Off");name=option;}
  }
  if(level_first+row==selected && enabled)menu_frame(level,textures,wide?40:140,y-13,wide?560:360,13,1);
  title_text(y,name,enabled?0:-1);
 }
}
static void open_inventory_ring(int ring){
 memcpy(menu_blocked_keys,home_keys,sizeof home_keys);
 pending_inventory_use=-1;
 home_playing=0;tr2_audio_inventory(1);
 menu_reset();game_ring=ring;tr2_audio_pause(0);menu_sound(111);
}
static void open_key_ring(int request){
 inventory_refresh();if(!owned_count[1])return;
 open_inventory_ring(KEY_RING);lock_ring=request;
}
static const int quick_weapon_items[]={135,136,137,138,140,141,139};
static int source_change(int category,int selected){
 if(category==0 && gold_only())return 1; /* Gold has only PC levels. */
 if(category<0 || category>=3 || selected<0 || selected>=CAMPAIGN_COUNT || !(source_mask[category]&(1<<selected)))return 0;
 if(source_selected[category]==selected)return 1;
 int previous=source_selected[category];source_selected[category]=selected;
 if(category==0 && !gold_only()){
  audio_close();title_close();snprintf(asset_root,sizeof asset_root,"%s",source_roots[selected]);
  if(!title_init() || !flow_read()){
   title_close();source_selected[0]=previous;source_preset=-1;snprintf(asset_root,sizeof asset_root,"%s",source_roots[previous]);
   if(!title_init() || !flow_read()){running=0;return 0;}
  }
  refresh_levels();scan_slots();
  audio_open();audio_title((int)title_track);
 }
 if(category==1){tr2_audio_music_root(source_roots[selected]);audio_close();audio_open();audio_title((int)title_track);}
 return source_selected[category]==selected;
}
static void control_pause(void){
 if(!home_playing || campaign_screen!=PLAY || intro_active || tr2_level_world()->cinematic_active || tr2_home_dead())return;
 menu_pause_toggle(&tr2_fade,&game_paused);memset(home_keys,0,sizeof home_keys);control_pad_blocked|=control_pad_raw;control_pad_held=0;
 tr2_home_interpolation_reset();tr2_audio_pause(game_paused);control_pad_silence();
}
