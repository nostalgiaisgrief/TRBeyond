static void begin_level_flow(int index){
 tr2_home_level_name(level_names[index],5.0);
 inventory_time_fraction=0;
 tr2_level_sunset(entry_sunset[index]);
 death_passport=0;current_level=index;flow_cursor=flow_after_level[index];flow_track=level_music[index];flow_angle=0x4000;flow_advance=0;
 campaign_screen=PLAY;home_session=home_playing=1;game_paused=0;ring_exit=0;
 tr2_audio_volume(title_music,title_effects);tr2_audio_level_music(level_music[index]);
}
static GLuint loading_picture;
static LARGE_INTEGER loading_started;
static int loading_begin(int index){
 if(!campaign_ps1() || combined_gold(index))return 1;
 if(index<0 || index>=(int)level_count || !picture_load(loading_pictures[index],&loading_picture))return 0;
 intro_active=2;intro_skip=0;QueryPerformanceCounter(&loading_started);
 media_picture(loading_picture,4,3);SwapBuffers(host->dc);return 1;
}
static void loading_end(void){
 if(!loading_picture)return;
 LARGE_INTEGER now,frequency;QueryPerformanceFrequency(&frequency);
 while(running){
  pump();QueryPerformanceCounter(&now);
  if((double)(now.QuadPart-loading_started.QuadPart)/frequency.QuadPart>=3.0)break;
  media_picture(loading_picture,4,3);SwapBuffers(host->dc);
  MsgWaitForMultipleObjectsEx(0,NULL,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 }
 glDeleteTextures(1,&loading_picture);loading_picture=0;intro_active=intro_skip=0;
 memset(home_keys,0,sizeof home_keys);pad_previous=~0u;
}
static int start_campaign_level(int index,int carry,int campaign_home){
 int movie=level_movie[index];
 if(movie>=0){
  tr2_audio_stop_music();
  if(!movie_play(flow_movies[movie],movie_test))return 0;
  if(!running)return 1;
 }
 memset(home_keys,0,sizeof home_keys);
 if(!loading_begin(index))return 0;
 if(!carry)tr2_shooter.mode=launch_mode;
 int loaded=tr2_level_start(level_root(index),level_files[index],native_level(index),entry_flags[index],entry_item[index],entry_extra[index],campaign_home,carry,launch_options,launch_weapons);loading_end();if(!loaded)return 0;
 memset(launch_weapons,0,sizeof launch_weapons);
 tr2_level_rewards(rewards[index]);begin_level_flow(index);if(launch_options&TR2_AUTOSAVE)write_autosave();return 1;
}
static int return_to_title(void){
 tr2_home_close();home_session=home_playing=current_level=0;campaign_screen=PLAY;scan_slots();menu_reset();
 return audio_open() && audio_title((int)title_track);
}
/* Resume the same script after gameplay, a cinematic, or a statistics screen.
   COMPLETE selects the following campaign entry only when this script reaches END. */
static int resume_level_flow(void){
 while(running){
  switch(flow_words[flow_cursor++]){
   case FLOW_TRACK:flow_track=flow_words[flow_cursor++];break;
   case FLOW_ANGLE:flow_angle=flow_words[flow_cursor++];break;
   case FLOW_MOVIE:
    tr2_audio_stop_music();
    if(!movie_play(flow_movies[flow_words[flow_cursor++]],movie_test))return 0;
    break;
   case FLOW_CUT:{
    int cut=flow_words[flow_cursor++];tr2_level_cut_angle(flow_angle);
    if(!tr2_level_open(asset_root,cut_files[cut],-1))return 0;
    campaign_screen=CUTSCENE;home_playing=1;tr2_audio_volume(title_music,title_effects);tr2_audio_cut_music(flow_track);return 1;
   }
   case FLOW_RESULTS:
    flow_advance=1;
    if(launch_options&TR2_SKIP_STATS)break;
    open_level_results();return 1;
   case FLOW_FINALE:
    flow_advance=0;tr2_audio_cut_music(52);
    if(!credits_present())return 0;
    if(launch_options&TR2_SKIP_STATS)break;
    if(running){home_playing=0;campaign_screen=FINAL_RESULTS;menu_reset();}return 1;
   case FLOW_END:
    if(combined() && current_level==HOME_SWEET_HOME){
     launch_mode=tr2_shooter.mode;
     return start_campaign_level(VEGAS,0,0);
    }
    if(flow_advance && current_level+1<(int)level_count)return start_campaign_level(current_level+1,1,0);
    return return_to_title();
   default:return 0;
  }
 }
 return 1;
}
static int home_transition(void){
 int transition=pending_transition;pending_transition=0;if(!transition)return 1;
 /* The world was paused. Continue its tick and use the current held inputs. */
 if(transition==2){
  ring_held_key=0;home_playing=1;ring_exit=0;tr2_audio_inventory(0);
  if(pending_inventory_use>=0){tr2_level_use(pending_inventory_use,lock_ring);pending_inventory_use=-1;}
  return 1;
 }
 memset(home_keys,0,sizeof home_keys);pad_previous=0;ring_held_key=0;
 if(transition==4){
  int restart=slot_cursor==RESTART_SLOT;
  int index=restart?current_level:slot_levels[slot_cursor];
  int loaded=0;
  if(index>=0 && index<(int)level_count && loading_begin(index)){
   if(restart){
    loaded=tr2_level_restart(level_root(index),level_files[index],native_level(index),entry_extra[index]);
    if(loaded)tr2_level_rewards(rewards[index]);
   }else{
    char path[MAX_PATH];slot_path(path,slot_cursor);
    loaded=tr2_level_restore(level_root(index),level_files[index],native_level(index),path);
   }
   loading_end();
  }
  if(!loaded){slot_error=1;
   ring_exit=0;ring_open=1;title_page=1;title_choice=0;campaign_screen=LOAD_SLOTS;
   RingItem *passport=ring_items+133;
   passport->lift=16;passport->frame=14;passport->display_frame=14;
   passport->yaw=menu_descriptor(133)->yaw;passport->closed=passport->lowering=0;
   ring_history=0;
   return 1;}
  launch_options=tr2_level_world()->level->custom.options;audio_close();begin_level_flow(index);
  if(!restart)tr2_home_level_name(level_names[index],0);return 1;
 }
 if(transition==5){
  /* Tomb2.exe 44C70D..44C712 stops samples and CD audio before gameflow resumes. */
  tr2_audio_stop_effects();
  tr2_audio_stop_music();
  tr2_level_remember();
  return resume_level_flow();
 }
 if(transition==6)return resume_level_flow();
 if(transition==1){
  int index=launch_level,from_home=launch_campaign_home;launch_level=launch_campaign_home=0;audio_close();
  if(campaign_screen==HOME_RESULTS){tr2_home_close();home_session=home_playing=0;campaign_screen=PLAY;}
  if(start_campaign_level(index,0,from_home))return 1;
  level_available[index]=0;if(!index)home_available=0;return return_to_title();
 }
 return return_to_title();
}
