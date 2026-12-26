#include "../../shared/ui/menu_layout.h"
static int tr1_level_first,tr1_slot_first,tr1_control_first;
#include "../../shared/controls/shooter_common.h"
#include "../../shared/ui/new_game_options.h"
#include "../custom/preview_custom.h"
#include "../../shared/ui/detail_options.h"
/* Keep the shared source label indices while inserting effects after Water Style. */
enum { TR1_EXTRA_EFFECTS=12 };
static int frontend_detail_rows(void){return title_mode?13:9;}
static int frontend_detail_setting(int row){
 int index=row+(title_mode?0:1);
 return index==9?TR1_EXTRA_EFFECTS:index>9?index-1:index;
}
static void frontend_detail_notice(int row){
 const char *names[]={"","Resolution","Force 4:3","Framerate Limit","Colour Depth","Texture Filtering","Draw Distance","Water Style"};
 const char *value=row==1?(settings_detail==2?"Full":settings_detail==1?"DOS High":settings_detail==3?"PS1":"DOS Low"):
  row==2?(settings_force43?"On":"Off"):
  row==3?(settings_framerate==0?"Off":settings_framerate==1?"60":"30"):
  row==4?(settings_full_colour?"Full Colour":"256 Colours"):
  row==5?(settings_texture_filtering?"On":"Off"):
  row==6?draw_distance_names[settings_draw_distance]:visual_style_names[settings_water_style];
 snprintf(detail_notice,sizeof detail_notice,"%s: %s",names[row],value);
}
static void frontend_detail_cycle(int row,int forward){
    if(row==1){static const int next[4]={3,0,1,2},previous[4]={1,2,3,0};settings_detail=forward?next[settings_detail]:previous[settings_detail];}
    else if(row==2)settings_force43=!settings_force43;
    else if(row==3)settings_framerate=(settings_framerate+(forward?1:2))%3;
    else if(row==4){settings_full_colour=!settings_full_colour;if(!settings_full_colour)settings_texture_filtering=0;}
    else if(row==5){settings_texture_filtering=!settings_texture_filtering;if(settings_texture_filtering)settings_full_colour=1;}
    else if(row==6)settings_draw_distance=(settings_draw_distance+(forward?1:DRAW_DISTANCE_COUNT-1))%DRAW_DISTANCE_COUNT;
    else if(row==7){static const int next[4]={3,2,0,1},previous[4]={2,3,1,0};settings_water_style=forward?next[settings_water_style]:previous[settings_water_style];}

 settings_match_visual_preset();
}
/* Win32/GL adapter for the original option ring and passport.
   Included after font/ring helpers; all gameplay remains in the C runtime. */
static GLuint ub_backdrop,custom_backdrop;
static int backdrop_custom_id;
static void frontend_free(void){
 glDeleteTextures(1,&custom_backdrop);custom_backdrop=0;backdrop_custom_id=0;
 glDeleteTextures(1,&ub_backdrop);ub_backdrop=0;
 if(title_visual){glDeleteTextures((GLsizei)(title_visual->tile_count*2+2),title_tiles);glDeleteTextures((GLsizei)title_visual->tile_count,title_font_tiles);}
 free(title_tiles);free(title_font_tiles);tomb_visual_free(title_visual);tomb_level_free(title_level);glDeleteTextures(1,&title_backdrop);
}
static int frontend_assets(void){
 if(title_visual)return 1;
 char path[MAX_PATH],error[256];asset_path(path,"TITLE.PHD");
 title_level=tomb_level_load(path,error,sizeof error);if(!title_level)return 0;
 title_visual=tomb_visual_load(title_level,error,sizeof error);if(!title_visual)return 0;
 TombLevel *saved_level=level;TombVisual *saved_visual=visual;GLuint *saved_tiles=tiles,*saved_font=font_tiles;
 level=title_level;visual=title_visual;int ok=make_tiles();title_tiles=tiles;title_font_tiles=font_tiles;
 level=saved_level;visual=saved_visual;tiles=saved_tiles;font_tiles=saved_font;if(!ok)return 0;
 asset_path(path,"TITLEH.PCX");unsigned char *rgb=tomb_picture_load(path);if(!rgb)return 0;
 glGenTextures(1,&title_backdrop);glBindTexture(GL_TEXTURE_2D,title_backdrop);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1024,512,0,GL_RGB,GL_UNSIGNED_BYTE,rgb);free(rgb);return 1;
}
static void frontend_backdrop(void){
 int setup=(new_game_menu>=1 && new_game_menu<=3) || new_game_menu==5 || (new_game_menu==COOP_WAIT_PAGE && menu_role==1);
 int campaign=new_game_menu==4?new_game_row:setup && !new_game_custom_id?campaign_selected:CAMPAIGN_TR;
 int ub=campaign==CAMPAIGN_UB,combined=campaign==CAMPAIGN_COMBINED;
 int entry_id=setup?new_game_custom_id:0;
 if((new_game_menu==CUSTOM_DETAILS || new_game_menu==CUSTOM_DESCRIPTION) && custom_installed[custom_row])
  entry_id=custom_id(custom_entry(custom_row));
 if(entry_id!=backdrop_custom_id){
  glDeleteTextures(1,&custom_backdrop);custom_backdrop=0;backdrop_custom_id=entry_id;
  if(entry_id){
   char path[MAX_PATH];custom_path(path,entry_id,"Game/title.pcx");
   unsigned char *rgb=tomb_picture_load(path);
   if(rgb){glGenTextures(1,&custom_backdrop);glBindTexture(GL_TEXTURE_2D,custom_backdrop);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1024,512,0,GL_RGB,GL_UNSIGNED_BYTE,rgb);free(rgb);}
  }
 }
 if((ub || combined) && !ub_backdrop){
  char path[MAX_PATH];ub_path(path,"DATA/TITLEH.PCX");unsigned char *rgb=tomb_picture_load(path);
  if(rgb){glGenTextures(1,&ub_backdrop);glBindTexture(GL_TEXTURE_2D,ub_backdrop);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1024,512,0,GL_RGB,GL_UNSIGNED_BYTE,rgb);free(rgb);}
 }
 glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glBindTexture(GL_TEXTURE_2D,custom_backdrop?custom_backdrop:ub && ub_backdrop?ub_backdrop:title_backdrop);glColor3f(1,1,1);
 double left=(width-height*4.0/3)/2,right=(width+height*4.0/3)/2;
 int split=combined && ub_backdrop;
 for(int part=0;part<(split?2:1);part++){
  double top=split?part*height/2.0:0,bottom=split?(part+1)*height/2.0:height;
  float v=split?240.f/512:480.f/512;
  if(split)glBindTexture(GL_TEXTURE_2D,part?ub_backdrop:title_backdrop);
  glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2d(left,top);glTexCoord2f(640.f/1024,0);glVertex2d(right,top);glTexCoord2f(640.f/1024,v);glVertex2d(right,bottom);glTexCoord2f(0,v);glVertex2d(left,bottom);glEnd();
 }
 glDisable(GL_TEXTURE_2D);
}
static const char *frontend_name(int id){switch(id){case 71:case 81:return "Game";case 73:return title_mode?"Lara's Home":"Customisation";case 95:return "Detail Levels";case 96:return "Sound";case 97:return "Controls";default:return tomb_inventory_level_name(level_number,id);}}
/* Title always offers Autosave; gameplay offers it only while enabled. */
static int frontend_save_blocked(void){return !title_mode && (play.gameplay_options&TOMB_SAVE_CRYSTALS) && crystal_pending<0 && !level_start_save;}
static int frontend_autosave_visible(int page){return page==0 && save_levels[16]>=0 && (title_mode || ((play.gameplay_options&TOMB_AUTOSAVE) && !(play.gameplay_options&TOMB_SAVE_CRYSTALS)));}
static int frontend_slot_count(int page){return TOMB_MANUAL_SLOTS+!!frontend_autosave_visible(page);}
static int frontend_slot(int page,int row){return frontend_autosave_visible(page)?(row==0?16:row-1):row;}
static int slot_memory_ready,slot_remembered,slot_manual;
static int save_modes[17];
static void refresh_slots(void){
 char path[MAX_PATH];FILETIME newest={0};int latest=0;
 for(int i=0;i<17;i++){
  save_path(path,i);save_modes[i]=-1;save_levels[i]=tomb_save_info(path,save_modes+i);
  if(save_levels[i]>=LEVEL_CHOICE_COUNT || (save_levels[i]>=0 && campaign_selected!=CAMPAIGN_COMBINED && (save_levels[i]>=UB_FIRST_LEVEL)!=campaign_selected))save_levels[i]=-1;
  if(!slot_memory_ready && i<16 && save_levels[i]>=0){
   WIN32_FILE_ATTRIBUTE_DATA data;
   if(GetFileAttributesExA(path,GetFileExInfoStandard,&data) && CompareFileTime(&data.ftLastWriteTime,&newest)>0){newest=data.ftLastWriteTime;latest=i;}
  }
 }
 /* Existing saves have no DOS sequence counter; write time supplies the same
    newest-save ordering without changing their format. Scan only on startup. */
 if(!slot_memory_ready){slot_remembered=slot_manual=latest;slot_memory_ready=1;}
}
static void frontend_remember_slot(int page){
 slot_remembered=frontend_slot(page,slot_current);
 if(slot_remembered<16)slot_manual=slot_remembered;
}
static void frontend_open_slots(int page){
 if(page==1 && frontend_save_blocked())return;
 refresh_slots();int slot=slot_remembered;
 if(slot==16 && !frontend_autosave_visible(page))slot=slot_manual;
 slot_current=frontend_autosave_visible(page)?(slot==16?0:slot+1):slot;
 slot_menu=1;menu_error[0]=0;
}
static void frontend_title(void){
 custom_campaign_id=0;slot_memory_ready=0;
 xr.panel_open=0;
 audio_stop();title_mode=1;death_menu=0;play.quest_request=0;inventory_begin();options_ring=1;tomb_ring_init_options(&inventory_ring,1);inventory_sound();refresh_slots();
}
/* Completion follows the entry route; resetting Home preserves that route. */
static int frontend_home_complete(void){
 if(level_number!=0 || title_mode || !play.gym.complete)return 0;
 accumulator=0;
 if(home_from_level_select){int mode=play.shooter.mode;uint32_t options=play.gameplay_options&~TOMB_START_WEAPON_FLAGS;if(!load_game_level(1,0,NULL))frontend_title();else{tomb_gameplay_start(&play,options);tomb_shooter_start(&play,mode);level_inventory=play.inventory;}}
 else frontend_title();
 return 1;
}
/* Load the replacement title before discarding the previous source's menu.
   The next New Game/Load constructs a fresh world from the selected source. */
