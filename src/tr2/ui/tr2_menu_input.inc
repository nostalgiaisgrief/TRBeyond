static void title_key(int key){
 if(key=='P' && home_playing){control_pause();return;}
 if(game_paused){if(key==VK_ESCAPE)control_pause();return;}
 if(intro_active){if(key==VK_ESCAPE || key==VK_RETURN || key==VK_SPACE)intro_skip=1;if(intro_active==2)for(int i=0;i<14;i++)if(control_matches(i,key))intro_skip=1;return;}
 if(campaign_input(key))return;
 if(home_playing){
  if(tr2_home_dead()){if(key==VK_ESCAPE || key==VK_RETURN)tr2_home_death_input();for(int i=0;i<14;i++)if(control_matches(i,key))tr2_home_death_input();return;}
  if(key>='1' && key<='7'){
   tr2_quick_weapon(quick_weapon_items[key-'1']);return;
  }
  int shortcut=key==VK_F5 || key==VK_F6;
  if(shortcut || game_match(13,key) || key==VK_ESCAPE){
   if(shortcut && (tr2_level_world()->cinematic_active || tr2_level_finished() || (key==VK_F5 && !current_level)))return;
   scan_slots();if(key==VK_F6 && !slots_available)return;
   open_inventory_ring(shortcut?OPTION_RING:MAIN_RING);
   if(shortcut)passport_shortcut=key;
  }
  return;
 }
 if(item_busy())return;
 if(title_page==4 && control_capture>=0){
  if(key==VK_ESCAPE)control_capture=-1;
  else if(controls_mode){if(!tps_layout && control_valid(key)){tps_bind(control_capture,key,0);control_capture=-1;settings_save();menu_sound(111);}}
  else if(!control_layout && controls_bind(control_capture,key)){control_capture=-1;menu_sound(111);}
  memset(home_keys,0,sizeof home_keys);return;
 }
 unsigned nav=tr2_menu_action(key);
 int left=nav==TOMB_RING_LEFT,right=nav==TOMB_RING_RIGHT,up=nav==TOMB_MENU_UP,down=nav==TOMB_MENU_DOWN,confirm=nav==TOMB_RING_SELECT;
 if(death_passport){
  if(title_choice==2 && left && slots_available){title_choice=0;menu_sound(115);}
  else if(title_choice==2 && confirm){title_page=0;return_frame=29;return_item=1;ring_exit=2;menu_sound(111);}
  return;
 }
 if(new_game_page){new_game_input(nav==TOMB_RING_BACK,up,down,right-left,confirm);return;}
 if(nav==TOMB_RING_BACK){if(title_page){return_frame=title_page==1 && title_choice==2?29:0;title_page=0;return_item=1;ring_held_key=0;menu_sound(112);}else if(home_session){ring_exit=4;ring_held_key=0;menu_sound(112);}return;}
 if(!title_page){
  if(home_session && !lock_ring && (up || down)){
   int next=game_ring==MAIN_RING?(up?KEY_RING:OPTION_RING):((game_ring==KEY_RING && down) || (game_ring==OPTION_RING && up)?MAIN_RING:game_ring);
   if(next!=game_ring && (next!=KEY_RING || owned_count[1])){ring_memory[game_ring]=title_selection;ring_target=next;ring_switch=1;switch_pitch=up?1:-1;ring_held_key=0;menu_sound(112);return;}
  }
  if(left || right){if(ring_count()<2)return;title_selection=(title_selection+(right?ring_count()-1:1))%ring_count();turn_ticks=24;turning=1;ring_held_key=key;menu_sound(108);}
  else if(confirm && !title_disabled(ring_id(title_selection))){title_choice=0;title_page=ring_id(title_selection)==153?7:ring_id(title_selection)==121?8:home_session && game_ring!=OPTION_RING?9:title_selection==0?1:title_selection==1?4:title_selection==4?(home_session?CHEATS_PAGE:5):3;if(title_page==4)controls_mode=home_session?tr2_shooter.mode:0;if(title_page==CHEATS_PAGE){ingame_cheats=0;title_choice=-1;}menu_sound(ring_selection_sound(ring_id(title_selection)));}
 }else if(title_page==1){
  if((left || up) && title_choice>0){title_choice--;menu_sound(115);}else if((right || down) && title_choice<2){title_choice++;menu_sound(115);}
  else if(confirm && title_choice==0){if(!home_session && gold_available()){campaign_load=1;campaign_cursor=campaign_selected;new_game_page=CAMPAIGN;}else open_slots(0);}
  else if(confirm && title_choice==1 && home_session && current_level>0)open_slots(1);
  else if(confirm && title_choice==1 && !home_session && default_level()>=0){memset(starting_weapons,0,sizeof starting_weapons);selected_options=0;gameplay_row=start_cheats=0;enhancement_row=-1;selected_level=default_level();campaign_load=0;campaign_cursor=selected_mode=0;new_game_page=CAMPAIGN;menu_sound(111);}
  else if(confirm && title_choice==2){title_page=0;return_frame=29;return_item=1;ring_exit=2;menu_sound(111);}
 }else if(title_page==8){
  if(confirm){title_page=0;return_item=1;menu_sound(112);}
  else {const Tr2AssaultScores *scores=tr2_home_scores();int count=0;while(count<10 && scores->times[count])count++;if(up && title_choice>0)title_choice--;if(down && title_choice+7<count)title_choice++;}
 }else if(title_page==CHEATS_PAGE){
  int can_skip=current_level || tr2_home_campaign_exit();
  if(up || down){
   title_choice=clamp(title_choice+down-up,-1,ingame_cheats==2?FUN_COUNT-1:ingame_cheats==1?CHEAT_COUNT+7:ENHANCEMENT_COUNT-1);
   if(ingame_cheats==1 && !can_skip && title_choice==0)title_choice=down?1:-1;
  }
  if(title_choice<0){if(left || right || confirm){ingame_cheats=(ingame_cheats+(left?2:1))%3;menu_sound(108);}return;}
  if(ingame_cheats==2){
   if(left || right || confirm){
    const Tr2World *w=tr2_level_world();w->level->custom.options^=fun_bits[title_choice];
    tr2_no_enemies_apply(w->level,w->level->world);
    launch_options=w->level->custom.options;menu_sound(108);
   }
  }else if(!ingame_cheats){
   if(left || right || confirm){
    const Tr2World *w=tr2_level_world();unsigned bit=enhancement_bits[title_choice];
    w->level->custom.options^=bit;
    if(bit==TR2_CONSISTENT_WEAPONS && (w->level->custom.options&bit)){
     int gun=w->combat->last_weapon;w->level->custom.last_drawn=gun>=1 && gun<=7?gun:0;
    }
    launch_options=w->level->custom.options;menu_sound(108);
   }
  }else if(title_choice>=1 && title_choice<=CHEAT_COUNT){
   if(left || right || confirm){
    const Tr2World *w=tr2_level_world();cheat_change(&w->level->custom.options,title_choice-1,left);
    if(cheat_bits[title_choice-1]==TR2_INFINITE_AMMO)w->combat->harpoon_reload&=1;
    inventory_refresh();
    if(tr2_invincible(w->level,w->lara))tr2_extinguish(w->level->world);
    launch_options=w->level->custom.options;menu_sound(108);
   }
  }else if(confirm && title_choice>CHEAT_COUNT){tr2_level_give(tr2_weapon_items[title_choice-CHEAT_COUNT-1]);inventory_refresh();menu_sound(114);}
  else if(confirm && can_skip){title_page=0;return_item=1;ring_exit=CLOSE_FOR_SKIP;ring_held_key=0;menu_sound(111);}
 }else if(title_page==5){
  if(confirm){memset(launch_weapons,0,sizeof launch_weapons);launch_options=0;launch_mode=0;launch_level=0;launch_campaign_home=0;title_page=0;return_item=1;ring_exit=3;ring_held_key=0;menu_sound(111);}
 }else if(title_page==7){
  int count=home_session?10:14;
  if(up || down){title_choice=(title_choice+(down?1:count-1))%count;menu_sound(108);}
  if(left || right){
   int choice=title_choice+(home_session?1:0);
   if(choice==0){
    int preset=source_preset<0?0:(source_preset+(right?1:2))%3;
    source_preset=preset;
    for(int i=0;i<3;i++)if(!source_change(i,source_preset_value(preset,i))){source_preset=-1;break;}
   }else if(choice==1)visual_preset_apply(visual_preset<0?0:(visual_preset+(right?1:2))%3);
   else if(choice>=11){int category=choice-11;if(source_mask[category]==3 && !(campaign_selected && !category)){source_preset=-1;source_change(category,source_selected[category]^1);}}
   else if(choice==8){visual_preset=-1;title_inventory_background=!title_inventory_background;}
   else if(choice==10){visual_preset=-1;title_texture_effects=!title_texture_effects;tr2_home_texture_effects(title_texture_effects);}
   else if(choice==9){visual_preset=-1;title_gun_flare_style=!title_gun_flare_style;tr2_home_gun_flare_style(title_gun_flare_style);}
   else{
    visual_preset=-1;
    if(choice==7){title_water_style=(title_water_style+(right?1:2))%3;tr2_home_water_style(title_water_style);}
    else if(choice==6){title_draw_distance=(title_draw_distance+(right?1:DRAW_DISTANCE_COUNT-1))%DRAW_DISTANCE_COUNT;tr2_home_draw_distance(title_draw_distance);}
    else if(choice==5){title_filtering=!title_filtering;filtering_apply();}
    else if(choice==4)title_framerate=(title_framerate+(right?1:2))%3;
    else if(choice==3){title_force43=!title_force43;tr2_home_force43(title_force43);}
    else{title_resolution=(title_resolution+(right?1:3))%4;tr2_home_resolution(title_resolution);}
   }
   settings_save();menu_sound(108);
  }
 }else if(title_page==3){
  if(up || down){title_choice=1-title_choice;menu_sound(108);}
  if(left || right){int *value=title_choice?&title_effects:&title_music;*value=clamp(*value+(right?1:-1),0,10);if(home_session)tr2_audio_volume(title_music,title_effects);settings_save();menu_sound(108);}
 }else if(title_page==4){
  if(title_choice<0 && (left || right)){controls_mode=!controls_mode;return;}
  if(controls_mode){
   if(up || down)title_choice=clamp(title_choice+down-up,-1,tps_rows()-1);
   if(title_choice==tps_rows()-1){
    if(confirm){
     tps_aim[tps_layout]=tps_layout;
     if(tps_layout){
      memcpy(tps_pad_keys,tps_pad_defaults,sizeof tps_pad_keys);
      tps_vibration=1;tps_sensitivity=50;tps_invert=0;tps_move_deadzone=18;tps_look_deadzone=15;
     }else memcpy(tps_keys,tps_key_defaults,sizeof tps_keys);
     settings_save();
    }
    return;
   }
   if(title_choice==0 && (left || right || confirm))tps_layout=!tps_layout;
   else if(title_choice==1 && (left || right || confirm))tps_aim[tps_layout]=!tps_aim[tps_layout];
   else if(title_choice>=2 && title_choice<(tps_layout?14:12) && confirm){control_capture=(tps_layout?tps_pad_rows:tps_key_rows)[title_choice-2];control_pad_blocked|=control_pad_raw;control_pad_held=0;}
   else if(tps_layout && title_choice>=14 && (left || right || confirm)){
    int *values[]={&tps_vibration,&tps_sensitivity,&tps_invert,&tps_move_deadzone,&tps_look_deadzone},row=title_choice-14;
    if(row==0 || row==2)*values[row]=!*values[row];else *values[row]=clamp(*values[row]+(left?-5:5),row==1?5:0,row>=3?95:100);
   }settings_save();return;
  }
  if(up && title_choice> -1)title_choice--;if(down && title_choice<control_rows()-1)title_choice++;
  if(title_choice==control_rows()-1){
   if(confirm){
    if(control_layout){memcpy(control_pad_keys,control_pad_defaults,sizeof control_pad_keys);control_vibration=1;}
    else memcpy(control_keys,control_defaults,sizeof control_keys);
    settings_save();
   }
   return;
  }
  if(title_choice==0 && (left || right || confirm)){control_layout=!control_layout;settings_save();}
  else if(control_layout && title_choice==15 && (left || right || confirm)){control_vibration=!control_vibration;if(!control_vibration)control_pad_silence();settings_save();}
  else if(confirm && title_choice>0){control_capture=title_choice-1;control_pad_blocked|=control_pad_raw;control_pad_held=0;}
 }
}
static double inventory_time_fraction;
static int inventory_health_visible(void){
 if(!home_session || game_ring!=MAIN_RING || campaign_screen!=PLAY || new_game_page ||
    ring_open!=1 || turning || ring_switch || ring_exit || ring_held_key ||
    (title_page && title_page!=9))return 0;
 int id=ring_id(title_selection);return id==171 || id==172;
}
static void menu_tick(double dt){
 if(inventory_health_visible())inventory_health_ticks=fmod(inventory_health_ticks+dt*30,12.0);
 if(home_session && !home_playing && title_inventory_background)
  inventory_background_ticks=fmod(inventory_background_ticks+dt*30,65536.0);
 /* DisplayInventory (422611) counts elapsed time on campaign levels,
    including time spent on passport pages. Level zero is Lara's Home. */
 if(home_session && !home_playing && current_level>0 && !pending_transition &&
    (campaign_screen==PLAY || campaign_screen==LOAD_SLOTS || campaign_screen==SAVE_SLOTS)){
  inventory_time_fraction+=dt*30;
  int ticks=(int)inventory_time_fraction;
  tr2_level_world()->inventory->ticks+=ticks;
  inventory_time_fraction-=ticks;
 }
 if(campaign_screen!=PLAY)return;
 ring_fraction+=dt*60;
 while(ring_fraction>=1 && running){ring_fraction-=1;remember_ring();
  /* DisplayInventory calls SOUND_EndScene (422605) every frame. The
     stopwatch page renews cue 113 (44fe10); putting it away stops renewal. */
  if(home_session){
   tr2_audio_tick_loops();
   if(title_page==8 && page_ready() && !return_item && !ring_exit)menu_sound(113);
  }
  if(ring_switch){
   ring_open=fmax(0,ring_open-1.0/24);
   if(ring_open<1e-8){ring_open=0;}
   if(ring_open==0){game_ring=ring_target;title_selection=ring_memory[game_ring];title_angle=title_selection*2*PI/ring_count();ring_switch=0;switch_pitch=-switch_pitch;}
   continue;
  }
  if(!return_item && (ring_exit==1 || ring_exit==4 || ring_exit==5 || ring_exit==6 || ring_exit==7 || ring_exit==CLOSE_FOR_SKIP)){
   ring_open=fmax(0,ring_open-1.0/32);if(ring_open<=0){
    if(ring_exit==1 && !home_session){return_to_selector=1;running=0;}
    else if(ring_exit==CLOSE_FOR_SKIP){tr2_level_skip();pending_transition=2;}
    else pending_transition=ring_exit==7?4:ring_exit==6?1:ring_exit==4?2:3;
    break;
   }continue;
  }
  ring_open=fmin(1,ring_open+1.0/(switch_pitch?24:32));
  if(ring_open>1-1e-8)ring_open=1;
  if(ring_open==1)switch_pitch=0;
  /* Death inventory (mode 5) selects the passport once the option ring opens. */
  if((death_passport || passport_shortcut) && ring_open==1 && !title_page && !return_item && !ring_exit){
   title_page=1;title_choice=death_passport?(slots_available?0:2):passport_shortcut==VK_F5;menu_sound(111);
  }
  int count=ring_count();
  double delta=remainder(title_selection*2*PI/count-title_angle,2*PI);
  if(count>1 && !turn_ticks && ring_held_key && !title_page && !return_item && !ring_exit && ring_open==1){int direction=(tr2_menu_action(ring_held_key)==TOMB_RING_LEFT)?1:-1;title_selection=(title_selection+direction+count)%count;delta=direction*2*PI/count;turn_ticks=24;menu_sound(108);}
  if(turn_ticks){turn_ticks--;title_angle+=turn_ticks?copysign((65536/count/24)*(2*PI/65536),delta):delta;}
  turning=turn_ticks!=0;
  for(int i=0;i<count;i++){int id=ring_id(i),selected=i==title_selection,inspect=selected && title_page;const MenuDescriptor *d=menu_descriptor(id);RingItem *item=ring_items+id;
   int frame=inspect?(id==133?page_frame():d->open):0;
   /* 44eea9 confirms guns and medipacks without resetting the model frame. */
   if(selected && return_item && flare_pick && ((id>=157 && id<=163) || id==171 || id==172))frame=d->open;
   if(!inspect && id==133 && return_item){frame=return_frame;if(item->frame==frame){item->closed=1;item->display_frame=0;item->frame=frame=return_frame=0;}}
   move_item(item,d,selected,inspect,frame,turning);
   if(passport_shortcut && selected && page_ready()){
    int saving=passport_shortcut==VK_F5;passport_shortcut=0;open_slots(saving);return;
   }
   if(death_passport && title_page==1 && !title_choice && page_ready()){open_slots(0);return;}
   if(selected && title_page==9 && page_ready()){title_page=0;return_item=flare_pick=1;}
   if(selected && !inspect && !item->lift && item->frame==frame){return_item=0;if(flare_pick){int pickup=ring_pickup(title_selection);flare_pick=0;
    if(pickup<142 || pickup>148){pending_inventory_use=pickup;ring_exit=4;}}if(ring_exit==2)ring_exit=home_session?5:1;else if(ring_exit==3)ring_exit=6;}
  }
 }
}
