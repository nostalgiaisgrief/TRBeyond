#include "../../shared/controls/shooter_common.h"
/* Title state machine. The 60 Hz item rules are in tr2_menu_motion.h. */
#include "tr2_menu_audio.h"
static int intro_active,intro_skip;
static unsigned pad_previous;
#include "../../shared/ui/new_game_options.h"
#include "../../shared/controls/gun_power.h"
static int movie_play(const char *relative,int test);
static void media_picture(GLuint texture,int source_w,int source_h);
enum NewGamePage { PASSPORT, CAMPAIGN, MODE, GAMEPLAY, STARTING_LEVEL, ENHANCEMENTS };
static enum NewGamePage new_game_page;
enum { CHEATS_PAGE=10, CLOSE_FOR_SKIP=8 };
static int gameplay_row,enhancement_row;
enum { GAMEPLAY_DEFAULTS, GAMEPLAY_QUALITY_OF_LIFE, GAMEPLAY_CUSTOMISE, GAMEPLAY_COUNT };
static unsigned char starting_weapons[7],launch_weapons[7];
/* Category indices: Enhancements, Cheats, Fun Stuff. */
static int start_cheats,ingame_cheats;
static const char *const fun_names[]={"No Enemies","Double-Tap Jump to Swim","Climb Anything"};
static const unsigned fun_bits[]={TR2_NO_ENEMIES,TR2_DOUBLE_JUMP_SWIM,TR2_CLIMB_ANYTHING};
enum { FUN_COUNT=3 };
static const char *const custom_headings[]={"< Enhancements >","< Cheats >","< Fun Stuff >"};
static const char *const enhancement_names[]={"Autosave","Consistent Weapons","3D Pickups","Show Level Name","Skip Stats Screen"};
static const unsigned enhancement_bits[]={TR2_AUTOSAVE,TR2_CONSISTENT_WEAPONS,TR2_3D_PICKUPS,TR2_SHOW_LEVEL_NAME,TR2_SKIP_STATS};
enum { ENHANCEMENT_COUNT=sizeof enhancement_bits/sizeof *enhancement_bits };
static const char *const cheat_names[]={"Invincibility","Infinite Ammo","Infinite Flares","Held Flares Never Expire","Gun Power"};
static const unsigned cheat_bits[]={TR2_INVINCIBLE,TR2_INFINITE_AMMO,TR2_INFINITE_FLARES,TR2_INFINITE_FLARE_DURATION,TR2_GUN_POWER_MASK};
enum { CHEAT_COUNT=sizeof cheat_bits/sizeof *cheat_bits };
static void cheat_change(unsigned *options,int row,int backwards){
 if(cheat_bits[row]==TR2_GUN_POWER_MASK)*options=gun_power_cycle(*options,TR2_GUN_POWER_SHIFT,backwards);
 else *options^=cheat_bits[row];
}
static const char *cheat_value(unsigned options,int row){
 return cheat_bits[row]==TR2_GUN_POWER_MASK?gun_power_names[(options&TR2_GUN_POWER_MASK)>>TR2_GUN_POWER_SHIFT]:options&cheat_bits[row]?"On":"Off";
}
static const char *const gun_names[]={"Pistols","Shotgun","Automatic Pistols","Uzis","M16","Grenade Launcher","Harpoon Gun"};
static unsigned selected_options,launch_options;
static unsigned level_count;
static char level_names[256][128],level_files[256][128];
static char item_labels[256][10][96],cut_files[32][128],game_strings[96][128],pc_strings[80][128],loading_pictures[256][128];
enum FlowCommand { FLOW_MOVIE=3, FLOW_CUT=5, FLOW_RESULTS=6, FLOW_END=9, FLOW_TRACK=10, FLOW_FINALE=15, FLOW_ANGLE=16 };
/* Script byte offsets are 16-bit. Keep the validated continuation after each START_LEVEL. */
enum { GOLD_RESULTS_SCRIPT=32768 };
static uint16_t flow_words[GOLD_RESULTS_SCRIPT+2],flow_after_level[256];
static unsigned flow_cursor;
static int flow_track,flow_angle,flow_advance;
static int credits_present(void);
static int rewards[256][27];
static int level_movie[256],level_music[256],level_available[256],entry_flags[256],entry_sunset[256],entry_item[256],entry_extra[256],launch_campaign_home,selected_level,launch_level,movie_test;
static char flow_movies[32][128];
static unsigned intro_movies[32],intro_count,title_track;
static const char *ring_name(int index){
 if(home_session && game_ring==OPTION_RING && ring_id(index)==122)return "Customisation";
 if(!home_session || game_ring==OPTION_RING)return title_names[index];
 int id=ring_pickup(index);
 if(id==121)return game_strings[35];if(id==151)return "Flares";
 if(id>=135 && id<=150){static const int names[]={36,37,38,39,40,41,42,44,45,46,47,48,49,50,51,52};return game_strings[names[id-135]];}
 int slot=id>=193 && id<=196?id-187:id>=205?id-201:id-174;
 return item_labels[current_level][slot];
}
static int item_quantity(int id){
 const Tr2World *w=tr2_level_world();int weapon=tr2_inventory_weapon(id),count=w->inventory->count[id];
 if(weapon>1)return w->combat->ammo[weapon]/(id==136?6:1);
 if(id>=143 && id<=147)return count*2;
 return id==151 || id==148 || count>1?count:-1;
}
enum CampaignScreen { PLAY, LOAD_SLOTS, SAVE_SLOTS, RESULTS, HOME_RESULTS, FINAL_RESULTS, CUTSCENE };
static enum CampaignScreen campaign_screen;
#include "tr2_slot_menu.inc"
#include "tr2_statistics.inc"
static void campaign_overlay(void){
 if(campaign_screen==HOME_RESULTS){show_best_times();return;}
 if(campaign_screen==RESULTS || campaign_screen==FINAL_RESULTS){show_statistics();return;}
 int saving=campaign_screen==SAVE_SLOTS;
 int with_auto=!saving && autosave_visible() && slot_levels[TOMB_MANUAL_SLOTS]>=0;
 int count=TOMB_MANUAL_SLOTS+with_auto+restart_visible();
 MenuList list=menu_list(count,slot_row(slot_cursor,with_auto),&slot_first);
 menu_frame(level,textures,130,list.top,380,list.height,1);
 menu_frame(level,textures,132,list.top+2,376,20,1);
 title_text(list.top+18,game_strings[saving?5:4],0);
 if(list.first)title_text(menu_arrow_up(list),"[",0);
 if(list.first+list.visible<count)title_text(menu_arrow_down(list),"]",0);
 for(int i=0;i<list.visible;i++){
  int slot=row_slot(list.first+i,with_auto),y=menu_row(list,i);
  if(slot==slot_cursor)menu_frame(level,textures,140,y-13,360,13,1);
  char label[180];
  if(slot==RESTART_SLOT){title_text(y,"Restart Current Level",0);continue;}
  if(slot_levels[slot]<0){snprintf(label,sizeof label,"- EMPTY SLOT %d -",slot+1);title_text(y,label,0);continue;}
  const char *name=level_names[slot_levels[slot]];
  if(slot==TOMB_MANUAL_SLOTS){snprintf(label,sizeof label,"Autosave - %s",name);name=label;}
  const char *mode=tps_mode_label(slot_modes[slot]);
  int width=menu_text_width(name),space=332-menu_text_width(mode);
  glPushMatrix();glTranslatef(150,0,0);if(width>space)glScalef((float)space/width,1,1);
  menu_text_at(0,y,name,0,0);glPopMatrix();
  font_text_at(title_level,title_textures,490,y,mode,0,-1);
 }
 if(slot_error)title_text(464,pc_strings[saving?7:13],0);
}
static int campaign_input(int key){
 if(campaign_screen==PLAY)return 0;
 unsigned nav=tr2_menu_action(key);
 int confirm=nav==TOMB_RING_SELECT,back=nav==TOMB_RING_BACK;
 int step=nav==TOMB_MENU_UP?-1:nav==TOMB_MENU_DOWN?1:0;
 if(campaign_screen==CUTSCENE || campaign_screen==FINAL_RESULTS || campaign_screen==RESULTS){if(back || confirm)pending_transition=6;return 1;}
 if(campaign_screen==HOME_RESULTS){
  if(back || confirm){launch_level=1;pending_transition=1;}
  else if(step && (step<0 || (title_choice+7<10 && tr2_home_scores()->times[title_choice+7])))title_choice=clamp(title_choice+step,0,3);
  return 1;
 }
 if(death_passport){
  if(back)return 1;
  if(nav==TOMB_RING_RIGHT){campaign_screen=PLAY;title_choice=2;menu_sound(115);return 1;}
 }
 if(back){campaign_screen=PLAY;return 1;}
 if(step){
  int with_auto=campaign_screen==LOAD_SLOTS && autosave_visible() && slot_levels[TOMB_MANUAL_SLOTS]>=0;
  int row=slot_row(slot_cursor,with_auto)+step;
  if(row>=0 && row<TOMB_MANUAL_SLOTS+with_auto+restart_visible()){slot_cursor=row_slot(row,with_auto);scroll_to_slot(with_auto);}
 }
 if(confirm){
  if(campaign_screen==LOAD_SLOTS && slot_cursor!=RESTART_SLOT && slot_levels[slot_cursor]<0)return 1;
  if(slot_cursor!=RESTART_SLOT)remembered_slot=slot_cursor;
  if(campaign_screen==LOAD_SLOTS){
   campaign_screen=PLAY;title_page=return_frame=0;return_item=1;ring_exit=7;
   if(death_passport)menu_sound(111);
   return 1;
  }
  if(write_slot(slot_cursor)){campaign_screen=PLAY;title_page=0;return_frame=0;return_item=1;ring_exit=4;scan_slots();}else slot_error=1;
 }
 return 1;
}
#include "../settings/tr2_menu_settings.inc"
#include "../data/tr2_gameflow.inc"
#include "tr2_campaign_menu.inc"
#include "tr2_menu_input.inc"
#include "tr2_title_draw.inc"
static void selector_draw(int current,unsigned available,int w,int h){
 const char *names[]={"Tomb Raider","Tomb Raider II","Tomb Raider III","Tomb Raider: The Last Revelation","Tomb Raider Chronicles"};
 glViewport(0,0,w,h);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);menu_flat();glDisable(GL_BLEND);
 int vw=w,vh=w*3/4;if(vh>h){vh=h;vw=h*4/3;}glViewport((w-vw)/2,(h-vh)/2,vw,vh);
 menu_frame(level,textures,110,175,420,178,1);title_text(194,"Select Game",0);
 for(int i=0;i<5;i++)title_text((float)(219+i*18),names[i],available&(1u<<i)?i==current:-1);
 title_text(327,"Quit",current==5);
}
void tr2_menu_root(const char *root){snprintf(combined_saves,sizeof combined_saves,"%s/Source/TR2/Combined",root);snprintf(gold_root,sizeof gold_root,"%s/Source/TR2/GM",root);snprintf(asset_root,sizeof asset_root,"%s/Source/TR2/PC",root);snprintf(config_path,sizeof config_path,"%s/Config/TR2/settings.ini",root);for(int s=0;s<2;s++)snprintf(source_roots[s],MAX_PATH,"%s/Source/TR2/%s",root,source_names[s]);}
int tr2_menu_available(void){
 sources_load();
 if(!source_mask[0] || !source_mask[1] || !source_mask[2])return 0;
 if(source_selected[0]==1 || gold_only())return 1;
 const char *files[]={"DATA/TITLE.TR2","DATA/TITLE.PCX","DATA/LEGAL.PCX","DATA/TOMBPC.DAT","DATA/MAIN.SFX","AUDIO/track60.wav","FMV/LOGO.bmv","FMV/ANCIENT.bmv"};
 for(unsigned i=0;i<sizeof files/sizeof *files;i++){FILE *f=asset_open(files[i]);if(!f)return 0;fclose(f);}return 1;
}
int tr2_menu_style(TombLauncherStyle *style){if(!title_init()){title_close();return 0;}style->context=NULL;style->draw_selector=selector_draw;style->vr_menu_threshold=.672;return 1;}
void tr2_menu_style_free(TombLauncherStyle *style){title_close();memset(style,0,sizeof *style);}
#include "../input/tr2_menu_window.inc"
#include "../runtime/tr2_level_flow.inc"