static int frontend_source_apply(void){
 if(source_pending==source_selected){if(music_selected!=music_pending)audio_stop();music_selected=music_pending;fmv_selected=fmv_pending;return 1;}
 int previous=source_selected;
 TombLevel *old_level=title_level;TombVisual *old_visual=title_visual;
 GLuint *old_tiles=title_tiles,*old_font=title_font_tiles,old_backdrop=title_backdrop;
 title_level=NULL;title_visual=NULL;title_tiles=title_font_tiles=NULL;title_backdrop=0;
 source_selected=source_pending;
 if(!frontend_assets()){
  frontend_free();title_level=old_level;title_visual=old_visual;title_tiles=old_tiles;title_font_tiles=old_font;title_backdrop=old_backdrop;
  source_selected=source_pending=previous;music_pending=music_selected;fmv_pending=fmv_selected;settings_source_preset=-1;strcpy(menu_error,"Could not load source");return 0;
 }
 if(old_visual){glDeleteTextures((GLsizei)(old_visual->tile_count*2+2),old_tiles);glDeleteTextures((GLsizei)old_visual->tile_count,old_font);}
 free(old_tiles);free(old_font);tomb_visual_free(old_visual);tomb_level_free(old_level);glDeleteTextures(1,&old_backdrop);
 audio_stop();music_selected=music_pending;fmv_selected=fmv_pending;slot_memory_ready=0;refresh_slots();return 1;
}
static void frontend_execute(int id){
 char path[MAX_PATH];int action=menu_action;menu_action=0;
 if(id==73){if(title_mode)load_game_level(0,0,NULL);else if(action==4){if(level_number==0)play.gym.complete=1;else objects.progress->complete=1;}return;}
 if(action==1){int slot=frontend_slot(0,slot_current);save_path(path,slot);if(!load_game_level(save_levels[slot],0,path)){inventory_begin();options_ring=1;tomb_ring_init_options(&inventory_ring,title_mode?1:2);}}
 else if(action==2){if(title_mode || (level_number==0 && !passport_save)){if(!load_game_level(new_game_level,0,NULL)){custom_campaign_id=0;inventory_begin();options_ring=1;tomb_ring_init_options(&inventory_ring,title_mode?1:2);}else {home_from_level_select=level_number==0;tomb_gameplay_start(&play,new_game_options);tomb_shooter_start(&play,new_game_mode);tomb_vr_reset(&vr,&play);if(new_game_mode!=TOMB_MODE_VR && xr.instance)xr_close();camera.ready=0;update_camera(1.0/30);level_inventory=play.inventory;tomb_pickups_replace_owned(&objects,&play.inventory);}}else{
   save_path(path,slot_current);
   int saved;
   if(level_start_save)saved=tomb_save_level_start_write(path,level_number,&play,&objects,&camera,&level_inventory);
   else if(crystal_pending>=0)saved=tomb_save_crystal_write(path,level_number,&play,&objects,&camera,&level_inventory,crystal_pending);
   else saved=tomb_save_write(path,level_number,&play,&objects,&camera,&level_inventory);
   crystal_pending=-1;
   if(saved)level_start_save=0;
   else{
    if(level_start_save)open_save_passport(-1,1);else inventory_begin();
    strcpy(menu_error,"Could not save game");
   }
  }}
 else if(action==3){if(title_mode){return_to_game_selection=1;running=0;}else frontend_title();}
 else level_start_save=0;
}
static int customise_page;
/* Actions: -1 cycles gun power, -2 skips the level, 1..4 grant weapons. */
typedef struct FrontendGameplayOption { const char *name; uint32_t bit; int action; } FrontendGameplayOption;
static const char *customise_pages[]={"ENHANCEMENTS","CHEATS","FUN STUFF"};
static const FrontendGameplayOption customise_quality[]={
 {"Saves",TOMB_SAVE_CRYSTALS,0},
 {"Autosave",TOMB_AUTOSAVE,0},{"Consistent Weapons",TOMB_CONSISTENT_WEAPONS,0},{"3D Pickups",TOMB_3D_PICKUPS,0},
 {"Show Level Name",TOMB_SHOW_LEVEL_NAME,0},{"Skip Stats Screen",TOMB_SKIP_STATS,0}};
static const FrontendGameplayOption customise_cheats_title[]={
 {"Invincibility",TOMB_INVINCIBLE,0},{"Infinite Ammo",TOMB_INFINITE_AMMO,0},{"Gun Power",0,-1},
 {"Start with Pistols",TOMB_START_PISTOLS,1},{"Start with Shotgun",TOMB_START_SHOTGUN,2},
 {"Start with Magnums",TOMB_START_MAGNUMS,3},{"Start with Uzis",TOMB_START_UZIS,4}};
