#include "../../shared/ui/save_slots.h"
typedef struct {
 Tr3Hair hair;Tr3Spark sparks[192];Tr3Ripple ripples[16];Tr3Splash splashes[4];
 int light_phase[1024],fire_fx[1024],cooldown,half_tick,music_loop,music_skip;
 unsigned spark_cursor,visual_tick,music_track;
 Tr3RainDrop rain[256];int rain_room;
 Tr3RainDrop snow[256];int snow_room;
 Tr3Footprint footprints[32];unsigned footprint_cursor;
 Tr3RainDrop debris[256];int debris_room;
} Tr3SaveVisual;
static int save_cursor,save_first,save_error,save_levels[TOMB_MANUAL_SLOTS];
static char save_test_directory[MAX_PATH];
static void save_path(char path[MAX_PATH],int slot,int create){
 char dir[MAX_PATH];if(save_test_directory[0])snprintf(dir,sizeof dir,"%s",save_test_directory);
 else{snprintf(dir,sizeof dir,"%s",tr3_config_path);char *p=strstr(dir,"/Config/TR3/");if(!p)p=strstr(dir,"\\Config\\TR3\\");if(p)*p=0;else strcpy(dir,".");size_t n=strlen(dir);snprintf(dir+n,sizeof dir-n,"/Saves/TR3");}
 if(create){for(char *p=dir;*p;p++)if((*p=='/' || *p=='\\') && p>dir+2){char c=*p;*p=0;CreateDirectoryA(dir,NULL);*p=c;}CreateDirectoryA(dir,NULL);}
 tomb_manual_slot_path(path,MAX_PATH,dir,slot,"sav");
}
static void save_scan(void){save_available=0;for(int i=0;i<TOMB_MANUAL_SLOTS;i++){char path[MAX_PATH];save_path(path,i,0);int n=tr3_save_info(path);save_levels[i]=n>=0 && n<campaign_count?n:-1;if(save_levels[i]>=0)save_available=1;}}
static void save_open(int saving){
 if(saving && (home_phase<HOME_PLAY || home.health<=0 || tr3_home_completed(&home)))return;
 save_scan();save_screen=saving?1:2;save_error=0;save_first=save_cursor>=10?save_cursor-9:0;c_block_all();
}
static int save_write_slot(int slot){
 Tr3SaveVisual v={0};v.hair=home_hair;memcpy(v.sparks,home_sparks,sizeof v.sparks);memcpy(v.ripples,home_ripples,sizeof v.ripples);memcpy(v.splashes,home_splashes,sizeof v.splashes);memcpy(v.light_phase,home_light_phase,sizeof v.light_phase);memcpy(v.fire_fx,home_fire_fx,sizeof v.fire_fx);
 v.cooldown=home_splash_cooldown;v.spark_cursor=home_spark_cursor;v.visual_tick=visual_tick;v.half_tick=home_test_half_tick;v.music_track=music_track;v.music_loop=music_loop;
 memcpy(v.rain,home_rain,sizeof v.rain);v.rain_room=home_rain_room;
 memcpy(v.snow,home_snow,sizeof v.snow);v.snow_room=home_snow_room;
 memcpy(v.footprints,home_footprints,sizeof v.footprints);v.footprint_cursor=home_footprint_cursor;
 memcpy(v.debris,home_water_debris,sizeof v.debris);v.debris_room=home_debris_room;
 if(music && music_size>0){int queued=SDL_GetAudioStreamQueued(music);if(queued>=0)v.music_skip=(music_size-queued%music_size)%music_size;}
 char path[MAX_PATH];save_path(path,slot,1);return tr3_save_write(path,start_level,&home,&v,sizeof v);
}
static int save_load_slot(int slot){
 char path[MAX_PATH],asset[MAX_PATH],error[200];save_path(path,slot,0);int index=tr3_save_info(path);if(index<0 || index>=campaign_count || !asset_path(asset,campaign_levels[index].file))return 0;
 Tr3Level *next=tr3_load(asset,error,sizeof error);Tr3Home initial;Tr3SaveVisual v={0};
 if(!next || !tr3_home_init(&initial,next) || !tr3_home_enable_world(&initial)){tr3_free(next);return 0;}
 if(!tr3_save_load(path,index,&initial,&v,sizeof v) && !tr3_save_load(path,index,&initial,&v,offsetof(Tr3SaveVisual,footprints))){tr3_free(next);return 0;}
 /* Validation completes on a fresh level before replacing the current game. */
 start_level=index;save_installing=1;int ok=home_install(next,initial);save_installing=0;if(!ok){home_phase=HOME_FAILED;return 0;}
 home_hair=v.hair;memcpy(home_sparks,v.sparks,sizeof v.sparks);memcpy(home_ripples,v.ripples,sizeof v.ripples);memcpy(home_splashes,v.splashes,sizeof v.splashes);memcpy(home_light_phase,v.light_phase,sizeof v.light_phase);memcpy(home_fire_fx,v.fire_fx,sizeof v.fire_fx);
 home_splash_cooldown=v.cooldown;home_spark_cursor=v.spark_cursor;visual_tick=v.visual_tick;home_test_half_tick=v.half_tick;
 memcpy(home_rain,v.rain,sizeof home_rain);home_rain_room=v.rain_room;
 memcpy(home_snow,v.snow,sizeof home_snow);home_snow_room=v.snow_room;
 memcpy(home_footprints,v.footprints,sizeof home_footprints);home_footprint_cursor=v.footprint_cursor&31;
 memcpy(home_water_debris,v.debris,sizeof home_water_debris);home_debris_room=v.debris_room;
 if(!detail_ps1_effects)home_ps1_effects_clear();
 if(play_audio && v.music_track>1 && v.music_track<128){play_wad(v.music_track);music_loop=v.music_loop;if(music && v.music_skip>=0 && v.music_skip<music_size){SDL_ClearAudioStream(music);SDL_PutAudioStreamData(music,music_pcm+v.music_skip,music_size-v.music_skip);}}
 ng_page=carry_pending=save_screen=inventory_selected=inventory_select_age=c_paused=0;home_phase=HOME_PLAY;c_block_all();return 1;
}
static void save_tick(unsigned buttons){
 if(buttons&TOMB_RING_BACK){save_screen=0;c_block_all();return;}
 if((buttons&16) && save_cursor>0)save_cursor--;
 if((buttons&32) && save_cursor+1<TOMB_MANUAL_SLOTS)save_cursor++;
 if(save_cursor<save_first)save_first=save_cursor;if(save_cursor>=save_first+10)save_first=save_cursor-9;
 if(!(buttons&TOMB_RING_SELECT))return;
 if(save_screen==1){if(save_write_slot(save_cursor)){save_available=1;save_screen=0;inventory_music(0);inventory_captured=0;home_phase=HOME_PLAY;inventory_selected=inventory_select_age=0;c_block_all();}else save_error=1;}
 else if(save_levels[save_cursor]>=0){if(!save_load_slot(save_cursor))save_error=1;}
}
static void save_draw(void){
 glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 MenuList list=menu_list(TOMB_MANUAL_SLOTS,save_cursor,&save_first);
 home_menu_panel(380,list.height,list.top+15);home_menu_panel(376,20,list.top+17);
 home_menu_text(save_screen==1?"Save Game":"Load Game",list.top+18,0);
 for(int j=0;j<list.visible;j++){
  int slot=list.first+j,y=menu_row(list,j);
  if(slot==save_cursor)home_menu_panel(360,16,y);
  if(save_levels[slot]<0){
   char text[40];snprintf(text,sizeof text,"- EMPTY SLOT %d -",slot+1);home_menu_text(text,y,0);
  }else{
   const char *name=campaign_levels[save_levels[slot]].name;
   int width=tr3_menu_text_width(name),right=490-tr3_menu_text_width("OG"),space=right-158;
   glPushMatrix();glTranslatef(150,0,0);if(width>space)glScalef((float)space/width,1,1);
   c_text_at(0,y,name,0);glPopMatrix();c_text_at(right,y,"OG",0);
  }
 }
 if(list.first)home_menu_text("[",menu_arrow_up(list),0);
 if(list.first+list.visible<TOMB_MANUAL_SLOTS)home_menu_text("]",menu_arrow_down(list),0);
 if(save_error)home_menu_text(save_screen==1?"Unable to save game":"Unable to load game",478,0);
}
