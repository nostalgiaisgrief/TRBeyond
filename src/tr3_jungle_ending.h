/* Owned tombpc.dat: Jungle -> CUT1/music64; Temple -> CUT2/music69.
   Both use angle16384, then statistics and carried inventory. */
static int home_enter(void){
 char path[MAX_PATH],error[200];if(!asset_path(path,campaign_levels[start_level].file))return 0;
 Tr3Level *next=tr3_load(path,error,sizeof error);Tr3Home initial;
 if(!next || !tr3_home_init(&initial,next) || !tr3_home_enable_world(&initial)){tr3_free(next);return 0;}
 if(start_level==1)tr3_home_start_jungle(&initial);
 /* ModifyStartInfo 461a60 gives a fresh later-level record pistols/1000
    ammunition. Normal progression replaces this with the carried inventory. */
 if(start_level==2 || start_level==3){Tr3Carry fresh={.pistols=1,.gun=1};tr3_home_restore_carry(&initial,&fresh,start_level);}
 if(carry_pending){tr3_home_restore_carry(&initial,&ending_carry,start_level);carry_pending=0;}
 return home_install(next,initial);
}
static void ending_stats(void){
 /* CUT1 lacks the inventory font. Reload gameplay resources for the requester
    without advancing gameplay or changing the saved completion snapshot. */
 if(!home_enter()){home_phase=HOME_FAILED;return;}
 home_phase=HOME_STATISTICS;ending_released=0;
 char path[MAX_PATH];if(asset_path(path,campaign_levels[start_level].picture))loading_picture=load_picture_texture(path);
 if(music){SDL_DestroyAudioStream(music);music=NULL;}SDL_free(music_pcm);music_pcm=NULL;music_size=0;
}
static void home_finish(void){
 if(start_level!=1 && start_level!=2){if(start_level==0)home_records_save();int audio=play_audio;tr3_title_end();if(!tr3_title_begin(audio))home_phase=HOME_FAILED;return;}
 tr3_home_statistics(&home,&ending_statistics);tr3_home_carry(&home,&ending_carry);
 char path[MAX_PATH],error[200]={0};Tr3Home initial;
 if(!asset_path(path,start_level==2?"cuts/CUT2.TR2":"cuts/CUT1.TR2")){home_phase=HOME_FAILED;return;}
 Tr3Level *next=tr3_load(path,error,sizeof error);
 if(!next || !tr3_home_cinematic_init(&initial,next,16384)){tr3_free(next);fprintf(stderr,"TR3 ending: unable to load CUT%d: %s\n",start_level,error);home_phase=HOME_FAILED;return;}
 if(!home_install(next,initial)){home_phase=HOME_FAILED;return;}
 home_phase=HOME_CINEMATIC;cinematic_frame=cinematic_half=0;ending_released=0;
 tr3_home_cinematic_step(&home,cinematic_frame++,cinematic_lens);
 if(play_audio){play_wad(start_level==2?69:64);music_loop=0;}
}
static void ending_tick(unsigned buttons){
 unsigned accept=buttons&(TOMB_RING_SELECT|TOMB_RING_BACK);if(!accept)ending_released=1;
 if(home_phase==HOME_CINEMATIC){
  if(ending_released && accept){ending_stats();return;}
  if((cinematic_half^=1)){
   if(!tr3_home_cinematic_step(&home,cinematic_frame++,cinematic_lens)){ending_stats();return;}
   visual_tick++;home_hair_update();home_audio_step();
  }
 }else if(ending_released && (buttons&TOMB_RING_SELECT)){
  if(start_level+1>=campaign_count){int audio=play_audio;tr3_title_end();tr3_title_begin(audio);return;}
  start_level++;carry_pending=1;char path[MAX_PATH];glDeleteTextures(1,&loading_picture);loading_picture=0;
  if(asset_path(path,campaign_levels[start_level].picture))loading_picture=load_picture_texture(path);
  loading_clock=loading_presented=0;loading_clock_reset=1;home_phase=loading_picture?HOME_LOAD_FADE_IN:HOME_FAILED;c_block_all();
 }
}
static void ending_draw(void){
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
 if(loading_picture){glBindTexture(GL_TEXTURE_2D,loading_picture);glColor3f(1,1,1);glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(0,0);glTexCoord2f(1,0);glVertex2i(640,0);glTexCoord2f(1,1);glVertex2i(640,480);glTexCoord2f(0,1);glVertex2i(0,480);glEnd();}
 /* 43a220/439370: seven 18-pixel rows, bottom offset -32, no panel
    when the end-level caller supplies requester background=0. */
 home_menu_text(campaign_levels[start_level].name,284,0);
 unsigned t=ending_statistics.ticks/30,secrets=0;for(int i=0;i<8;i++)secrets+=(ending_statistics.secrets>>i)&1;
 const char *labels[]={"Time Taken","Secrets Found","Kills","Ammo Used","Hits","Health Packs Used","Distance Travelled"};
 char values[7][40];
 snprintf(values[0],sizeof values[0],"%02u:%02u:%02u",t/3600,t/60%60,t%60);
 snprintf(values[1],sizeof values[1],"%u of %u",secrets,start_level==2?4u:6u);
 snprintf(values[2],sizeof values[2],"%u",ending_statistics.kills);
 snprintf(values[3],sizeof values[3],"%u",ending_statistics.shots);
 snprintf(values[4],sizeof values[4],"%u",ending_statistics.hits);
 snprintf(values[5],sizeof values[5],"%u%s",ending_statistics.medipacks/2,ending_statistics.medipacks&1?".5":".0");
 unsigned metres=(unsigned)(((uint64_t)ending_statistics.distance*0x93459be7u)>>40);
 if(metres<1000)snprintf(values[6],sizeof values[6],"%um",metres);else snprintf(values[6],sizeof values[6],"%u.%02ukm",metres/1000,metres%100);
 for(int i=0;i<7;i++){c_text_at(176,312+i*18,labels[i],0);c_text_at(464-tr3_menu_text_width(values[i]),312+i*18,values[i],0);}
}