static const FrontendGameplayOption customise_cheats_game[]={
 {"Skip Level",0,-2},{"Invincibility",TOMB_INVINCIBLE,0},{"Infinite Ammo",TOMB_INFINITE_AMMO,0},{"Gun Power",0,-1},
 {"Give Pistol",0,1},{"Give Shotgun",0,2},{"Give Magnums",0,3},{"Give Uzis",0,4}};
static const FrontendGameplayOption client_visual[]={{"3D Pickups",TOMB_3D_PICKUPS,0},{"Show Level Name",TOMB_SHOW_LEVEL_NAME,0}};
static const FrontendGameplayOption customise_fun[]={
 {"No Enemies",TOMB_NO_ENEMIES,0},{"Double-Tap Jump to Swim",TOMB_DOUBLE_JUMP_SWIM,0},
 {"Climb Anything in VR",TOMB_VR_CLIMB_ANYTHING,0}};
static const FrontendGameplayOption *frontend_gameplay_options(int starting,int *count){
 if(starting && menu_role==2){*count=2;return client_visual;}
 if(starting && menu_role==1 && customise_page==0){*count=3;return customise_quality+2;}
 if(starting && menu_role==1 && customise_page==2){*count=2;return customise_fun;}
 if(customise_page==0){*count=starting?6:5;return customise_quality+(starting?0:1);}
 if(customise_page==2){*count=(int)(sizeof customise_fun/sizeof *customise_fun);return customise_fun;}
 *count=starting?(int)(sizeof customise_cheats_title/sizeof *customise_cheats_title):8;return starting?customise_cheats_title:customise_cheats_game;
}
static void frontend_gun_power(uint32_t *options,unsigned input){
 *options=gun_power_cycle(*options,TOMB_GUN_POWER_SHIFT,(input&TOMB_RING_LEFT)!=0);
}
enum { PREF_DEFAULTS, PREF_QUALITY_OF_LIFE, PREF_CUSTOMISE, PREF_COUNT };
static void frontend_finish_preferences(void){
 if(menu_role==2){new_game_menu=COOP_ADDRESS_PAGE;address_selected=1;menu_error[0]=0;return;}
 if(!new_game_custom_id){new_game_menu=5;return;}
 if(menu_role==1){menu_coop_wait();return;}
 custom_campaign_id=new_game_custom_id;
 campaign_selected=CAMPAIGN_TR;new_game_menu=0;menu_action=2;
 tomb_ring_finish_item(&inventory_ring,71);
}
static void frontend_gameplay_input(int starting,int *row,unsigned input){
 int count;const FrontendGameplayOption *options=frontend_gameplay_options(starting,&count);
 if((input&16) && *row>=0)--*row;
 if((input&32) && *row<count-1+starting)++*row;
 if(*row<0){
  if(!(starting && menu_role==2) && (input&(TOMB_RING_LEFT|TOMB_RING_RIGHT)))customise_page=(customise_page+((input&TOMB_RING_RIGHT)?1:2))%3;
  return;
 }
 if(starting && *row==count){if(input&TOMB_RING_SELECT)frontend_finish_preferences();return;}
 if(!(input&(TOMB_RING_SELECT|TOMB_RING_LEFT|TOMB_RING_RIGHT)))return;
 const FrontendGameplayOption *o=options+*row;uint32_t *bits=starting?&new_game_options:&play.gameplay_options;
 if(o->action==-1)frontend_gun_power(bits,input);
 else if(starting && o->action>0){
  int slot=o->action-1;
  int choice=(tomb_start_weapon_choice(*bits,slot)+((input&TOMB_RING_LEFT)?2:1))%3;
  unsigned off=TOMB_START_OFF_BASE<<slot;
  *bits&=~(o->bit|off);
  if(choice==1)*bits|=o->bit;
  if(choice==2)*bits|=off;
 }else if(o->bit){
  if(o->bit==TOMB_AUTOSAVE && (*bits&TOMB_SAVE_CRYSTALS))return;
  *bits^=o->bit;
  if(!starting && o->bit==TOMB_DOUBLE_JUMP_SWIM && !(*bits&TOMB_DOUBLE_JUMP_SWIM)){play.swim_override=0;play.swim_tap_ticks=0;}
 }else if(!starting && (input&TOMB_RING_SELECT)){
  if(o->action==-2){menu_action=4;tomb_ring_finish_item(&inventory_ring,73);}
  else if(o->action>0){
   int gun=o->action-1;
   if(!gun)play.inventory.counts[0]=1;
   else {tomb_inventory_add(&play.inventory,play.inventory.counts[gun]?88+gun:84+gun);tomb_pickups_replace_owned(&objects,&play.inventory);}
   inventory_ring.sound=114;inventory_sound();
  }
 }
}
static const int frontend_binding_order[13]={0,1,2,3,4,5,6,7,8,9,11,10,12};
static int controls_binding_offset(void){return controls_page==1?2:1;}
static int controls_key_index(void){return controls_page?option_row-controls_binding_offset():frontend_binding_order[option_row-1];}
static int controls_count(void){return controls_page==3?2:1+(controls_page==1)+(pad_profiles[controls_page].enabled?1+pad_counts[controls_page]+(controls_page?5:1):1+(controls_page==2?10:controls_page?9:13));}
static int controls_aim_row(void){return controls_page==1 && option_row==1;}
static void controls_adjust(int direction){
 if(controls_page==3 || option_row==controls_count()-1)return;
 PadProfile *p=pad_profiles+controls_page;
 if(controls_aim_row()){tps_aim_methods[p->enabled]=!tps_aim_methods[p->enabled];return;}
 if(option_row==0){p->enabled=!p->enabled;pad_blocked|=pad_buttons;pad_stick_blocked=1;memset(held_keys,0,sizeof held_keys);draw_requested=0;return;}
 if(!p->enabled || option_row<pad_counts[controls_page]+controls_binding_offset())return;
 int row=option_row-pad_counts[controls_page]-controls_binding_offset();
 if(row==0)p->vibration=!p->vibration;
 if(row==1){p->sensitivity+=direction*5;if(p->sensitivity<1)p->sensitivity=1;if(p->sensitivity>100)p->sensitivity=100;}
 if(row==2)p->invert=!p->invert;
 if(row==3 || row==4){int *v=row==3?&p->move_deadzone:&p->look_deadzone;*v+=direction;if(*v<0)*v=0;if(*v>50)*v=50;}
 if(!p->vibration)pad_silence();
}
static int frontend_input(unsigned *input){
 TombRing *r=&inventory_ring;TombRingItem *i=r->items+r->current;
 if(passport_shortcut){
  if(r->motion.status==1 && !r->rotating)*input=TOMB_RING_SELECT;
  else if(r->motion.status==8 && r->ready){
   int frame=passport_shortcut==2?19:14;
   if(i->frame!=frame){i->goal=(int16_t)frame;i->direction=i->frame<frame?1:-1;r->ready=0;}
   else{frontend_open_slots(passport_shortcut==2?1:0);passport_shortcut=0;}
   *input=0;return 0;
  }else *input=0;
 }
 if(r->motion.status==1 && (*input&TOMB_RING_SELECT)){if(i->object==97)controls_page=title_mode?0:play.shooter.mode;option_row=(i->object==97 || (i->object==73 && !title_mode))?-1:0;if(i->object==73 && !title_mode)customise_page=0;}
 if(death_menu && r->motion.status==1 && !r->rotating){r->current=0;*input=TOMB_RING_SELECT;}
 if(r->motion.status!=8 || !r->ready)return 0;
 if(i->object==71){
  int page=(i->frame-i->open_frame)/5;
  if(new_game_menu && new_game_menu<4){
   if(new_game_menu==3){
    if(*input&TOMB_RING_BACK){new_game_menu=2;new_game_row=PREF_CUSTOMISE;}
    else frontend_gameplay_input(1,&new_game_row,*input);
    *input=0;return 0;
   }
   int rows=new_game_menu==1?(menu_role?1:4):PREF_COUNT;
   if(*input&16 && new_game_row>0)--new_game_row;
   if(*input&32 && new_game_row<rows-1)++new_game_row;
   if(*input&TOMB_RING_BACK){
    if(new_game_menu==2){new_game_menu=1;new_game_row=new_game_mode;}
    else if(new_game_custom_id){new_game_menu=CUSTOM_DETAILS;new_game_custom_id=0;}
    else{new_game_menu=4;new_game_row=campaign_selected;}
    menu_error[0]=0;
   }
   else if(*input&TOMB_RING_SELECT){
    if(new_game_menu==1){
     if(new_game_row==TOMB_MODE_VR && !xr_open()){snprintf(menu_error,sizeof menu_error,"%.95s",xr.error);}
     else{new_game_mode=new_game_row;new_game_menu=2;new_game_row=new_game_preference;menu_error[0]=0;}
    }
    else if(new_game_menu==2){
     new_game_preference=new_game_row;
     if(new_game_preference==PREF_CUSTOMISE){new_game_menu=3;new_game_row=-1;customise_page=0;}
     else{
      new_game_options=new_game_preference==PREF_QUALITY_OF_LIFE?
          TOMB_AUTOSAVE|TOMB_CONSISTENT_WEAPONS|TOMB_SHOW_LEVEL_NAME:0;
      if(menu_role==2)new_game_options&=COOP_VISUAL_OPTIONS;
      frontend_finish_preferences();
     }
    }
   }
   *input=0;return 0;
  }
  if(new_game_menu==COOP_WAIT_PAGE || new_game_menu==COOP_ADDRESS_PAGE){
   if(*input&TOMB_RING_BACK || (new_game_menu==COOP_WAIT_PAGE && (*input&TOMB_RING_SELECT))){
    if(new_game_menu==COOP_WAIT_PAGE){coop_lan_close();menu_session=0;new_game_menu=menu_role==2?COOP_ADDRESS_PAGE:new_game_custom_id?2:5;if(new_game_menu==2)new_game_row=new_game_preference;}
    else{new_game_menu=2;new_game_row=new_game_preference;}
    menu_error[0]=0;
   }else if(new_game_menu==COOP_ADDRESS_PAGE && (*input&TOMB_RING_SELECT))menu_coop_wait();
   *input=0;return 0;
  }
  if(new_game_menu>=CUSTOM_LIST){custom_input(*input);*input=0;return 0;}
  if(new_game_menu==4){
   int step=(*input&16)?-1:(*input&32)?1:0;
   if(step)for(int next=new_game_row+step;next>=0 && next<4;next+=step){
    if(next==0 || (next==3?!campaign_for_load:ub_available())){new_game_row=next;break;}
   }
   if(*input&TOMB_RING_BACK){new_game_menu=0;new_game_row=0;campaign_for_load=0;menu_error[0]=0;}
   else if((*input&TOMB_RING_SELECT) && new_game_row==3 && !campaign_for_load){
    menu_error[0]=0;new_game_menu=CUSTOM_LIST;
    custom_poll();if(!custom_page_data && !custom_query.thread)custom_fetch(1);
   }
   else if((*input&TOMB_RING_SELECT) && new_game_row!=3){
    if(new_game_row!=0 && !ub_available())strcpy(menu_error,"Unfinished Business is not installed");
    else{if(campaign_selected!=new_game_row){slot_memory_ready=0;tr1_level_first=0;new_game_level=new_game_row==CAMPAIGN_UB?UB_FIRST_LEVEL:1;}campaign_selected=new_game_row;refresh_slots();settings_write();menu_error[0]=0;
     if(campaign_for_load){new_game_menu=0;campaign_for_load=0;frontend_open_slots(0);}
     else{if(campaign_level_index(new_game_level)<0 || (campaign_selected==CAMPAIGN_UB && new_game_level<UB_FIRST_LEVEL))new_game_level=campaign_selected==CAMPAIGN_UB?UB_FIRST_LEVEL:1;new_game_menu=1;new_game_row=new_game_mode;}
    }
   }
   *input=0;return 0;
  }
  if(new_game_menu==5){
   int index=campaign_level_index(new_game_level),count=campaign_level_count();
   if(*input&16 && index>(menu_role==1 && campaign_level_at(0)==0?1:0))--index;
   if(*input&32 && index<count-1)++index;
   new_game_level=campaign_level_at(index);
   if(*input&TOMB_RING_BACK){new_game_menu=new_game_preference==PREF_CUSTOMISE?3:2;new_game_row=new_game_preference;if(new_game_menu==3)frontend_gameplay_options(1,&new_game_row);}
   else if((*input&TOMB_RING_SELECT) && menu_role==1)menu_coop_wait();
   else if(*input&TOMB_RING_SELECT){new_game_menu=0;menu_action=2;tomb_ring_finish_item(r,71);}
   *input=0;return 0;
  }
  if(slot_menu){
   if(*input&16 && slot_current>0)slot_current--;if(*input&32 && slot_current<(frontend_slot_count(page)-1))slot_current++;
   frontend_remember_slot(page);
   if(*input&TOMB_RING_BACK){slot_menu=0;menu_error[0]=0;if(crystal_pending>=0 || level_start_save){crystal_pending=-1;menu_action=0;tomb_ring_finish_item(r,71);}}
  else if(*input&TOMB_RING_SELECT){if(page==1 || save_levels[frontend_slot(page,slot_current)]>=0){menu_action=page+1;slot_menu=0;tomb_ring_finish_item(r,71);}}
   *input=0;return 0;
  }
  /* When there are no saves DOS skips the load page. */
  int any=title_mode;for(int n=0;n<frontend_slot_count(0);n++)if(save_levels[frontend_slot(0,n)]>=0)any=1;
  if(page==0 && !any){i->goal=(death_menu || frontend_save_blocked())?24:19;i->direction=1;r->ready=0;*input=0;return 0;}
  int direction=(*input&TOMB_RING_RIGHT)?1:(*input&TOMB_RING_LEFT)?-1:0;
  if(direction){int next=page+direction;if(next>=(!any?1:0) && next<=2 && !((death_menu || frontend_save_blocked()) && next==1)){i->goal=(int16_t)(14+next*5);i->direction=(int16_t)direction;r->ready=0;r->sound=115;inventory_sound();}else if((death_menu || frontend_save_blocked()) && next==1){i->goal=(int16_t)(direction>0?24:14);i->direction=(int16_t)direction;r->ready=0;}*input=0;}
  else if(death_menu && (*input&TOMB_RING_BACK)){*input=0;}
  else if(*input&TOMB_RING_SELECT){
   if(page==0 && title_mode){menu_role=0;campaign_for_load=1;new_game_menu=4;new_game_row=CAMPAIGN_TR;}
   else if(page==0 || (page==1 && !title_mode && (level_number!=0 || passport_save))){frontend_open_slots(page);}
   else if(page==1 && (title_mode || (level_number==0 && !passport_save))){tr1_level_first=0;menu_role=0;campaign_for_load=0;new_game_menu=4;new_game_row=CAMPAIGN_TR;new_game_options=0;new_game_preference=0;new_game_custom_id=0;new_game_mode=launch_vr?TOMB_MODE_VR:0;new_game_level=1;menu_error[0]=0;}
   else{menu_action=page+1;tomb_ring_finish_item(r,71);}*input=0;
  }
 }else if(i->object==73 && !title_mode){
  if(*input&TOMB_RING_BACK)tomb_ring_finish_item(r,-1);
  else frontend_gameplay_input(0,&option_row,*input);
  *input=0;
 }else if(i->object==73){
  if(*input&TOMB_RING_SELECT){tomb_ring_finish_item(r,73);*input=0;}
 }
 else if(i->object>=95 && i->object<=97){
  int rows=i->object==95?frontend_detail_rows():i->object==96?2:13;
  if(i->object==95){if(*input&16 && option_row>0)option_row--;if(*input&32 && option_row<rows-1)option_row++;}
  else if(i->object==97){
   if(option_row<0){if(*input&(TOMB_RING_LEFT|TOMB_RING_RIGHT))controls_page=(controls_page+((*input&TOMB_RING_RIGHT)?1:3))%4;if(*input&32)option_row=0;}
   else if(controls_page==3){if(*input&16)--option_row;if((*input&32)&&option_row<1)++option_row;if(option_row==0 && *input&TOMB_RING_LEFT && settings_vr_deadzone>0)--settings_vr_deadzone;if(option_row==0 && *input&TOMB_RING_RIGHT && settings_vr_deadzone<50)++settings_vr_deadzone;}
   else {if(*input&16)--option_row;if((*input&32) && option_row<controls_count()-1)++option_row;
    if(*input&(TOMB_RING_LEFT|TOMB_RING_RIGHT))controls_adjust((*input&TOMB_RING_RIGHT)?1:-1);}
  }else {if(*input&16 && option_row>0)option_row--;if(*input&32 && option_row<rows-1)option_row++;}
  if(i->object==95 && (*input&(TOMB_RING_LEFT|TOMB_RING_RIGHT))){
   int forward=(*input&TOMB_RING_RIGHT)!=0;
   int row=frontend_detail_setting(option_row);
   if(row==0){
    settings_source_preset=settings_source_preset<0?0:(settings_source_preset+(forward?1:2))%3;
    int level_preferred=settings_source_preset==2?0:1;
    int media_preferred=settings_source_preset==1?1:0;
    source_pending=source_choose(source_available,level_preferred);
    music_pending=source_choose_media(music_available,settings_source_preset==0?3:media_preferred);
    fmv_pending=source_choose_media(fmv_available,media_preferred);
   }else if(row==1){
    settings_preset=settings_preset<0?0:(settings_preset+(forward?1:3))%4;
    settings_apply_preset(settings_preset);
   }else if(row==TR1_EXTRA_EFFECTS){settings_ps1_extra_effects=!settings_ps1_extra_effects;settings_match_visual_preset();}
   else if(row<=8)frontend_detail_cycle(row-1,forward);
   else{
    if(row==9)source_pending=source_cycle(source_pending,forward?1:-1);
    else if(row==10)music_pending=source_cycle_mask(music_pending,forward?1:-1,music_available);
    else if(row==11)fmv_pending=source_cycle_mask(fmv_pending,forward?1:-1,fmv_available);
    settings_match_source_preset(source_pending,music_pending,fmv_pending);
   }
  }
  if(i->object==96){int *v=option_row?&settings_sound:&settings_music;if(*input&TOMB_RING_LEFT && *v>0)--*v;if(*input&TOMB_RING_RIGHT && *v<10)++*v;}
  if(i->object==97 && (*input&TOMB_RING_SELECT)){
   if(option_row==controls_count()-1){
    if(controls_page==3)settings_vr_deadzone=18;
    else {
     int pad=pad_profiles[controls_page].enabled;
     if(controls_page==1)tps_aim_methods[pad]=pad;
     if(pad){pad_profile_defaults(controls_page);pad_profiles[controls_page].enabled=1;}
     else if(controls_page==1)memcpy(shooter_bindings,default_shooter_bindings,sizeof shooter_bindings);
     else if(controls_page==2)memcpy(fps_bindings,default_fps_bindings,sizeof fps_bindings);
     else memcpy(bindings,default_bindings,sizeof bindings);
    }
   }else if(option_row>=0 && controls_page<3){
    if(option_row==0 || controls_aim_row() || (pad_profiles[controls_page].enabled && option_row>=pad_counts[controls_page]+controls_binding_offset()))controls_adjust(1);
    else {binding_wait=1;pad_wait=pad_profiles[controls_page].enabled;pad_blocked|=pad_buttons;}
   }*input=0;return 0;
  }
  if(*input&(TOMB_RING_SELECT|TOMB_RING_BACK)){if(title_mode && i->object==95)frontend_source_apply();settings_write();tomb_ring_finish_item(r,-1);option_row=0;}
  *input=0;
 }
 return 0;
}
/* DOS 1a21c maps a frozen indexed frame through light-map rows 16..24.
   The modern RGB framebuffer is quantized once to the original palette. */
