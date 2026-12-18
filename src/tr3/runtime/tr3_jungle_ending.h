/* Ending filenames, music and angles are read from the owned tombpc.dat. */
static int home_enter(void){
 char path[MAX_PATH],error[200];if(!asset_path(path,campaign_levels[start_level].file))return 0;
 Tr3Level *next=tr3_load(path,error,sizeof error);Tr3Home initial;
 if(!next || !tr3_home_init(&initial,next) || !tr3_home_enable_world(&initial)){tr3_free(next);return 0;}
 if(start_level==1)tr3_home_start_jungle(&initial);
 /* ModifyStartInfo 461a60 gives a fresh later-level record pistols/1000
    ammunition. Normal progression replaces this with the carried inventory. */
 if(carry_pending || (start_level>=2 && start_level<campaign_count)){
  Tr3Carry gear=carry_pending?ending_carry:(Tr3Carry){.pistols=1,.gun=1};
  if(campaign_levels[start_level].remove_weapons){gear.pistols=gear.gun=0;memset(gear.owned,0,sizeof gear.owned);}
  if(campaign_levels[start_level].remove_ammo){memset(gear.ammo,0,sizeof gear.ammo);memset(gear.boxes,0,sizeof gear.boxes);gear.flares=gear.large=0;gear.small=1;}
  tr3_home_restore_carry(&initial,&gear,start_level);
 }
 if(carry_pending){tr3_home_set_regions(&initial,ending_regions);carry_pending=0;}
 tr3_home_set_start_music(&initial,campaign_levels[start_level].music);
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
static void globe_enter(void);
static void home_finish(void){
 if(start_level<1 || start_level>20){if(start_level==0)home_records_save();int audio=play_audio;tr3_title_end();if(!tr3_title_begin(audio))home_phase=HOME_FAILED;return;}
 tr3_home_statistics(&home,&ending_statistics);tr3_home_carry(&home,&ending_carry);
 ending_regions=tr3_home_regions(&home);
 /* STPAUL's owned suffix is statistics (6), END (9), without a movie. */
 if(start_level==20){ending_stats();return;}
 if(start_level==19){clear_home_sound();if(music){SDL_DestroyAudioStream(music);music=NULL;}SDL_free(music_pcm);music_pcm=NULL;music_size=0;home_phase=HOME_END_MOVIE;c_block_all();if(!startup_open_movie(START_ENDGAME))credits_begin();return;}
 if(start_level==4){
  ending_regions|=32;clear_home_sound();if(music){SDL_DestroyAudioStream(music);music=NULL;}SDL_free(music_pcm);music_pcm=NULL;music_size=0;
  home_phase=HOME_END_MOVIE;c_block_all();if(!startup_open_movie(START_SAIL))ending_stats();return;
 }
 /* TRIBOSS has statistics/end, with no movie. Statistics 483da2 marks
    South Pacific complete (0x40), then returns to world selection. */
 if(start_level==8 || start_level==12 || start_level==15){ending_regions|=start_level==15?256:start_level==12?128:64;ending_stats();return;}
 /* Owned QUADCHAS and RAPIDS sequences: statistics/end, no cinematic. */
 if(start_level==3 || start_level==7 || start_level==17){ending_stats();return;}
 char path[MAX_PATH],error[200]={0};Tr3Home initial;
 if(!asset_path(path,campaign_levels[start_level].ending_file)){home_phase=HOME_FAILED;return;}
 Tr3Level *next=tr3_load(path,error,sizeof error);
 if(!next || !tr3_home_cinematic_init(&initial,next,campaign_levels[start_level].ending_angle)){tr3_free(next);fprintf(stderr,"TR3 ending: unable to load %s: %s\n",campaign_levels[start_level].ending_file,error);home_phase=HOME_FAILED;return;}
 if(!home_install(next,initial)){home_phase=HOME_FAILED;return;}
 home_phase=HOME_CINEMATIC;cinematic_frame=cinematic_half=0;ending_released=0;
 tr3_home_cinematic_step(&home,cinematic_frame++,cinematic_lens);
 if(play_audio){play_wad(campaign_levels[start_level].ending_music);music_loop=0;}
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
  if(start_level==19 && ending_statistics.secrets<58){int audio=play_audio;tr3_title_end();tr3_title_begin(audio);return;}
  if(start_level==4 || start_level==8 || start_level==12 || start_level==15){globe_enter();return;}
  if(start_level+1>=campaign_count){int audio=play_audio;tr3_title_end();tr3_title_begin(audio);return;}
  start_level++;carry_pending=1;char path[MAX_PATH];glDeleteTextures(1,&loading_picture);loading_picture=0;
  if(asset_path(path,campaign_levels[start_level].picture))loading_picture=load_picture_texture(path);
  loading_clock=loading_presented=0;loading_clock_reset=1;home_phase=loading_picture?HOME_LOAD_FADE_IN:HOME_FAILED;c_block_all();
 }
}
static unsigned ending_total_kills,ending_total_medipacks;
static void ending_totals(void){
 Tr3Statistics total={0};ending_total_kills=ending_total_medipacks=0;
 for(int i=1;i<=19;i++){const Tr3Statistics *s=ending_carry.history+i;total.ticks+=s->ticks;total.shots+=s->shots;total.hits+=s->hits;total.distance+=s->distance;ending_total_kills+=s->kills;ending_total_medipacks+=s->medipacks;for(int k=0;k<8;k++)total.secrets+=(s->secrets>>k)&1;}
 ending_statistics=total;
}
static void ending_draw(void){
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.1f);
 if(loading_picture){glBindTexture(GL_TEXTURE_2D,loading_picture);glColor3f(1,1,1);glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(0,0);glTexCoord2f(1,0);glVertex2i(640,0);glTexCoord2f(1,1);glVertex2i(640,480);glTexCoord2f(0,1);glVertex2i(0,480);glEnd();}
 /* 43a220/439370: seven 18-pixel rows, bottom offset -32, no panel
    when the end-level caller supplies requester background=0. */
 home_menu_text(start_level==19?"Game Statistics":campaign_levels[start_level].name,284,0);
 unsigned t=ending_statistics.ticks/30,secrets=0;for(int i=0;i<8;i++)secrets+=(ending_statistics.secrets>>i)&1;
 if(start_level==19)secrets=ending_statistics.secrets;
 const char *labels[]={"Time Taken","Secrets Found","Kills","Ammo Used","Hits","Health Packs Used","Distance Travelled"};
 char values[7][40];
 snprintf(values[0],sizeof values[0],"%02u:%02u:%02u",t/3600,t/60%60,t%60);
 snprintf(values[1],sizeof values[1],"%u of %u",secrets,start_level==19?59u:start_level==20?0u:start_level==9 || start_level==10?5u:start_level==8 || start_level==12?1u:start_level==11?6u:(start_level>=5 && start_level<=7) || (start_level==13 || start_level==14 || start_level==15 || start_level==16 || start_level==17 || start_level==18)?3u:start_level==4?0u:start_level==3?5u:start_level==2?4u:6u);
 snprintf(values[2],sizeof values[2],"%u",start_level==19?ending_total_kills:ending_statistics.kills);
 snprintf(values[3],sizeof values[3],"%u",ending_statistics.shots);
 snprintf(values[4],sizeof values[4],"%u",ending_statistics.hits);
 unsigned packs=start_level==19?ending_total_medipacks:ending_statistics.medipacks;
 snprintf(values[5],sizeof values[5],"%u%s",packs/2,packs&1?".5":".0");
 unsigned metres=(unsigned)(((uint64_t)ending_statistics.distance*0x93459be7u)>>40);
 if(metres<1000)snprintf(values[6],sizeof values[6],"%um",metres);else snprintf(values[6],sizeof values[6],"%u.%02ukm",metres/1000,metres%100);
 for(int i=0;i<7;i++){c_text_at(176,312+i*18,labels[i],0);c_text_at(464-tr3_menu_text_width(values[i]),312+i*18,values[i],0);}
}
#include "../ui/tr3_world_selection.h"

