int tr2_menu_run(const Tr2MenuHost *platform,int argc,char **argv){
 host=platform;int test=0,home_test=0,direct_home=0,skip=0,page=0,source_smoke=0,preset_test=0,gold_test=0;const char *shot=NULL;
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr2/tr2_menu_args.inc"
#endif
 for(int i=1;i<argc;i++){if(!strcmp(argv[i],"--tr2-home")){direct_home=1;skip=1;}else if(!strcmp(argv[i],"--tr2-no-intro"))skip=1;else if(!strcmp(argv[i],"--capture") && i+1<argc)shot=argv[++i];else if(!strcmp(argv[i],"--tr2-page") && i+1<argc)page=atoi(argv[++i]);}
 sources_load();if(!title_init() || !flow_read()){title_close();return 1;}settings_load();menu_reset();home_session=home_playing=pending_transition=0;
 movie_test=test || home_test || gold_test;if(test){char path[MAX_PATH];slot_path(path,0);DeleteFileA(path);remembered_slot=0;}campaign_screen=PLAY;current_level=0;scan_slots();launch_level=launch_campaign_home=0;launch_options=0;
 for(int index=0;index<(int)level_count;index++){
  level_available[index]=1;int movie=level_movie[index];const char *files[]={level_files[index],"sine.bin","atan.bin",movie>=0?flow_movies[movie]:NULL};
  for(int i=0;i<4 && files[i];i++){FILE *f=asset_open(files[i]);if(f)fclose(f);else level_available[index]=0;}
 }
 home_available=level_available[0];
 /* Tests never write to the user's configuration. */
 char saved_config[MAX_PATH];memcpy(saved_config,config_path,sizeof saved_config);if(test || home_test || preset_test || gold_test || source_test_override>=0)config_path[0]=0;tr2_home_score_path(config_path);
 raw_mouse_register(host->window);
 LONG_PTR previous=SetWindowLongPtrA(host->window,GWLP_WNDPROC,(LONG_PTR)title_window);RECT rect;GetClientRect(host->window,&rect);width=rect.right;height=rect.bottom;
 int ok=1;
 /* Off removes only the application cap; desktop presentation stays synced,
    including the disclaimer and movies that precede the main loop. */
 if(test)tomb_presentation_sync(0);
 int synced=tomb_presentation_sync(1);
 fprintf(stderr,"TR2B V-sync requested: on; reported active: %s\n",synced?"yes":"no");
 if(test && !synced)ok=0;
 if((!skip && !shot) || (shot && page==6))ok=legal_present(test,shot);
 if(ok && !skip && !shot)for(unsigned i=0;i<intro_count && running;i++)if(!movie_play(flow_movies[intro_movies[i]],test)){ok=0;break;}
 if(ok && running){ok=audio_open() && audio_title((int)title_track);}
#ifdef TOMB_BUILD_TESTS
 if(ok && preset_test){ok=preset_test==3?selector_return_test():preset_test==2?original_controls_test():presets_test();running=0;}
 if(ok && test){ok=menu_self_test();fprintf(stderr,"TR2 menu state, disabled options, passport exit, audio and %u intro movies: %s\n",intro_count,ok?"PASS":"FAIL");}
#endif
 if(ok && (home_test || direct_home)){
  menu_settle();title_key(VK_RIGHT);menu_settle();title_key(VK_RETURN);menu_settle();
  ok=title_page==5 && page_ready();if(ok){title_key(VK_RETURN);menu_settle();ok=pending_transition==1 && home_transition() && home_playing && tr2_home_at_start();}
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr2/tr2_menu_session_test.inc"
  else
#endif
  if(ok && shot){tr2_home_render(width,height);ok=capture_image(shot);}
 }
#ifdef TOMB_BUILD_TESTS
#include "../../../tests/tr2/tr2_source_smoke.inc"
#endif
 if(ok && shot && page!=6 && !home_test && !direct_home && !source_smoke && !gold_test){menu_settle();if(page){title_selection=page==3?3:page==4?1:page==5?4:page==7?2:0;title_angle=title_selection*2*PI/TITLE_ITEMS;if(page!=7){title_key(VK_RETURN);menu_settle();if(page==2){title_key(VK_RIGHT);menu_settle();}}}title_render();ok=capture_image(shot);}
 LARGE_INTEGER frequency,previous_time,now,last_present={0};QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&previous_time);int active=1,timer_resolution=0;
 while(ok && running && !shot && !test && !home_test && !preset_test && !gold_test){
  int focused=pump();QueryPerformanceCounter(&now);double dt=(double)(now.QuadPart-previous_time.QuadPart)/frequency.QuadPart;previous_time=now;
  if(focused!=active && home_session)tr2_home_interpolation_reset();
  if(focused!=active && audio_device){if(focused)waveOutRestart(audio_device);else waveOutPause(audio_device);}active=focused;
  if(home_session)tr2_audio_pause(!focused || game_paused);
  /* Sleep(1) otherwise rounds to the coarse Windows timer interval and
     undershoots the requested rate. Release the request when uncapped/idle. */
  if(focused && title_framerate && !timer_resolution)timer_resolution=timeBeginPeriod(1)==TIMERR_NOERROR;
  else if((!focused || !title_framerate) && timer_resolution){timeEndPeriod(1);timer_resolution=0;}
  if(focused){
   if(home_playing){
    if(!game_paused){
     const Tr2World *before=tr2_level_world();int health=before->lara->control.health,falling=before->lara->control.flags&8,speed=before->lara->fall_speed,shots=before->combat->shots;
     if(campaign_screen==PLAY)tr2_home_level_name_tick(dt);
     tr2_home_update(fmin(dt,.1),home_input());
     if(control_pad && (tr2_shooter.mode?tps_vibration:control_vibration) && campaign_screen==PLAY){const Tr2World *after=tr2_level_world();
      if(after->lara->control.health<health || (falling && !(after->lara->control.flags&8) && speed>100))SDL_RumbleGamepad(control_pad,40000,24000,180);
      else if(after->combat->shots!=shots)SDL_RumbleGamepad(control_pad,12000,28000,75);
     }
     campaign_events();ok=home_transition();
    }
    if(home_playing){tr2_home_render(width,height);if(game_paused){
     menu_pause_advance(&tr2_fade,dt);menu_pause_dim(&tr2_fade);
     if(!tr2_fade.resuming){
      int cw=width,ch=height;tomb_render_fit43(&cw,&ch);glViewport((width-cw)/2,(height-ch)/2,cw,ch);
      menu_flat();title_text(456,"PAUSED",0);glViewport(0,0,width,height);
     }
    }}else title_render();
   }
   else{menu_tick(fmin(dt,.1));ok=home_transition();audio_pump();if(home_session){tr2_audio_volume(title_music,title_effects);tr2_audio_pump();}if(home_playing)tr2_home_render(width,height);else title_render();}
   tomb_frame_limit_wait(last_present,title_framerate,tomb_presentation_sync(1));
   SwapBuffers(host->dc);menu_pause_presented(&tr2_fade,&game_paused);QueryPerformanceCounter(&last_present);
  }
  if(!focused){last_present.QuadPart=0;MsgWaitForMultipleObjectsEx(0,NULL,50,QS_ALLINPUT,MWMO_INPUTAVAILABLE);}
 }
 if(timer_resolution)timeEndPeriod(1);
 if(test || home_test || preset_test || gold_test || source_test_override>=0)memcpy(config_path,saved_config,sizeof config_path);source_test_override=-1;
 fprintf(stderr,"TR2 GL status: %u\n",(unsigned)glGetError());ClipCursor(NULL);control_pad_close();game_paused=0;tr2_home_close();home_session=home_playing=0;audio_close();title_close();SetWindowLongPtrA(host->window,GWLP_WNDPROC,previous);host=NULL;return !ok?1:return_to_selector && !test && !home_test && !preset_test && !shot?TR2_MENU_RETURN_TO_SELECTOR:0;
}