/* RGB readback loses palette identity. Preserve black instead of remapping it
   through the reserved transparent index's sometimes-coloured shade entries. */
static int frontend_dark_index(const unsigned char *palette,const unsigned char *light,int index){
 return (palette[index*3]|palette[index*3+1]|palette[index*3+2])?light[index]:index;
}
static void frontend_inventory_backdrop(int row){
 /* The pause panel can reuse the scene already captured on the desktop pass. */
 if(xr.panel_drawing && (!paused || inventory_open))return;
 int cinema=objects.progress->complete && cinematic_pixels;
 const unsigned char *palette=cinema?cinematic_palette:visual->palette;
 static GLuint texture;static unsigned char *indices,*rgb,*original;static int w,h,pw,ph,shade=-1,last_full=-1;
 int full_colour=settings_full_colour || visual->rgba_tiles!=NULL;
 GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);
 if(last_full!=full_colour){shade=-1;last_full=full_colour;}
 if(!xr.panel_drawing && (w!=viewport[2] || h!=viewport[3] || backdrop_dirty)){
  free(indices);free(rgb);free(original);original=NULL;w=viewport[2];h=viewport[3];pw=ph=1;while(pw<w)pw*=2;while(ph<h)ph*=2;
  indices=malloc((size_t)w*h);rgb=calloc((size_t)pw*ph,3);unsigned char *pixels=malloc((size_t)w*h*3);
  if(!indices || !rgb || !pixels){free(pixels);return;}
  unsigned char lut[32768];
  for(int key=0;key<32768;key++){int best=0,dist=INT_MAX;for(int i=0;i<256;i++){int d=0;for(int c=0;c<3;c++){int value=((key>>(10-c*5))&31)*255/31-palette[i*3+c]*255/63;d+=value*value;}if(d<dist){dist=d;best=i;}}lut[key]=(unsigned char)best;}
  glPixelStorei(GL_PACK_ALIGNMENT,1);if(cinema){for(int y=0;y<h;y++)for(int x=0;x<w;x++)memcpy(pixels+((size_t)y*w+x)*3,cinematic_pixels+((size_t)(y*cinematic_height/h)*cinematic_width+x*cinematic_width/w)*3,3);}
  else glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
  original=pixels;
  for(size_t n=0;n<(size_t)w*h;n++)indices[n]=lut[((pixels[n*3]>>3)<<10)|((pixels[n*3+1]>>3)<<5)|(pixels[n*3+2]>>3)];
  if(!texture)glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,pw,ph,0,GL_RGB,GL_UNSIGNED_BYTE,rgb);shade=-1;backdrop_dirty=0;
 }
 if(!indices || !rgb)return;
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);
 if(shade!=row){const unsigned char *light=cinema?cinematic_light:level->file_data+level->item_parsed_bytes+row*256;
  if(full_colour && original){for(int y=0;y<h;y++)for(int x=0;x<w;x++)for(int c=0;c<3;c++)rgb[((size_t)y*pw+x)*3+c]=(unsigned char)(original[((size_t)y*w+x)*3+c]*(32-row)/16);}
  else for(int y=0;y<h;y++)for(int x=0;x<w;x++){int index=indices[y*w+x];if(row!=16)index=frontend_dark_index(palette,light,index);for(int c=0;c<3;c++)rgb[((size_t)y*pw+x)*3+c]=(unsigned char)(palette[index*3+c]*255/63);}
  glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,pw,ph,GL_RGB,GL_UNSIGNED_BYTE,rgb);shade=row;
 }
 glColor3f(1,1,1);glBegin(GL_QUADS);glTexCoord2f(0,(float)h/ph);glVertex2i(0,0);glTexCoord2f((float)w/pw,(float)h/ph);glVertex2i(width,0);glTexCoord2f((float)w/pw,0);glVertex2i(width,height);glTexCoord2f(0,0);glVertex2i(0,height);glEnd();glDisable(GL_TEXTURE_2D);
}
/* DOS translucent panels use light-map row 24 (1fa5c), not an opaque fill.
   Quantize the small RGB panel region to the supplied palette for that lookup. */
