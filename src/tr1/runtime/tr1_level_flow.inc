static int load_game_level(int next_number,int carry,const char *saved) {
    tr1_lightning_reset();
    crystal_pending=-1;crystal_held=0;level_start_save=0;
    xr.reset=1;
    free(cinematic_pixels);cinematic_pixels=NULL;
    if(next_number<0 || next_number>=LEVEL_CHOICE_COUNT)return 0;
    char path[MAX_PATH],error[256]={0};game_level_path(path,next_number);
    if(custom_campaign_id)custom_log_error(custom_campaign_id,"Loading Game/level.phd");
    TombLevel *next=tomb_level_load(path,error,sizeof error);TombVisual *view=NULL;
    if(next)next->music_edition=music_source()==0?2:1;
    TombObjects world={0};TombPlaytest player;TombLaraStart spawn;TombScreenRect *rects=NULL;
    if(!next || !(view=tomb_visual_load(next,error,sizeof error)) || !tomb_lara_start(next,&spawn) ||
       !(rects=calloc(next->room_count,sizeof *rects)) || !tomb_objects_init_session(&world,next,view,menu_session) ||
       !tomb_playtest_init(&player,next,sine_table,view)) {
        tomb_objects_free(&world);free(rects);tomb_visual_free(view);tomb_level_free(next);
        if(custom_campaign_id){custom_log_error(custom_campaign_id,*error?error:"Failed to initialise level objects, spawn or player");MessageBoxA(NULL,"Could not play this level. See its Custom folder for import.log.","Custom Levels",MB_ICONERROR);return 0;}
        MessageBoxA(NULL,"Could not load the next level. Check that its converted level file is installed.","Next level",MB_ICONERROR);return 0;
    }
    TombFollowCamera saved_camera={0};TombInventory saved_baseline={0};
    player.objects=&world;player.movement_only=next_number!=0;
    if(next_number==0){player.inventory.counts[0]=0;player.inventory.ammo[0]=0;}
    if(saved && !tomb_save_read(saved,next_number,&player,&world,&saved_camera,&saved_baseline)){
        tomb_objects_free(&world);free(rects);tomb_visual_free(view);tomb_level_free(next);strcpy(menu_error,"Could not load this save");return 0;
    }
    uint32_t carried_options=carry?(play.gameplay_options&~TOMB_START_WEAPON_FLAGS):0;
    int carried_mode=carry?play.shooter.mode:0;
    int carried_weapon=play.weapon_type,carried_sidearm=play.sidearm_type;
    TombInventory carried=carry?play.inventory:player.inventory;carried.pickups=carried.ticks=0;carried.pickup_ticks=0;carried.last_pickup=-1;memset(carried.quest,0,sizeof carried.quest);carried.counts[8]=0;carried.chosen=-1;
    if(next_number==13 && carry && !saved)tomb_inventory_confiscate(&carried);
    audio_stop();tomb_sound_output_close(ring_sound_output);ring_sound_output=NULL;tomb_sound_output_close(sound_output);sound_output=NULL;tomb_sound_bank_free(&sound_bank);
    glDeleteTextures((GLsizei)visual->tile_count,font_tiles);free(font_tiles);
    glDeleteTextures((GLsizei)(visual->tile_count*2+2),tiles);free(tiles);free(room_rects);
    tomb_objects_free(&objects);tomb_visual_free(visual);tomb_level_free(level);
    level=next;visual=view;objects=world;play=player;start=spawn;room_rects=rects;
    /* init installs callbacks pointing at the player itself, so rebuild after moving. */
    tomb_playtest_init(&play,level,sine_table,visual);play.objects=&objects;play.movement_only=1;
    if(saved){
        /* Re-read only after all level resources are ready. Callback pointers
           remain those installed at the final address by init above. */
        if(!tomb_save_read(saved,next_number,&play,&objects,&saved_camera,&saved_baseline)){running=0;return 0;}
        camera=saved_camera;level_inventory=saved_baseline;
        /* Saved current_track is trigger history, not a playback request.
           Speech has no saved playback position/completion state. Mark the
           restored speech as already handled without restarting its sample;
           retain current_track and one-shot masks to avoid retriggering it. */
        int restored_track=next_number?objects.progress->music.current_track:play.gym.current_track;
        if(music_source()==0 || tomb_music_source(restored_track)==-3)playing_track=restored_track;
        if(music_source()==0){requested_music_track=restored_track;playing_music_serial=next_number?objects.progress->music.audio_serial:play.gym.audio_serial;}
    }else{play.inventory=carried;level_inventory=carried;play.gameplay_options=carried_options;tomb_enemies_configure(&objects,(carried_options&TOMB_NO_ENEMIES)!=0);tomb_shooter_start(&play,carried_mode);
        if(carried_options&TOMB_CONSISTENT_WEAPONS){
            int slot=carried_weapon==4?1:carried_weapon==2?2:carried_weapon==3?3:0;
            if(play.inventory.counts[slot])play.weapon_type=play.requested_weapon=carried_weapon;
            slot=carried_sidearm==2?2:carried_sidearm==3?3:0;
            if(play.inventory.counts[slot])play.sidearm_type=carried_sidearm;
        }
    }
    tomb_pickups_replace_owned(&objects,&play.inventory);
    home_from_level_select=0;cutscene_seen=0;water_particles_reset();
    detail_notice_time=0;
    level_name_time=saved?0:5.0;
    level_number=next_number;if(campaign_selected!=CAMPAIGN_COMBINED)campaign_selected=next_number>=UB_FIRST_LEVEL;caves=next_number!=0;play.movement_only=caves;play.objects=caves?&objects:NULL;
    /* Every load must rebase tracking to the new spawn/save. New Game used to
       do this alone, leaving completion transitions in the previous world. */
    tomb_vr_reset(&vr,&play);xr.panel_open=0;
    title_mode=death_menu=slot_menu=options_ring=new_game_menu=0;
    inventory_open=inventory_stats=inventory_selected=draw_requested=paused=0;
    render_reset();
    if(!saved){camera.ready=0;render_reset();objects.progress->music.current_track=music_source()==0?0:tomb_music_level_track(next_number);}
    camera_bounce=0;pose_mode=0;orbit=0;distance=1536;camera_hold=elapsed=accumulator=0;
    if(!make_tiles()){running=0;return 0;}
    sound_failed=0;if(tomb_sound_bank_load(&sound_bank,level)){tomb_sound_init(&sound_mixer,&sound_bank);sound_output=tomb_sound_output_open(&sound_mixer);
            tomb_sound_init(&ring_sound_mixer,&sound_bank);ring_sound_output=tomb_sound_output_open(&ring_sound_mixer);}
    if(!sound_output || !ring_sound_output)sound_failed=1;if(!saved)update_camera(1.0/30);
    if(!saved && !front_test && !transition_test && !menu_session){
        const char *movie=next_number==0?"MANSION":next_number==1?"SNOW":next_number==5?"LIFT":next_number==10?"VISION":next_number==13?"CANYON":next_number==14?"PYRAMID":NULL;
        if(movie)play_movie(movie,0);
    }autosave_reset(!saved);if(custom_campaign_id)custom_log_error(custom_campaign_id,"Entered gameplay");return 1;
}
static void open_save_passport(int crystal,int between_levels){
    inventory_begin();
    crystal_pending=crystal;level_start_save=between_levels;
    inventory_keys=inventory_key_only=0;options_ring=1;
    tomb_ring_init_options(&inventory_ring,2);ring_previous=inventory_ring;
    passport_shortcut=2;passport_save=1;accumulator=0;
}
static int enter_next_level(int number){
    if(!load_game_level(number,1,NULL))return 0;
    if((play.gameplay_options&TOMB_SAVE_CRYSTALS) && !coop_mode)open_save_passport(-1,1);
    return 1;
}
static int load_next_level(void){
 if(custom_campaign_id){frontend_title();return 1;}
 if(campaign_selected==CAMPAIGN_COMBINED && level_number>0){
  if(level_number==15)return enter_next_level(18);
  if(level_number==19){if(!front_test && !transition_test)play_movie("END",0);return enter_next_level(16);}
  if(level_number==17){if(!front_test && !transition_test)play_ending(0);frontend_title();return 1;}
  if(level_number>=UB_FIRST_LEVEL)return enter_next_level(level_number+1);
 }
 if(level_number>=UB_FIRST_LEVEL){
  if(level_number<UB_LAST_LEVEL)return enter_next_level(level_number+1);
  if(!front_test && !transition_test)play_ending(0);
  frontend_title();return 1;
 }
 if(level_number==13 && !front_test && !transition_test)play_cutscene_sequence(0,3);if(level_number==15 && !front_test && !transition_test)play_ending(0);if(level_number<1 || level_number+1>=UB_FIRST_LEVEL){frontend_title();return 1;}return enter_next_level(level_number+1);
}
/* Menu effects have their own output so pausing world audio cannot mute them.
   DOS passes a null position and environment 2 for these SoundEffect calls. */