/* GameComplete 4842f0: ten owned pictures, 32 presented-frame fades,
   unskippable Wait(300,0), music 121, then THEEND2 behind game statistics. */
static int credits_page,credits_frame,credits_hold,credits_stage;
static void credits_load(void){char name[80],path[MAX_PATH];if(credits_page==0)strcpy(name,"pix/THEEND.BMP");else snprintf(name,sizeof name,"pix/CREDIT%02d.BMP",credits_page);glDeleteTextures(1,&loading_picture);loading_picture=asset_path(path,name)?load_picture_texture(path):0;credits_frame=credits_hold=credits_stage=0;}
static void credits_begin(void){credits_page=0;credits_load();home_phase=HOME_CREDITS;if(play_audio){play_wad(121);music_loop=0;}}
static void credits_tick(void){if(credits_stage==1 && ++credits_hold>=300){credits_stage=2;credits_frame=0;}}
static void credits_draw(int width,int height){
 glViewport(0,0,width,height);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();glEnable(GL_TEXTURE_2D);
 int brightness=(credits_stage==0 || credits_stage==3)?credits_frame*8:credits_stage==2?255-credits_frame*8:255;if(brightness<0)brightness=0;if(brightness>255)brightness=255;glColor3ub(brightness,brightness,brightness);glBindTexture(GL_TEXTURE_2D,loading_picture);glBegin(GL_QUADS);glTexCoord2i(0,0);glVertex2i(-1,-1);glTexCoord2i(1,0);glVertex2i(1,-1);glTexCoord2i(1,1);glVertex2i(1,1);glTexCoord2i(0,1);glVertex2i(-1,1);glEnd();
 if(credits_stage!=1 && ++credits_frame>32){if(!credits_stage){credits_stage=1;credits_hold=0;}else if(credits_stage!=3 && ++credits_page<10)credits_load();else if(credits_stage!=3){char path[MAX_PATH];glDeleteTextures(1,&loading_picture);loading_picture=asset_path(path,"pix/THEEND2.BMP")?load_picture_texture(path):0;credits_stage=3;credits_frame=0;}else{
  ending_totals();
  home_phase=HOME_STATISTICS;ending_released=0;
 }}
}