static void frontend_panel_shade(int x,int y,int w,int h) {
 static unsigned char lut[32768],palette[768];static int valid;static GLuint texture;
 if(!settings_full_colour && !visual->rgba_tiles && (!valid || memcmp(palette,visual->palette,sizeof palette))) {
  memcpy(palette,visual->palette,sizeof palette);valid=1;
  for(int key=0;key<32768;key++){int best=0,dist=INT_MAX;for(int n=0;n<256;n++){int d=0;for(int c=0;c<3;c++){int delta=((key>>(10-5*c))&31)*255/31-palette[3*n+c]*255/63;d+=delta*delta;}if(d<dist){dist=d;best=n;}}lut[key]=(unsigned char)best;}
 }
 if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}if(x+w>width)w=width-x;if(y+h>height)h=height-y;if(w<=0 || h<=0)return;
 int logical_x=x,logical_y=y,logical_w=w,logical_h=h;
 GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);
 int right=(int)ceil((double)(x+w)*viewport[2]/width),bottom=(int)ceil((double)(y+h)*viewport[3]/height);
 x=(int)((int64_t)x*viewport[2]/width);y=(int)((int64_t)y*viewport[3]/height);w=right-x;h=bottom-y;
 if(w<=0 || h<=0)return;
 int pw=1,ph=1;while(pw<w)pw*=2;while(ph<h)ph*=2;
 unsigned char *pixels=malloc((size_t)w*h*3),*rgb=calloc((size_t)pw*ph,3);if(!pixels || !rgb){free(pixels);free(rgb);return;}
 /* The caller selects the read buffer: GL_BACK on desktop, COLOR_ATTACHMENT0
    for an OpenXR panel. GL_BACK is invalid on a bound headset framebuffer. */
 glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(viewport[0]+x,viewport[1]+viewport[3]-y-h,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels);
 const TombLevel *panel_level=visual->level;
 const unsigned char *light=panel_level->file_data+panel_level->item_parsed_bytes+24*256;
 if(settings_full_colour || visual->rgba_tiles){for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++)for(int c=0;c<3;c++)rgb[((size_t)yy*pw+xx)*3+c]=pixels[((size_t)yy*w+xx)*3+c]/2;}
 else for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){const unsigned char *p=pixels+((size_t)yy*w+xx)*3;int index=frontend_dark_index(palette,light,lut[((p[0]>>3)<<10)|((p[1]>>3)<<5)|(p[2]>>3)]);for(int c=0;c<3;c++)rgb[((size_t)yy*pw+xx)*3+c]=(unsigned char)(palette[index*3+c]*255/63);}
 if(!texture)glGenTextures(1,&texture);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,texture);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
 glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,pw,ph,0,GL_RGB,GL_UNSIGNED_BYTE,rgb);glColor3f(1,1,1);
 glBegin(GL_QUADS);glTexCoord2f(0,(float)h/ph);glVertex2i(logical_x,logical_y);glTexCoord2f((float)w/pw,(float)h/ph);glVertex2i(logical_x+logical_w,logical_y);glTexCoord2f((float)w/pw,0);glVertex2i(logical_x+logical_w,logical_y+logical_h);glTexCoord2f(0,0);glVertex2i(logical_x,logical_y+logical_h);glEnd();glDisable(GL_TEXTURE_2D);free(pixels);free(rgb);
}
static void frontend_edge(double x,double y,double w,double h,int index) {
 double scale=ui_scale();
 colour((unsigned)index,1);glBegin(GL_QUADS);glVertex2d(x,y);glVertex2d(x+w*scale,y);glVertex2d(x+w*scale,y+h*scale);glVertex2d(x,y+h*scale);glEnd();
}
static void frontend_panel(const TombDialogEntry *entry,const char *text) {
 TombTextStyle style={0,0,65536,65536,1,6,0};int bounds[4];tomb_dialog_bounds(entry,tomb_text_width(text,&style),bounds);
 double scale=ui_scale(),x=(width-640*scale)/2+bounds[0]*scale;
 double y=(entry->flags&TOMB_TEXT_BOTTOM)?height-480*scale+bounds[1]*scale:(height-480*scale)/2+bounds[1]*scale;
 int w=bounds[2],h=bounds[3];frontend_panel_shade((int)x,(int)y,(int)(w*scale),(int)(h*scale));
 /* Eight one-pixel bevel lines, palette 15/31, from DOS 1f938. */
 frontend_edge(x,y-scale,w+1,1,15);frontend_edge(x,y,w,1,31);
 frontend_edge(x+w*scale,y,1,h+1,15);frontend_edge(x+(w+1)*scale,y,1,h+2,31);
 frontend_edge(x,y+h*scale,w+1,1,15);frontend_edge(x-scale,y+(h+1)*scale,w+2,1,31);
 frontend_edge(x-scale,y-scale,1,h+2,15);frontend_edge(x,y,1,h+1,31);
}
static void frontend_entry(const TombDialogEntry *entry,const char *text,int selected) {
 if(entry->panel_width || selected)frontend_panel(entry,text);
 if(entry->flags&TOMB_TEXT_CENTRE)ui_text(entry->x,entry->y,text,(unsigned)entry->flags);
 else {double scale=ui_scale();text_aligned((float)((width-640*scale)/2+entry->x*scale),(float)(entry->y*scale),text,(unsigned)entry->flags);}
}
static MenuList frontend_list(TombDialogEntry *entries,int count,int selected,int *first,const char *heading){
 MenuList list=menu_list(count,selected,first);
 const int flags=TOMB_TEXT_MIDDLE|TOMB_TEXT_CENTRE;
 entries[0]=(TombDialogEntry){0,list.top-225,flags,MENU_LIST_WIDTH,list.height};
 entries[1]=(TombDialogEntry){0,list.top-223,flags,376,20};
 frontend_entry(entries," ",0);frontend_entry(entries+1,heading,0);
 for(int i=0;i<list.visible;i++)
  entries[i+2]=(TombDialogEntry){0,menu_row(list,i)-240,flags,i+list.first==selected?360:0,16};
 if(list.first)ui_text(0,menu_arrow_up(list)-240,"[",flags);
 if(list.first+list.visible<count)ui_text(0,menu_arrow_down(list)-240,"]",flags);
 return list;
}
static void frontend_save_entry(const TombDialogEntry *entry,const char *text,int mode){
 if(mode<0 || mode>3){frontend_entry(entry,text,0);return;}
 const char *label=tps_mode_label(mode);
 if(entry->panel_width)frontend_panel(entry," ");
 double scale=ui_scale();
 TombTextStyle metrics={0,0,65536,65536,1,6,0};
 int available=340-tomb_text_width(label,&metrics),length=tomb_text_width(text,&metrics);
 float left=(float)(width/2.0-170*scale),right=(float)(width/2.0+170*scale);
 glPushMatrix();glTranslatef(left,0,0);
 if(length>available)glScalef((float)available/length,1,1);
 text_aligned(0,(float)(entry->y*scale),text,TOMB_TEXT_MIDDLE);
 glPopMatrix();
 text_aligned(right-width,(float)(entry->y*scale),label,TOMB_TEXT_MIDDLE|TOMB_TEXT_RIGHT);
}
/* Use the original font's horizontal arrows around the mode selector. */
static void frontend_control_mode(const TombDialogEntry *entry,const char *name,int selected) {
 frontend_entry(entry,name,selected);
 double scale=ui_scale();
 TombTextStyle style={0,0,(int32_t)(scale*65536),(int32_t)(scale*65536),1,6,0};
 int span=tomb_text_width(name,&style),left=(width-span)/2+(int)(entry->x*scale);
 int y=(entry->flags&TOMB_TEXT_BOTTOM?height:height/2)+(int)(entry->y*scale);
 TombTextGlyph arrow={108,left-(int)(24*scale),y,style.scale_x,style.scale_y};
 glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glColor3f(1,1,1);
 font_glyph(NULL,&arrow);arrow.glyph=109;arrow.x=left+span+(int)(10*scale);font_glyph(NULL,&arrow);
 glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);
}
static void frontend_gameplay_overlay(int starting,int selected){
 int count;const FrontendGameplayOption *options=frontend_gameplay_options(starting,&count);
 int rows=count+(starting?2:0),top=-30-rows*9;
 TombDialogEntry panel={0,top,TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE,400,64+rows*18};
 frontend_entry(&panel," ",0);
 TombDialogEntry heading={0,top+14,TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE,0,0};
 if(starting && menu_role==2)frontend_entry(&heading,"ENHANCEMENTS",0);else frontend_control_mode(&heading,customise_pages[customise_page],selected<0);
 uint32_t bits=starting?new_game_options:play.gameplay_options;
 for(int row=0;row<count+starting;row++){
  char text[100];
  if(row==count)snprintf(text,sizeof text,"Start Game");
  else if(options[row].action==-1)snprintf(text,sizeof text,"Gun Power: %s",gun_power_names[(bits&TOMB_GUN_POWER_MASK)>>TOMB_GUN_POWER_SHIFT]);
  else if(starting && options[row].action>0){
   static const char *const choices[]={"Default","On","Off"};
   snprintf(text,sizeof text,"%s: %s",options[row].name,choices[tomb_start_weapon_choice(bits,options[row].action-1)]);
  }else if(options[row].bit==TOMB_SAVE_CRYSTALS)snprintf(text,sizeof text,"Saves: %s",bits&TOMB_SAVE_CRYSTALS?"Crystals":"Unlimited");
  else if(options[row].bit==TOMB_AUTOSAVE && (bits&TOMB_SAVE_CRYSTALS))snprintf(text,sizeof text,"Autosave: Off");
  else if(options[row].bit)snprintf(text,sizeof text,"%s: %s",options[row].name,bits&options[row].bit?"On":"Off");
  else snprintf(text,sizeof text,"%s",options[row].name);
  TombDialogEntry entry={0,top+38+18*(row+(row==count)),TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE,row==selected?380:0,16};
  frontend_entry(&entry,text,0);
 }
}
static void frontend_key_name(unsigned key,char out[40]) {
 if(key==VK_LBUTTON || key==VK_RBUTTON || key==VK_MBUTTON){snprintf(out,40,"%s",key==VK_LBUTTON?"Left Click":key==VK_RBUTTON?"Right Click":"Middle Click");return;}
 if(key>=VK_NUMPAD0 && key<=VK_NUMPAD9){snprintf(out,40,"PAD%u",key-VK_NUMPAD0);return;}
 LONG scan=(LONG)(MapVirtualKeyA(key,MAPVK_VK_TO_VSC)<<16);if(key>=VK_PRIOR && key<=VK_DOWN)scan|=1L<<24;
 if(!GetKeyNameTextA(scan,out,40))snprintf(out,40,"%u",key);
}
static void frontend_overlay(void){
 TombRing *r=&inventory_ring;TombRingItem *i=r->items+r->current;
 if(r->motion.status!=8 || !r->ready)return;
 TombDialogEntry entries[32];
 if(i->object==73 && !title_mode){
  frontend_gameplay_overlay(0,option_row);return;
 }
 if(i->object==71){
  if(new_game_menu && new_game_menu<4){
   if(new_game_menu==3){frontend_gameplay_overlay(1,new_game_row);return;}
   int rows=new_game_menu==1?(menu_role?1:4):PREF_COUNT;
   frontend_list(entries,rows,new_game_row,NULL,new_game_menu==1?"Select Mode":"Select Gameplay");
   for(int row=0;row<rows;row++){char text[100];
    if(new_game_menu==1)snprintf(text,sizeof text,"%s",new_game_modes[row]);
    else if(new_game_menu==2)snprintf(text,sizeof text,"%s",new_game_gameplay[row]);
    frontend_entry(entries+row+2,text,0);
   }if(menu_error[0])ui_text(0,-40,menu_error,TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM);return;
  }
  if(new_game_menu==COOP_ADDRESS_PAGE || new_game_menu==COOP_WAIT_PAGE){
   tomb_dialog_layout(71,0,1,entries);entries[0].panel_height=78;
   frontend_entry(entries," ",0);
   int address=new_game_menu==COOP_ADDRESS_PAGE;
   frontend_entry(entries+1,address?"Host IPv4 Address":menu_role==1?"Waiting for Client...":"Connecting to Host...",0);
   frontend_entry(entries+2,address?host_address:"Cancel",0);
   if(address)frontend_entry(entries+3,"Enter to connect",0);
   if(menu_error[0])ui_text(0,-40,menu_error,TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM);return;
  }
  if(new_game_menu>=CUSTOM_LIST){custom_overlay();return;}
  if(new_game_menu==4){
   static const char *names[]={"Tomb Raider","Unfinished Business","Combined","Custom"};
   frontend_list(entries,4,new_game_row,NULL,"Select Campaign");
   for(int row=0;row<4;row++){
    if(!row || (row==3?!campaign_for_load:ub_available()))frontend_entry(entries+row+2,names[row],0);
    else text_aligned_tinted(0,(float)(entries[row+2].y*ui_scale()),names[row],entries[row+2].flags,.4f);
   }
   if(menu_error[0])ui_text(0,-40,menu_error,TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM);return;
  }
  if(new_game_menu==5){
   int index=campaign_level_index(new_game_level),end=campaign_level_count();
   int minimum=menu_role==1 && campaign_level_at(0)==0?1:0;
   MenuList list=frontend_list(entries,end-minimum,index-minimum,&tr1_level_first,"Choose Starting Level");
   for(int row=0;row<list.visible;row++)frontend_entry(entries+row+2,level_choices[campaign_level_at(minimum+list.first+row)].name,0);
   if(menu_error[0])ui_text(0,-40,menu_error,TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM);
   return;
  }
  int page=(i->frame-14)/5;
  const char *label=page==0?"Load Game":page==1?(title_mode || (level_number==0 && !passport_save)?"New Game":"Save Game"):(title_mode?"Exit Game":"Exit to Title");

  if(!slot_menu){tomb_dialog_layout(71,0,0,entries);frontend_entry(entries,label,0);}
  else {
   int first=frontend_list(entries,frontend_slot_count(page),slot_current,&tr1_slot_first,label).first;
   for(int row=0;row<MENU_LIST_ROWS && first+row<frontend_slot_count(page);row++){
    int n=frontend_slot(page,first+row);char line[96];
    if(save_levels[n]<0)snprintf(line,sizeof line,"- EMPTY SLOT %d -",n+1);
    else snprintf(line,sizeof line,"%s%s",n==16?"Autosave - ":"",game_level_name(save_levels[n]));
    frontend_save_entry(entries+row+2,line,save_levels[n]>=0?save_modes[n]:-1);
   }
  }
 }else if(i->object==95 || i->object==96){
  int detail=i->object==95,rows=detail?frontend_detail_rows():2;
  tomb_dialog_layout(i->object,option_row,0,entries);
  if(detail){
   int top=15-menu_detail_height(rows)/2,spacing=MENU_DETAIL_STEP;
   entries[0].panel_width=MENU_DETAIL_WIDTH;entries[0].panel_height=menu_detail_height(rows);
   entries[1].panel_width=456;entries[0].y=top;entries[1].y=top+2;
   for(int row=0;row<rows;row++){entries[row+2]=entries[2];entries[row+2].y=top+32+spacing*row;entries[row+2].panel_width=option_row==row?448:0;}
  }
  frontend_entry(entries," ",0);frontend_entry(entries+1,detail?"Detail Levels":"Set Volumes",0);
  for(int row=0;row<rows;row++){
   char line[96];int setting=frontend_detail_setting(row);
   if(!detail)snprintf(line,sizeof line,"%c %2d",row==0?'|':'}',row==0?settings_music:settings_sound);
   else {
    const char *value="";
    if(setting==0)value=settings_source_preset<0?"Custom":source_preset_names[settings_source_preset];
    else if(setting==1)value=settings_preset<0?"Custom":preset_names[settings_preset];
    else if(setting==2)value=settings_detail==2?"Full":settings_detail==1?"DOS High":settings_detail==3?"PS1":"DOS Low";
    else if(setting==3)value=settings_force43?"On":"Off";
    else if(setting==4)value=settings_framerate==0?"Off":settings_framerate==1?"60":"30";
    else if(setting==5)value=settings_full_colour?"Full Colour":"256 Colours";
    else if(setting==6)value=settings_texture_filtering?"On":"Off";
    else if(setting==7)value=draw_distance_names[settings_draw_distance];
    else if(setting==8)value=visual_style_names[settings_water_style];
    else if(setting==TR1_EXTRA_EFFECTS)value=settings_ps1_extra_effects?"On":"Off";
    else {unsigned available=setting==9?source_available:setting==10?music_available:fmv_available;value=setting==10 && music_pending==3?"PS1+DOS":available?source_names[setting==9?source_pending:setting==10?music_pending:fmv_pending]:"Unavailable";}
    snprintf(line,sizeof line,"%s: %s",setting==TR1_EXTRA_EFFECTS?DETAIL_PS1_EXTRA_EFFECTS:detail_option_labels[setting],value);
   }
   if(detail){
    TombDialogEntry *entry=entries+row+2;
    if(entry->panel_width)frontend_panel(entry," ");
    text_aligned((float)(width*.5-210*ui_scale()),(float)(entry->y*ui_scale()),line,TOMB_TEXT_MIDDLE);
   }else frontend_entry(entries+row+2,line,0);
  }
 }else if(i->object==97){
  /* Preserve user bindings; DOS puts Look before Roll in its right column. */
  tomb_dialog_layout(97,option_row,0,entries);
  if(controls_page==3){
   entries[0].y=-130;entries[0].panel_height=290;entries[1].y=-115;
   frontend_entry(entries," ",0);frontend_control_mode(entries+1,"Virtual Reality",option_row<0);
   TombDialogEntry label={150,-87,TOMB_TEXT_MIDDLE,0,0},value={370,-87,TOMB_TEXT_MIDDLE,0,0};char text[32];snprintf(text,sizeof text,"%d percent",settings_vr_deadzone);
   frontend_entry(&label,"Joystick deadzone",option_row==0);frontend_entry(&value,text,option_row==0);
   label.y=-68;frontend_entry(&label,"Restore Defaults",option_row==1);
  }else {
   PadProfile *p=pad_profiles+controls_page;int count=controls_count(),first=menu_scroll(tr1_control_first,option_row,count,MENU_CONTROL_ROWS);tr1_control_first=first;
   entries[0].y=-130;entries[0].panel_height=290;entries[1].y=-115;
   frontend_entry(entries," ",0);frontend_control_mode(entries+1,controls_page==2?"First Person Shooter":controls_page?"Third Person Shooter":"Original",option_row<0);
   for(int row=first;row<count && row<first+11;row++){
    TombDialogEntry label={150,-87+19*(row-first),TOMB_TEXT_MIDDLE,0,0},value={370,-87+19*(row-first),TOMB_TEXT_MIDDLE,0,0};
    const char *name;char text[40];int binding_row=row-(controls_page==1);
    if(row==count-1){name="Restore Defaults";text[0]=0;}
    else if(row==0){name="Controller";snprintf(text,sizeof text,"%s",p->enabled?"Gamepad":controls_page?"Keyboard and Mouse":"Keyboard");}
    else if(controls_page==1 && row==1){name="Aim Method";snprintf(text,sizeof text,"%s",tps_aim_methods[p->enabled]?"Lock On":"Free Aim");}
    else if(!p->enabled){int b=controls_page?binding_row-1:frontend_binding_order[row-1];name=(controls_page==2?fps_binding_names:controls_page?shooter_binding_names:binding_names)[b];frontend_key_name(control_bindings()[b],text);}
    else if(binding_row<=pad_counts[controls_page]){
     int a=pad_rows[controls_page][binding_row-1];name=pad_names[a];
     if(controls_page==TOMB_MODE_SHOOTER){
      if(a==PAD_SHOOT)name="Action";
      if(a==PAD_ACTION)name="Action Alt";
     }
     pad_label(p->binding[a],text);
    }
    else {int n=binding_row-pad_counts[controls_page]-1;static const char *names[]={"Vibration","Look Sensitivity","Invert Vertical Look","Movement Deadzone","Look Deadzone"};name=names[n];
     if(n==0 || n==2)snprintf(text,sizeof text,"%s",(n==0?p->vibration:p->invert)?"On":"Off");
     else snprintf(text,sizeof text,"%d",n==1?p->sensitivity:n==3?p->move_deadzone:p->look_deadzone);
    }
    frontend_entry(&label,name,row==option_row && !binding_wait);if(*text)frontend_entry(&value,binding_wait && row==option_row?"...":text,row==option_row);
   }
   {
    if(first>0)ui_text(0,-148,"[",TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE);
    if(first+11<count)ui_text(0,159,"]",TOMB_TEXT_CENTRE|TOMB_TEXT_MIDDLE);
   }
  }
 }
 if(menu_error[0])ui_text(0,-45,menu_error,TOMB_TEXT_CENTRE|TOMB_TEXT_BOTTOM);
}
