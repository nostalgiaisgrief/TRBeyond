#include "shooter_common.h"
/* Title state machine. The 60 Hz item rules are in tr2_menu_motion.h. */
#include "tr2_menu_audio.h"
static int intro_active,intro_skip;
static unsigned pad_previous;
#include "new_game_options.h"
#include "gun_power.h"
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
static uint16_t flow_words[32768],flow_after_level[256];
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
#include "save_slots.h"
static int slots_available,remembered_slot;
enum { SLOT_ROWS=10 };
static int slot_levels[TOMB_MANUAL_SLOTS+1],slot_modes[TOMB_MANUAL_SLOTS+1],slot_cursor,slot_first,slot_error;
static void slot_path(char path[MAX_PATH],int slot){
 char folder[MAX_PATH];if(movie_test)snprintf(folder,sizeof folder,"build/tr2-%sslot-test",campaign_selected?"gold-":"");else snprintf(folder,sizeof folder,"%s/SAVES",asset_root);
 if(slot==TOMB_MANUAL_SLOTS){snprintf(path,MAX_PATH,"%s/autosave.sav",folder);return;}
 tomb_manual_slot_path(path,MAX_PATH,folder,slot,"sav");
}
static int autosave_visible(void){
 return !home_session || (tr2_level_world()->level->custom.options&TR2_AUTOSAVE);
}
static int write_slot(int slot){
 char path[MAX_PATH],folder[MAX_PATH];slot_path(path,slot);
 snprintf(folder,sizeof folder,"%s",path);*strrchr(folder,'/')=0;CreateDirectoryA(folder,NULL);
 return tr2_level_save(path,current_level);
}
static void write_autosave(void){
 if(!write_slot(TOMB_MANUAL_SLOTS))fprintf(stderr,"TR2B could not write autosave\n");
}
static int scan_slots(void){
 int first=-1;for(int i=0;i<=TOMB_MANUAL_SLOTS;i++){char path[MAX_PATH];slot_path(path,i);slot_levels[i]=tr2_slot_level(path);slot_modes[i]=tr2_slot_mode(path);if(slot_levels[i]>=(int)level_count)slot_levels[i]=-1;if(slot_levels[i]>=0 && (i==TOMB_MANUAL_SLOTS?autosave_visible():first<0))first=i;}
 slots_available=first>=0;return first;
}
static int slot_row(int slot,int with_auto){
 return with_auto?(slot==TOMB_MANUAL_SLOTS?0:slot+1):slot;
}
static void scroll_to_slot(int with_auto){
 int row=slot_row(slot_cursor,with_auto);
 slot_first=clamp(slot_first,row-SLOT_ROWS+1,row);
}
static void open_slots(int saving){
 int first=scan_slots();if(!saving && first<0)return;
 campaign_screen=saving?SAVE_SLOTS:LOAD_SLOTS;slot_cursor=saving?(remembered_slot<TOMB_MANUAL_SLOTS?remembered_slot:0):(slot_levels[remembered_slot]>=0 && (remembered_slot<TOMB_MANUAL_SLOTS || autosave_visible())?remembered_slot:first);slot_error=0;
 slot_first=0;scroll_to_slot(!saving && autosave_visible());
}
/* Requester (4257a0) and text background (440b60), in 640x480 coordinates. */
static void statistics_frame(const Tr2Level *font,const GLuint *pages){
 menu_frame(font,pages,166,267,308,166,1);
 menu_frame(font,pages,168,269,304,16,1);
}
static void show_statistics(void){
 const Tr2World *w=tr2_level_world();Tr2Inventory saved;Tr2Combat combat;const Tr2Inventory *v=w->inventory;const Tr2Combat *g=w->combat;
 if(campaign_screen==RESULTS){tr2_level_completed_stats(&saved,&combat);v=&saved;g=&combat;}
 int final=campaign_screen==FINAL_RESULTS;
 Tr2CampaignTotals totals=final?tr2_campaign_totals():(Tr2CampaignTotals){
  .ticks=v->ticks,.distance=v->distance,.kills=v->kills,.shots=g->shots,.hits=g->hits,.medipacks=v->medipacks
 };
 char values[7][64];unsigned ticks=totals.ticks,metres=totals.distance/445;
 snprintf(values[0],sizeof values[0],"%02u:%02u:%02u",ticks/108000,ticks/1800%60,ticks/30%60);
 /* Final statistics 426a39..426a80: demo levels are already excluded by
    flow_read; exclude training and the final two secret-free levels too. */
 unsigned secret_total=campaign_selected?12:level_count>3?3*(level_count-3):0;
 if(final)snprintf(values[1],sizeof values[1],"%u %.40s %u",totals.secrets,game_strings[76],secret_total);
 else if(v->secrets&7){
  char *out=values[1];
  for(int i=0;i<3;i++)if(v->secrets&(1<<i))*out++=(char)(127+i);else{memset(out,' ',3);out+=3;}
  *out=0;
 }else snprintf(values[1],sizeof values[1],"%.63s",game_strings[69]);
 snprintf(values[2],sizeof values[2],"%u",totals.kills);
 snprintf(values[3],sizeof values[3],"%u",totals.shots);
 snprintf(values[4],sizeof values[4],"%u",totals.hits);
 snprintf(values[5],sizeof values[5],"%u.%u",totals.medipacks/2,totals.medipacks&1?5:0);
 if(metres<1000)snprintf(values[6],sizeof values[6],"%um",metres);
 else snprintf(values[6],sizeof values[6],"%u.%02ukm",metres/1000,metres%100);
 statistics_frame(title_level,title_textures);
 title_text(284,campaign_screen==FINAL_RESULTS?game_strings[75]:level_names[current_level],0);
 static const int labels[]={59,60,62,63,64,67,66};
 for(int row=0;row<7;row++){
  int y=312+row*18;menu_text_at(176,y,game_strings[labels[row]],0,0);
  menu_text_at(464,y,values[row],0,-1);
 }
}
static void open_level_results(void){
 campaign_screen=RESULTS;home_playing=0;menu_reset();
 /* 41fa60 sets the completion cue; 44c827 plays it once. */
 tr2_audio_cut_music(41);
}
static void show_best_times(void){
  /* 426320 / requester 4257a0: seven 18-pixel rows, width 304,
     bottom anchor -32. Original game strings 70, 71, 72. */
  const Tr2AssaultScores *scores=tr2_home_scores();int y=312;
  statistics_frame(level,textures);
  title_text(284,"BEST TIMES",0);
  if(!scores->times[0])title_text((float)y,"No Times Set",0);
  for(int i=title_choice;i<10 && i<title_choice+7 && scores->times[i];i++,y+=18){
   char label[64],time[32];unsigned ticks=scores->times[i];
   snprintf(label,sizeof label,"%2d: Finish %u",i+1,scores->finishes[i]);
   snprintf(time,sizeof time,"%02u:%02u.%-2u",ticks/1800,(ticks/30)%60,(ticks%30)/3);
   menu_text_at(176,(float)y,label,0,0);menu_text_at(464,(float)y,time,0,-1);
  }
}
static int row_slot(int row,int with_auto){
 return with_auto?(row?row-1:TOMB_MANUAL_SLOTS):row;
}
static void campaign_overlay(void){
 if(campaign_screen==HOME_RESULTS){show_best_times();return;}
 if(campaign_screen==RESULTS || campaign_screen==FINAL_RESULTS){show_statistics();return;}
 int saving=campaign_screen==SAVE_SLOTS;
 /* Passport requester at 0x465620: width 296, line height 18, bottom offset -32. */
 int with_auto=!saving && autosave_visible();
 int first_y=480-32-10-SLOT_ROWS*18;
 menu_frame(level,textures,170,first_y-45,300,40+18*SLOT_ROWS,1);
 menu_frame(level,textures,172,first_y-43,296,16,1);
 title_text(first_y-28,game_strings[saving?5:4],0);
 for(int i=0;i<SLOT_ROWS;i++){
  int slot=row_slot(slot_first+i,with_auto),selected=slot==slot_cursor;
  int y=first_y+i*18;
  int available=saving || slot_levels[slot]>=0;

  if(selected)menu_frame(level,textures,176,y-15,288,16,1);
  const char *name=slot_levels[slot]>=0?level_names[slot_levels[slot]]:pc_strings[15];char label[180];
  if(slot==TOMB_MANUAL_SLOTS){snprintf(label,sizeof label,"Autosave - %s",name);name=label;}
  const char *mode=tps_mode_label(slot_modes[slot]);
  int name_width=menu_text_width(name),space=280-(slot_levels[slot]>=0?menu_text_width(mode)+8:0);
  /* Mode names need more room than the original numeric save counter. Keep
     its column and requester dimensions; fit only overflowing level labels. */
  glPushMatrix();glTranslatef(180,0,0);if(name_width>space)glScalef((float)space/name_width,1,1);menu_text_at(0,y,name,available?0:-1,0);glPopMatrix();
  if(slot_levels[slot]>=0)font_text_at(title_level,title_textures,460,y,mode,0,-1);
 }
 if(slot_error)title_text(464,pc_strings[saving?7:13],0);
}
static int campaign_input(int key){
 if(campaign_screen==PLAY)return 0;
 int confirm=key==VK_RETURN || game_match(8,key),back=key==VK_ESCAPE || key==VK_DECIMAL;
 int step=(control_menu_direction(0,key) || (tr2_shooter.mode && key=='W'))?-1:(control_menu_direction(1,key) || (tr2_shooter.mode && key=='S'))?1:0;
 if(campaign_screen==CUTSCENE || campaign_screen==FINAL_RESULTS || campaign_screen==RESULTS){if(back || confirm)pending_transition=6;return 1;}
 if(campaign_screen==HOME_RESULTS){
  if(back || confirm){launch_level=1;pending_transition=1;}
  else if(step && (step<0 || (title_choice+7<10 && tr2_home_scores()->times[title_choice+7])))title_choice=clamp(title_choice+step,0,3);
  return 1;
 }
 if(death_passport){
  if(back)return 1;
  if(control_menu_direction(3,key)){campaign_screen=PLAY;title_choice=2;menu_sound(115);return 1;}
 }
 if(back){campaign_screen=PLAY;return 1;}
 if(step){
  int with_auto=campaign_screen==LOAD_SLOTS && autosave_visible();
  for(int row=slot_row(slot_cursor,with_auto)+step;row>=0 && row<TOMB_MANUAL_SLOTS+with_auto;row+=step){
   int slot=row_slot(row,with_auto);
   if(campaign_screen==SAVE_SLOTS || slot_levels[slot]>=0){slot_cursor=slot;scroll_to_slot(with_auto);break;}
  }
 }
 if(confirm){
  remembered_slot=slot_cursor;
  if(campaign_screen==LOAD_SLOTS){
   campaign_screen=PLAY;title_page=return_frame=0;return_item=1;ring_exit=7;
   if(death_passport)menu_sound(111);
   return 1;
  }
  if(write_slot(slot_cursor)){campaign_screen=PLAY;title_page=0;return_frame=0;return_item=1;ring_exit=4;scan_slots();}else slot_error=1;
 }
 return 1;
}
static void filtering_apply(void){
 if(title_level)for(uint32_t i=0;i<title_level->tile_count;i++)tr2_texture_filter(title_textures[i],title_filtering);
 tr2_home_texture_filtering(title_filtering);
}
/* Resolution, aspect lock, frame cap, filtering, distance, water, background, gun/flare, transparency. */
static const int visual_presets[3][9]={
 {0,0,0,1,DRAW_SMOOTH_FOG,2,1,1,1},
 {2,1,2,1,DRAW_ORIGINAL,0,0,0,0},
 {3,1,2,0,DRAW_ORIGINAL,1,1,1,1}
};
static int visual_preset_matches(int preset){
 const int *p=visual_presets[preset];
 return title_resolution==p[0] && title_force43==p[1] && title_framerate==p[2] && title_filtering==p[3] && title_draw_distance==p[4] && title_water_style==p[5] && title_inventory_background==p[6] && title_gun_flare_style==p[7] && title_texture_effects==p[8];
}
static void visual_preset_apply(int preset){
 const int *p=visual_presets[preset];visual_preset=preset;
 title_resolution=p[0];title_force43=p[1];title_framerate=p[2];title_filtering=p[3];title_draw_distance=p[4];title_water_style=p[5];title_inventory_background=p[6];title_gun_flare_style=p[7];title_texture_effects=p[8];
 tr2_home_texture_effects(title_texture_effects);
 tr2_home_gun_flare_style(title_gun_flare_style);
 tr2_home_resolution(title_resolution);tr2_home_force43(title_force43);filtering_apply();tr2_home_draw_distance(title_draw_distance);tr2_home_water_style(title_water_style);
}
static void settings_save(void){
 if(!config_path[0])return;
 sources_save();
 char value[32];snprintf(value,sizeof value,"%d",visual_preset);WritePrivateProfileStringA("Display","VisualPreset",value,config_path);
 snprintf(value,sizeof value,"%d",title_music);WritePrivateProfileStringA("Sound","Music",value,config_path);
 snprintf(value,sizeof value,"%d",title_effects);WritePrivateProfileStringA("Sound","Effects",value,config_path);
 snprintf(value,sizeof value,"%d",title_framerate);WritePrivateProfileStringA("Display","FramerateLimit",value,config_path);
 snprintf(value,sizeof value,"%d",title_resolution);WritePrivateProfileStringA("Display","Resolution",value,config_path);
 snprintf(value,sizeof value,"%d",title_force43);WritePrivateProfileStringA("Display","Force43",value,config_path);
 snprintf(value,sizeof value,"%d",title_draw_distance);WritePrivateProfileStringA("Display","DrawDistance",value,config_path);
 snprintf(value,sizeof value,"%d",title_water_style);WritePrivateProfileStringA("Display","WaterStyle",value,config_path);
 snprintf(value,sizeof value,"%d",title_texture_effects);WritePrivateProfileStringA("Display","TextureEffects",value,config_path);
 snprintf(value,sizeof value,"%d",title_gun_flare_style);WritePrivateProfileStringA("Display","GunFlareStyle",value,config_path);
 snprintf(value,sizeof value,"%d",title_inventory_background);WritePrivateProfileStringA("Display","InventoryBackground",value,config_path);
 snprintf(value,sizeof value,"%d",title_filtering);WritePrivateProfileStringA("Display","TextureFiltering",value,config_path);
 control_settings(1);tps_settings(1);
}
static void settings_load(void){
 sources_load();
 title_music=clamp(GetPrivateProfileIntA("Sound","Music",10,config_path),0,10);
 title_effects=clamp(GetPrivateProfileIntA("Sound","Effects",10,config_path),0,10);
 title_framerate=GetPrivateProfileIntA("Display","FramerateLimit",0,config_path);if(title_framerate<0 || title_framerate>2)title_framerate=0;
 title_resolution=GetPrivateProfileIntA("Display","Resolution",0,config_path);if(title_resolution<0 || title_resolution>3)title_resolution=0;
 tr2_home_resolution(title_resolution);
 title_force43=GetPrivateProfileIntA("Display","Force43",0,config_path);if(title_force43<0 || title_force43>1)title_force43=0;
 tr2_home_force43(title_force43);
 title_filtering=GetPrivateProfileIntA("Display","TextureFiltering",1,config_path);if(title_filtering<0 || title_filtering>1)title_filtering=1;
 filtering_apply();
 title_water_style=GetPrivateProfileIntA("Display","WaterStyle",2,config_path);if(title_water_style<0 || title_water_style>2)title_water_style=0;
 tr2_home_water_style(title_water_style);
 title_texture_effects=GetPrivateProfileIntA("Display","TextureEffects",GetPrivateProfileIntA("Display","TransparencyStyle",title_water_style!=0,config_path),config_path)==1;
 tr2_home_texture_effects(title_texture_effects);
 title_gun_flare_style=GetPrivateProfileIntA("Display","GunFlareStyle",1,config_path)==1;
 tr2_home_gun_flare_style(title_gun_flare_style);
 title_inventory_background=GetPrivateProfileIntA("Display","InventoryBackground",1,config_path);
 if(title_inventory_background<0 || title_inventory_background>1)title_inventory_background=0;
 title_draw_distance=GetPrivateProfileIntA("Display","DrawDistance",DRAW_SMOOTH_FOG,config_path);if(title_draw_distance<0 || title_draw_distance>=DRAW_DISTANCE_COUNT)title_draw_distance=DRAW_SMOOTH_FOG;
 tr2_home_draw_distance(title_draw_distance);
 visual_preset=GetPrivateProfileIntA("Display","VisualPreset",0,config_path);
 if(visual_preset<0 || visual_preset>2 || !visual_preset_matches(visual_preset))visual_preset=-1;
 control_settings(0);tps_settings(0);
}
static int read_labels(const unsigned char *p,size_t size,size_t *pos,unsigned count,int cypher,char *out,size_t stride,size_t limit){
 if(count>1024 || *pos+count*2+2>size)return 0;const unsigned char *offset=p+*pos;*pos+=count*2;
 unsigned bytes=tr2_u16(p+*pos);*pos+=2;if(bytes>size-*pos)return 0;
 for(unsigned i=0;i<count;i++){unsigned at=tr2_u16(offset+2*i),j=0;if(at>=bytes)return 0;
  while(at+j<bytes && (p[*pos+at+j]^cypher)){if(j+1>=limit)return 0;out[i*stride+j]=(char)(p[*pos+at+j]^cypher);j++;}
  if(at+j==bytes)return 0;out[i*stride+j]=0;
 }*pos+=bytes;return 1;
}
static int flow_read(void){
 int ps1=campaign_ps1();
 size_t size;unsigned char *p=asset_read(ps1?"DATA/TOMBPSX.DAT":"DATA/TOMBPC.DAT",&size);if(!p)return 0;
 int ok=0;intro_count=0;memset(flow_movies,0,sizeof flow_movies);
 if(size<390 || tr2_u32(p)!=3 || tr2_u16(p+260)!=128)goto done;
 const unsigned char *h=p+262;unsigned levels=tr2_u16(h+64),movies=tr2_u16(h+70);size_t pos=390;
 unsigned demos=tr2_u16(h+74);
 if(levels<3 || tr2_u16(h+72)>32 || levels>256 || demos>levels-2 || movies>32)goto done;
 level_count=levels-demos;title_track=tr2_u16(h+76);tr2_audio_set_secret_track(h[122]);
 unsigned counts[]={levels,tr2_u16(h+66),tr2_u16(h+68),movies,levels,tr2_u16(h+72)};
 for(int table=0;table<6;table++){
  unsigned n=counts[table];if(n>1024 || (ps1 && table==1 && n>256) || pos+n*2+2>size)goto done;const unsigned char *offsets=p+pos;pos+=n*2;unsigned bytes=tr2_u16(p+pos);pos+=2;if(bytes>size-pos)goto done;
  for(unsigned i=0;i<n;i++){unsigned off=tr2_u16(offsets+i*2);if(off>=bytes)goto done;
   if(table==0 || table==3 || table==4 || table==5 || (ps1 && table==1)){
    char *dest=table==0?level_names[i]:table==1?loading_pictures[i]:table==3?flow_movies[i]:table==5?cut_files[i]:level_files[i];unsigned j=0;
    for(;j<127 && off+j<bytes;j++){unsigned char c=p[pos+off+j]^h[120];if(!c)break;dest[j]=c=='\\'?'/':(char)c;}
    if(j==127 || off+j==bytes)goto done;dest[j]=0;
    if(ps1 && table!=0){if(dest[0]=='/')memmove(dest,dest+1,strlen(dest));for(char *q=dest;*q;q++)if(*q>='a' && *q<='z')*q-=32;char *ext=strrchr(dest,'.');if(ext && (table==4 || table==5))strcpy(ext,".TR2");}
    if(table!=0 && (strstr(dest,"..") || strchr(dest,':') || dest[0]=='/'))goto done;
    if(table==3){char *ext=strrchr(dest,'.');if(strncmp(dest,"FMV/",4) || !ext || strlen(ext)!=4)goto done;strcpy(ext,".bmv");}
   }
  }pos+=bytes;
 }
 if(pos+(levels+1)*2+2>size)goto done;
 const unsigned char *scripts=p+pos;unsigned start=tr2_u16(p+pos),stop=tr2_u16(p+pos+2);pos+=(levels+1)*2;unsigned bytes=tr2_u16(p+pos);pos+=2;
 if(bytes>size-pos || start>stop || stop>bytes || ((start|stop)&1))goto done;
 if(bytes&1)goto done;
 for(unsigned i=0;i<bytes/2;i++)flow_words[i]=tr2_u16(p+pos+2*i);
 memset(rewards,0,sizeof rewards);
 for(unsigned level_id=0;level_id<level_count;level_id++){
  unsigned at=tr2_u16(scripts+2*(level_id+1)),end=level_id+2<=levels?tr2_u16(scripts+2*(level_id+2)):bytes;
  if(at>end || end>bytes || ((at|end)&1))goto done;
  level_movie[level_id]=-1;level_music[level_id]=0;int found=0;
  entry_sunset[level_id]=entry_flags[level_id]=entry_item[level_id]=entry_extra[level_id]=0;
  while(end-at>=2){
   unsigned op=tr2_u16(p+pos+at);at+=2;
   if(op==14 || op==22){entry_flags[level_id]|=op==14?1:2;continue;}
   if(op==11){entry_sunset[level_id]=1;continue;}
   if(op==13 || op==21)continue;
   if(end-at<2)goto done;
   unsigned value=tr2_u16(p+pos+at);at+=2;
   if(op==4){found=value==(unsigned)level_id;break;}
   if(op==3){if(value>=movies || level_movie[level_id]>=0)goto done;level_movie[level_id]=(int)value;}
   else if(op==10)level_music[level_id]=(int)value;
   else if(op==18 && value<27)rewards[level_id][value]++;
   else if(op==18 && value>=1019 && value<=1026)entry_item[level_id]=value<1023?174+(int)value-1019:193+(int)value-1023;
   else if(op==19)entry_extra[level_id]=value;
   else if(op!=17 && op!=20 && !(ps1 && op==12))goto done;
  }
  if(!found)goto done;
  flow_after_level[level_id]=(uint16_t)(at/2);
  int ended=0;
  while(at<end){
   unsigned op=flow_words[at/2];at+=2;
   if(op==FLOW_END){ended=at==end;break;}
   if(op==FLOW_RESULTS || op==FLOW_FINALE)continue;
   if(end-at<2)goto done;
   unsigned value=flow_words[at/2];at+=2;
   if(op==FLOW_CUT){if(value>=counts[5])goto done;}
   else if(op==FLOW_MOVIE){if(value>=movies)goto done;}
   else if(op!=FLOW_TRACK && op!=FLOW_ANGLE)goto done;
  }
  if(!ended)goto done;
 }
 /* Original frontend sequence: opcode 3 plays an FMV; opcode 9 ends. */
 for(unsigned i=start;i<stop;i+=2){unsigned op=tr2_u16(p+pos+i);if(op==9){ok=1;break;}if(op!=3 || i+4>stop || intro_count==32)goto done;i+=2;unsigned movie=tr2_u16(p+pos+i);if(movie>=movies)goto done;intro_movies[intro_count++]=movie;}
 if(ok){
  pos+=bytes+demos*2+(ps1?movies*8:0);if(pos+2>size)goto done_bad;unsigned strings=tr2_u16(p+pos);pos+=2;
  if(strings<77 || strings>96 || !read_labels(p,size,&pos,strings,h[120],game_strings[0],128,128) || !read_labels(p,size,&pos,ps1?80:41,h[120],pc_strings[0],128,128))goto done_bad;
  for(int slot=0;slot<10;slot++)if(!read_labels(p,size,&pos,levels,h[120],item_labels[0][slot],sizeof item_labels[0],96))goto done_bad;
 }
done:free(p);return ok;
done_bad:free(p);return 0;
}
static int title_init(void){
 if(title_level)return 1;char path[MAX_PATH],error[256];asset_path(path,"DATA/TITLE.TR2");
 level=title_level=tr2_load(path,error,sizeof error);if(!level){fprintf(stderr,"TR2: %s\n",error);return 0;}
 init_geometry();memcpy(title_textures,textures,sizeof textures);
 if(!title_picture())return 0;return 1;
}
static void title_close(void){
 reflection_close();
 tomb_render_surface_free(&title_surface);
 tomb_render_surface_free(&title_aspect_surface);
 if(title_level){glDeleteTextures((GLsizei)title_level->tile_count,title_textures);tr2_free(title_level);}
 if(title_background)glDeleteTextures(1,&title_background);
 if(title_alternate_background)glDeleteTextures(1,&title_alternate_background);
 title_alternate_background=0;
 title_background=0;level=title_level=NULL;memset(textures,0,sizeof textures);memset(title_textures,0,sizeof title_textures);
}
static int page_frame(void){return ring_id(title_selection)==133?14+5*title_choice:menu_descriptor(ring_id(title_selection))->open;}
static int page_ready(void){const RingItem *i=ring_items+ring_id(title_selection);return i->lift==16 && i->yaw==menu_descriptor(ring_id(title_selection))->yaw && i->frame==page_frame();}
static int item_busy(void){return ring_switch || turn_ticks || turning || return_item || ring_exit || ring_open<1 || (title_page && !page_ready());}
static int level_enabled(int index){return index==0?(!campaign_selected && home_available):level_available[index];}
static int default_level(void){
 if(level_available[1])return 1;
 for(int i=0;i<(int)level_count;i++)if(level_enabled(i))return i;
 return -1;
}
static int campaign_change(int selected){
 if(selected<0 || selected>1 || (selected && !gold_available()))return 0;
 if(selected==campaign_selected)return 1;
 int previous=campaign_selected;title_close();campaign_selected=selected;
 snprintf(asset_root,sizeof asset_root,"%s",selected?gold_root:source_roots[source_selected[0]]);
 if(!title_init() || !flow_read() || !audio_reload_bank()){
  title_close();campaign_selected=previous;
  snprintf(asset_root,sizeof asset_root,"%s",previous?gold_root:source_roots[source_selected[0]]);
  if(!title_init() || !flow_read())return 0;
 }
 for(unsigned i=0;i<level_count;i++){FILE *f=asset_open(level_files[i]);level_available[i]=f!=NULL;if(f)fclose(f);}
 home_available=!campaign_selected && level_available[0];scan_slots();
 if(config_path[0])WritePrivateProfileStringA("Game","Campaign",campaign_selected?"1":"0",config_path);
 return campaign_selected==selected;
}
static void new_game_input(int back,int up,int down,int sideways,int confirm){
 if(back){
  if(new_game_page==ENHANCEMENTS)new_game_page=GAMEPLAY;
  else if(new_game_page==STARTING_LEVEL && gameplay_row==GAMEPLAY_CUSTOMISE)new_game_page=ENHANCEMENTS;
  else new_game_page--;menu_sound(112);return;}
 if(new_game_page==CAMPAIGN){
  if(up || down)campaign_cursor=clamp(campaign_cursor+down-up,0,gold_available()?1:0);
  if(confirm && campaign_change(campaign_cursor)){
   selected_level=default_level();menu_sound(111);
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
 int rows=new_game_page==ENHANCEMENTS?(start_cheats==2?FUN_COUNT+1:start_cheats==1?CHEAT_COUNT+8:ENHANCEMENT_COUNT+1):new_game_page==STARTING_LEVEL?(int)level_count-campaign_selected:new_game_page==GAMEPLAY?GAMEPLAY_COUNT:4;
 int role=new_game_page==CAMPAIGN,visible=rows>20?20:rows;
 int wide=new_game_page==ENHANCEMENTS && start_cheats==1;
 int top=(480-40-18*(visible+role))/2;
 menu_frame(level,textures,wide?30:130,top,wide?580:380,40+18*(visible+role),1);
 menu_frame(level,textures,wide?32:132,top+2,wide?576:376,20,1);if(new_game_page==ENHANCEMENTS){
  if(enhancement_row<0)menu_frame(level,textures,wide?40:140,top+4,wide?560:360,16,1);
  title_text(top+18,custom_headings[start_cheats],0);
 }else title_text(top+18,headings[new_game_page],0);
 if(role)title_text(top+38,"Singleplayer",0);
 for(int row=0;row<visible;row++){
  int y=top+38+18*(row+role);
  int index=row+(new_game_page==STARTING_LEVEL?campaign_selected:0);
  int enabled=new_game_page==STARTING_LEVEL?level_enabled(index):new_game_page==GAMEPLAY || new_game_page==ENHANCEMENTS || (new_game_page==MODE?row<2:row==0 || (row==1 && gold_available()));
  int selected=new_game_page==STARTING_LEVEL?selected_level-campaign_selected:new_game_page==GAMEPLAY?gameplay_row:new_game_page==ENHANCEMENTS?enhancement_row:new_game_page==MODE?selected_mode:campaign_cursor;
  const char *name=new_game_page==CAMPAIGN?campaigns[row]:new_game_page==MODE?new_game_modes[row]:new_game_page==GAMEPLAY?new_game_gameplay[row]:level_names[index];
  char option[80];
  if(new_game_page==ENHANCEMENTS){
   if(row==(start_cheats==2?FUN_COUNT:start_cheats==1?CHEAT_COUNT+7:ENHANCEMENT_COUNT))name="Start Game";
   else if(start_cheats==2){snprintf(option,sizeof option,"%s: %s",fun_names[row],selected_options&fun_bits[row]?"On":"Off");name=option;}
   else if(start_cheats==1 && row<CHEAT_COUNT){snprintf(option,sizeof option,"%s: %s",cheat_names[row],cheat_value(selected_options,row));name=option;}
   else if(start_cheats==1){static const char *const modes[]={"Default","On","Off"};snprintf(option,sizeof option,"Start with %s: %s",gun_names[row-CHEAT_COUNT],modes[starting_weapons[row-CHEAT_COUNT]]);name=option;}
   else{snprintf(option,sizeof option,"%s: %s",enhancement_names[row],selected_options&enhancement_bits[row]?"On":"Off");name=option;}
  }
  if(row==selected && enabled)menu_frame(level,textures,wide?40:140,y-14,wide?560:360,16,1);
  title_text(y,name,enabled?0:-1);
 }
}
static void open_inventory_ring(int ring){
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
 if(category==0 && campaign_selected)return 1; /* Gold has only PC levels. */
 if(category<0 || category>=3 || selected<0 || selected>1 || !(source_mask[category]&(1<<selected)))return 0;
 if(source_selected[category]==selected)return 1;
 int previous=source_selected[category];source_selected[category]=selected;
 if(category==0 && !campaign_selected){
  audio_close();title_close();snprintf(asset_root,sizeof asset_root,"%s",source_roots[selected]);
  if(!title_init() || !flow_read()){
   title_close();source_selected[0]=previous;source_preset=-1;snprintf(asset_root,sizeof asset_root,"%s",source_roots[previous]);
   if(!title_init() || !flow_read()){running=0;return 0;}
  }
  for(int i=0;i<(int)level_count;i++){FILE *f=asset_open(level_files[i]);level_available[i]=f!=NULL;if(f)fclose(f);}home_available=level_available[0];scan_slots();
  audio_open();audio_title((int)title_track);
 }
 if(category==1){tr2_audio_music_root(source_roots[selected]);audio_close();audio_open();audio_title((int)title_track);}
 return source_selected[category]==selected;
}
static void control_pause(void){
 if(!home_playing || campaign_screen!=PLAY || intro_active || tr2_level_world()->cinematic_active || tr2_home_dead())return;
 game_paused=!game_paused;memset(home_keys,0,sizeof home_keys);control_pad_blocked|=control_pad_raw;control_pad_held=0;
 tr2_home_interpolation_reset();tr2_audio_pause(game_paused);control_pad_silence();
}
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
 int left=control_menu_direction(2,key) || (tr2_shooter.mode && key=='A'),right=control_menu_direction(3,key) || (tr2_shooter.mode && key=='D'),up=control_menu_direction(0,key) || (tr2_shooter.mode && key=='W'),down=control_menu_direction(1,key) || (tr2_shooter.mode && key=='S'),confirm=key==VK_RETURN || game_match(8,key);
 if(death_passport){
  if(title_choice==2 && left && slots_available){title_choice=0;menu_sound(115);}
  else if(title_choice==2 && confirm){title_page=0;return_frame=29;return_item=1;ring_exit=2;menu_sound(111);}
  return;
 }
 if(new_game_page){new_game_input(key==VK_ESCAPE || key==VK_DECIMAL || game_match(13,key),up,down,right-left,confirm);return;}
 if(key==VK_ESCAPE || key==VK_DECIMAL || game_match(13,key)){if(title_page){return_frame=title_page==1 && title_choice==2?29:0;title_page=0;return_item=1;ring_held_key=0;menu_sound(112);}else if(home_session){ring_exit=4;ring_held_key=0;menu_sound(112);}return;}
 if(!title_page){
  if(home_session && !lock_ring && (up || down)){
   int next=game_ring==MAIN_RING?(up?KEY_RING:OPTION_RING):((game_ring==KEY_RING && down) || (game_ring==OPTION_RING && up)?MAIN_RING:game_ring);
   if(next!=game_ring && (next!=KEY_RING || owned_count[1])){ring_memory[game_ring]=title_selection;ring_target=next;ring_switch=1;switch_pitch=up?1:-1;ring_held_key=0;menu_sound(112);return;}
  }
  if(left || right){if(ring_count()<2)return;title_selection=(title_selection+(right?ring_count()-1:1))%ring_count();turn_ticks=24;turning=1;ring_held_key=key;menu_sound(108);}
  else if(confirm && !title_disabled(ring_id(title_selection))){title_choice=0;title_page=ring_id(title_selection)==153?7:ring_id(title_selection)==121?8:home_session && game_ring!=OPTION_RING?9:title_selection==0?1:title_selection==1?4:title_selection==4?(home_session?CHEATS_PAGE:5):3;if(title_page==4 && home_session)controls_mode=tr2_shooter.mode;if(title_page==CHEATS_PAGE){ingame_cheats=0;title_choice=-1;}menu_sound(ring_selection_sound(ring_id(title_selection)));}
 }else if(title_page==1){
  if((left || up) && title_choice>0){title_choice--;menu_sound(115);}else if((right || down) && title_choice<2){title_choice++;menu_sound(115);}
  else if(confirm && title_choice==0){if(!home_session && gold_available()){campaign_load=1;campaign_cursor=campaign_selected;new_game_page=CAMPAIGN;}else open_slots(0);}
  else if(confirm && title_choice==1 && home_session && current_level>0)open_slots(1);
  else if(confirm && title_choice==1 && !home_session && default_level()>=0){memset(starting_weapons,0,sizeof starting_weapons);selected_options=0;gameplay_row=start_cheats=0;enhancement_row=-1;selected_level=default_level();campaign_load=0;campaign_cursor=campaign_selected;new_game_page=CAMPAIGN;menu_sound(111);}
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
   if(title_choice==0 && (left || right || confirm))tps_layout=!tps_layout;
   else if(title_choice==1 && (left || right || confirm))tps_aim[tps_layout]=!tps_aim[tps_layout];
   else if(title_choice>=2 && title_choice<(tps_layout?14:12) && confirm){control_capture=(tps_layout?tps_pad_rows:tps_key_rows)[title_choice-2];control_pad_blocked|=control_pad_raw;control_pad_held=0;}
   else if(tps_layout && title_choice>=14 && (left || right || confirm)){
    int *values[]={&tps_vibration,&tps_sensitivity,&tps_invert,&tps_move_deadzone,&tps_look_deadzone},row=title_choice-14;
    if(row==0 || row==2)*values[row]=!*values[row];else *values[row]=clamp(*values[row]+(left?-5:5),row==1?5:0,row>=3?95:100);
   }settings_save();return;
  }
  if(up && title_choice> -1)title_choice--;if(down && title_choice<control_rows()-1)title_choice++;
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
  if(count>1 && !turn_ticks && ring_held_key && !title_page && !return_item && !ring_exit && ring_open==1){int direction=(control_menu_direction(2,ring_held_key) || (tr2_shooter.mode && ring_held_key=='A'))?1:-1;title_selection=(title_selection+direction+count)%count;delta=direction*2*PI/count;turn_ticks=24;menu_sound(108);}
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
static GLuint title_backdrop(void){
 /* Match TR1B: preview the highlighted campaign, retain it during setup,
    and show the base title again outside the campaign setup pages. */
 int selected=new_game_page==CAMPAIGN?campaign_cursor:new_game_page>=MODE?campaign_selected:0;
 if(selected==campaign_selected)return title_background;
 if(!title_alternate_background){
  const char *root=selected?gold_root:source_roots[source_selected[0]];
  picture_load_from(root,!selected && source_selected[0]==1,"DATA/TITLE.PCX",&title_alternate_background);
 }
 return title_alternate_background?title_alternate_background:title_background;
}
static void title_scene(int full_w,int full_h){
 reflection_ready=0;
 glViewport(0,0,width,height);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 if(home_session)inventory_background();
 int vw=full_w,vh=full_w*3/4;if(vh>full_h){vh=full_h;vw=full_h*4/3;}
 vw=(int)((int64_t)vw*width/full_w);vh=(int)((int64_t)vh*height/full_h);glViewport((width-vw)/2,(height-vh)/2,vw,vh);
 if(!home_session){menu_flat();glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,title_backdrop());glColor3f(1,1,1);
 glBegin(GL_QUADS);glTexCoord2f(0,0);glVertex2i(0,0);glTexCoord2f(1,0);glVertex2i(640,0);glTexCoord2f(1,1);glVertex2i(640,480);glTexCoord2f(0,1);glVertex2i(0,480);glEnd();}
 if(new_game_page || (campaign_screen!=PLAY && campaign_screen!=LOAD_SLOTS && campaign_screen!=SAVE_SLOTS))return;
 menu_projection();
 if(title_texture_effects)for(int i=0;i<ring_count() && !reflection_ready;i++){
  int id=ring_id(i);const Tr2Level *assets=home_session && game_ring!=OPTION_RING?tr2_ring_assets(id,NULL):level;
  const uint8_t *m=tr2_model(assets,id);
  if(m)for(unsigned j=0;j<tr2_u16(m+4);j++)if(tr2_reflective_face(assets,tr2_u16(m+6)+j,0,-1)){reflection_capture();break;}
 }
 for(int i=0;i<ring_count();i++){
  int id=ring_id(i);
  if(home_session && game_ring!=OPTION_RING)level=tr2_ring_assets(id,textures);
  draw_ring_item(id,i*2*PI/ring_count()-title_angle);
 }
 level=title_level;memcpy(textures,title_textures,sizeof textures);
}
static void title_ui(void){
 int vw=width,vh=width*3/4;if(vh>height){vh=height;vw=height*4/3;}glViewport((width-vw)/2,(height-vh)/2,vw,vh);menu_flat();
 if(campaign_screen!=PLAY){campaign_overlay();glViewport(0,0,width,height);return;}
 if(new_game_page){new_game_draw();glViewport(0,0,width,height);return;}
 if(home_session && ring_open==1 && !turning && !return_item && !ring_exit && !title_page){
  if(game_ring!=OPTION_RING){int quantity=item_quantity(ring_pickup(title_selection));if(quantity>=0){char text[32];snprintf(text,sizeof text,"%d",quantity);menu_text_at(384,424,text,0,1);}}
  title_text(26,game_strings[game_ring==KEY_RING?2:game_ring==OPTION_RING?1:0],0);
  if(!lock_ring && (game_ring==OPTION_RING || (game_ring==MAIN_RING && owned_count[1]))){menu_text_at(20,28,"[",0,0);menu_text_at(620,28,"[",0,-1);}
  if(!lock_ring && game_ring!=OPTION_RING){menu_text_at(20,465,"]",0,0);menu_text_at(620,465,"]",0,-1);}
 }
 /* The photograph retains its caption while lifting and while inspected.
    Confirmation clears title_page as the item returns and the ring closes. */
 if(title_page==5 && !ring_exit){title_text(464,ring_name(title_selection),0);glViewport(0,0,width,height);return;}
 if(title_page && !page_ready())return;
 if(!title_page){if(ring_open==1 && !turning && !return_item && !ring_exit)title_text(464,ring_name(title_selection),title_disabled(ring_id(title_selection))?-1:0);}
 else if(title_page==1)title_text(464,title_choice==0?"Load Game":title_choice==1?(home_session?"Save Game":"New Game"):(home_session?"Exit to Title":"Exit Game"),(title_choice==0 && !slots_available && (home_session || !gold_available())) || (title_choice==1 && (home_session?!current_level:(default_level()<0)))?-1:0);
 else if(title_page==CHEATS_PAGE){
  int rows=ingame_cheats==2?FUN_COUNT:ingame_cheats==1?CHEAT_COUNT+8:ENHANCEMENT_COUNT,top=(480-42-18*rows)/2,can_skip=current_level || tr2_home_campaign_exit();
  menu_frame(level,textures,ingame_cheats==1?30:130,top,ingame_cheats==1?580:380,42+18*rows,1);
  if(title_choice<0)menu_frame(level,textures,ingame_cheats==1?40:140,top+4,ingame_cheats==1?560:360,16,1);
  title_text(top+18,custom_headings[ingame_cheats],0);
  for(int row=0;row<rows;row++){
   char label[64];int y=top+39+18*row,enabled=ingame_cheats!=1 || row || can_skip;
   if(ingame_cheats==2)snprintf(label,sizeof label,"%s: %s",fun_names[row],tr2_level_world()->level->custom.options&fun_bits[row]?"On":"Off");
   else if(!ingame_cheats)snprintf(label,sizeof label,"%s: %s",enhancement_names[row],
       tr2_level_world()->level->custom.options&enhancement_bits[row]?"On":"Off");
   else if(row>=1 && row<=CHEAT_COUNT)snprintf(label,sizeof label,"%s: %s",cheat_names[row-1],cheat_value(tr2_level_world()->level->custom.options,row-1));
   else if(row>CHEAT_COUNT)snprintf(label,sizeof label,"Give %s",gun_names[row-CHEAT_COUNT-1]);
   else snprintf(label,sizeof label,"Skip Level");
   if(row==title_choice && enabled)menu_frame(level,textures,ingame_cheats==1?40:140,y-14,ingame_cheats==1?560:360,16,1);
   title_text(y,label,enabled?0:-1);
  }
 }
 else if(title_page==8 && current_level){show_statistics();}
 else if(title_page==8){
  show_best_times();
 }else if(title_page==3){
  char text[32];menu_frame(level,textures,248,194,144,85,1);menu_frame(level,textures,250,196,140,16,1);title_text(210,"Sound",0);
  menu_frame(level,textures,254,226+25*title_choice,132,16,1);snprintf(text,sizeof text,"| %2d",title_music);title_text(240,text,0);snprintf(text,sizeof text,"} %2d",title_effects);title_text(265,text,0);
 }else if(title_page==7){
  /* TR2B has no Colour Depth option; keep TR1B's shared label indices. */
  static const int settings[]={0,1,2,3,4,6,7,8,12,13,14,9,10,11};
  int rows=home_session?10:14,first=home_session?1:0,top=home_session?61:3;
  menu_frame(level,textures,90,(float)top,460,(float)(42+26*rows),1);
  menu_frame(level,textures,92,(float)(top+2),456,22,1);
  title_text((float)(top+18),"Detail Levels",0);
  for(int row=0;row<rows;row++){
   int setting=settings[first+row];float y=(float)(top+46+26*row);
   char line[128];const char *value;
   if(title_choice==row)menu_frame(level,textures,96,y-14,448,20,1);
   if(setting<2){int preset=setting?visual_preset:source_preset;value=preset<0?"Custom":tr2_preset_names[preset];}
   else if(setting==14)value=title_texture_effects?"PS1":"PC";
   else if(setting==13)value=title_gun_flare_style?"PS1":"PC";
   else if(setting==12)value=title_inventory_background?"PS1":"PC";
   else if(setting>=9)value=setting==9 && campaign_selected?"PC (Golden Mask)":source_names[source_selected[setting-9]];
   else value=setting==7?draw_distance_names[title_draw_distance]:setting==8?(title_water_style==2?"PC+PS1":title_water_style==1?"PS1":"PC"):setting==2?resolution_labels[title_resolution]:setting==3?(title_force43?"On":"Off"):setting==6?(title_filtering?"On":"Off"):title_framerate==0?"Off":title_framerate==1?"60":"30";
   snprintf(line,sizeof line,"%s: %s",setting==14?"Texture Effects":setting==13?"Gun / Flare Style":setting==12?"Inventory Background":detail_option_labels[setting],value);menu_text_at(110,y,line,0,0);
  }
 }else if(title_page==4 && controls_mode){
  int first=title_choice>10?title_choice-10:0;
  menu_frame(level,textures,120,95,400,290,1);title_text(118,"Third Person Shooter",title_choice<0?1:0);
  for(int row=first;row<tps_rows() && row<first+11;row++){
   char value[48];const char *name;
   if(!row){name="Controller";snprintf(value,sizeof value,"%s",tps_layout?"Gamepad":"Keyboard and Mouse");}
   else if(row==1){name="Aim Method";snprintf(value,sizeof value,"%s",tps_aim[tps_layout]?"Lock On":"Free Aim");}
   else if(row<(tps_layout?14:12)){
    int action=(tps_layout?tps_pad_rows:tps_key_rows)[row-2];name=tps_layout?(action==11?"Action Alt":control_pad_names[action]):control_names[action];
    if(control_capture==action)snprintf(value,sizeof value,"?");
    else if(tps_layout)control_pad_label(tps_pad_keys[action],value);
    else if(tps_keys[action]==VK_LBUTTON || tps_keys[action]==VK_RBUTTON || tps_keys[action]==VK_MBUTTON)snprintf(value,sizeof value,"%s Mouse",tps_keys[action]==VK_LBUTTON?"Left":tps_keys[action]==VK_RBUTTON?"Right":"Middle");
    else control_key_name(tps_keys[action],value);
   }else{
    const char *names[]={"Vibration","Look Sensitivity","Invert Vertical Look","Movement Deadzone","Look Deadzone"};int values[]={tps_vibration,tps_sensitivity,tps_invert,tps_move_deadzone,tps_look_deadzone},n=row-14;name=names[n];
    if(n==0 || n==2)snprintf(value,sizeof value,"%s",values[n]?"On":"Off");else snprintf(value,sizeof value,"%d",values[n]);
   }
   menu_text_at(135,146+19*(row-first),name,0,0);menu_text_at(330,146+19*(row-first),value,title_choice==row,0);
  }
  if(first)title_text(132,"[",0);if(first+11<tps_rows())title_text(356,"]",0);
  if(control_capture>=0)title_text(377,"Press a control - Escape cancels",0);
 }else if(title_page==4){
  int first=title_choice>10?title_choice-10:0;
  menu_frame(level,textures,120,95,400,290,1);
  title_text(118,"Original",title_choice<0?1:0);
  for(int row=first;row<control_rows() && row<first+11;row++){
   char value[48];const char *name;int selected=title_choice==row;
   if(!row){name="Controller";snprintf(value,sizeof value,"%s",control_layout?"Gamepad":"Keyboard");}
   else if(control_layout && row==15){name="Vibration";snprintf(value,sizeof value,"%s",control_vibration?"On":"Off");}
   else{name=control_layout?control_pad_names[row-1]:control_names[row-1];
    if(control_capture==row-1)snprintf(value,sizeof value,"?");
    else if(control_layout)control_pad_label(control_pad_keys[row-1],value);
    else control_key_name(control_keys[row-1],value);
   }
   menu_text_at(145,146+19*(row-first),name,0,0);
   menu_text_at(365,146+19*(row-first),value,selected?1:0,0);
  }
  if(first>0)title_text(132,"[",0);
  if(first+11<control_rows())title_text(356,"]",0);
  if(control_capture>=0)title_text(377,"Press a control - Escape cancels",0);
 }
 glViewport(0,0,width,height);
}
static void title_render(void){
 int window_w=width,window_h=height;
 if(width<1 || height<1)return;
 if(title_force43)tomb_render_fit43(&width,&height);
 int full_w=width,full_h=height;
 tr2_resolution_extent(title_resolution,full_w,full_h,&width,&height);
 title_scene(full_w,full_h);
 if(width!=full_w || height!=full_h)tomb_render_enlarge(&title_surface,width,height,full_w,full_h);
 width=full_w;height=full_h;title_ui();glViewport(0,0,width,height);
 /* Original 422495/4240ff: medipack highlight/selection displays health,
    but ring rotation and opening/closing do not. Use the gameplay HUD scale. */
 if(inventory_health_visible())tr2_home_inventory_health(width,height,inventory_health_ticks<6);
 tomb_render_center(&title_aspect_surface,width,height,window_w,window_h);
 width=window_w;height=window_h;
}
static void selector_draw(int current,unsigned available,int w,int h){
 const char *names[]={"Tomb Raider","Tomb Raider II","Tomb Raider III","Tomb Raider: The Last Revelation","Tomb Raider Chronicles"};
 glViewport(0,0,w,h);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);menu_flat();glDisable(GL_BLEND);
 int vw=w,vh=w*3/4;if(vh>h){vh=h;vw=h*4/3;}glViewport((w-vw)/2,(h-vh)/2,vw,vh);
 menu_frame(level,textures,110,175,420,178,1);title_text(194,"Select Game",0);
 for(int i=0;i<5;i++)title_text((float)(219+i*18),names[i],available&(1u<<i)?i==current:-1);
 title_text(327,"Quit",current==5);
}
void tr2_menu_root(const char *root){snprintf(gold_root,sizeof gold_root,"%s/Source/TR2/GM",root);snprintf(asset_root,sizeof asset_root,"%s/Source/TR2/PC",root);snprintf(config_path,sizeof config_path,"%s/Config/TR2/settings.ini",root);for(int s=0;s<2;s++)snprintf(source_roots[s],MAX_PATH,"%s/Source/TR2/%s",root,source_names[s]);}
int tr2_menu_available(void){
 sources_load();
 if(!source_mask[0] || !source_mask[1] || !source_mask[2])return 0;
 if(source_selected[0]==1 || campaign_selected)return 1;
 const char *files[]={"DATA/TITLE.TR2","DATA/TITLE.PCX","DATA/LEGAL.PCX","DATA/TOMBPC.DAT","DATA/MAIN.SFX","AUDIO/track60.wav","FMV/LOGO.bmv","FMV/ANCIENT.bmv"};
 for(unsigned i=0;i<sizeof files/sizeof *files;i++){FILE *f=asset_open(files[i]);if(!f)return 0;fclose(f);}return 1;
}
int tr2_menu_style(TombLauncherStyle *style){if(!title_init()){title_close();return 0;}style->context=NULL;style->draw_selector=selector_draw;style->vr_menu_threshold=.672;return 1;}
void tr2_menu_style_free(TombLauncherStyle *style){title_close();memset(style,0,sizeof *style);}
static LRESULT CALLBACK title_window(HWND w,UINT msg,WPARAM key,LPARAM info){
 if(msg==WM_INPUT){
  RAWINPUT raw;UINT bytes=sizeof raw;
  if(GetRawInputData((HRAWINPUT)info,RID_INPUT,&raw,&bytes,sizeof(RAWINPUTHEADER))==sizeof raw && raw.header.dwType==RIM_TYPEMOUSE && tr2_shooter.mode && home_playing && !game_paused && !intro_active && GetActiveWindow()==w && !(raw.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)){
   if(tr2_tps_active(tr2_level_world()->level)){tps_device=0;tr2_tps_mouse(raw.data.mouse.lLastX,raw.data.mouse.lLastY);}
  }return DefWindowProcA(w,msg,key,info);
 }
 if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP || msg==WM_RBUTTONDOWN || msg==WM_RBUTTONUP || msg==WM_MBUTTONDOWN || msg==WM_MBUTTONUP){
  int k=msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP?VK_LBUTTON:msg==WM_RBUTTONDOWN || msg==WM_RBUTTONUP?VK_RBUTTON:VK_MBUTTON;
  int down=msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN || msg==WM_MBUTTONDOWN;home_keys[k]=(unsigned char)down;if(down)title_key(k);return 0;
 }
 if(msg==WM_CLOSE){running=0;return 0;}if(msg==WM_SETCURSOR && LOWORD(info)==HTCLIENT){SetCursor(NULL);return TRUE;}
 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_PAINT){PAINTSTRUCT p;BeginPaint(w,&p);EndPaint(w,&p);return 0;}
 if(msg==WM_KILLFOCUS){memset(home_keys,0,sizeof home_keys);ring_held_key=0;pad_previous=~0u;control_pad_blocked|=control_pad_raw;control_pad_held=0;control_pad_silence();return 0;}
 if(msg==WM_SYSKEYDOWN && key==VK_F4){running=0;return 0;}
 if(msg==WM_SYSKEYDOWN && key==VK_RETURN && (info&(1L<<29))){if(!(info&(1L<<30)))host->fullscreen(w);return 0;}
 if(msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN){key=(WPARAM)tr2_message_key((int)key,(uint32_t)info);if(key<256)home_keys[key]=1;if(!(info&(1L<<30)))title_key((int)key);return 0;}
 if(msg==WM_KEYUP || msg==WM_SYSKEYUP){key=(WPARAM)tr2_message_key((int)key,(uint32_t)info);if(key<256)home_keys[key]=0;if((int)key==ring_held_key)ring_held_key=0;return 0;}
 return DefWindowProcA(w,msg,key,info);
}
static int pump(void){
 MSG msg;while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)running=0;TranslateMessage(&msg);DispatchMessageA(&msg);}
 RECT r;GetClientRect(host->window,&r);width=r.right>0?r.right:1;height=r.bottom>0?r.bottom:1;
 int focused=GetActiveWindow()==host->window && !IsIconic(host->window);
 int context=!focused?-1:intro_active?4:game_paused?3:home_playing?1:2;
 uint64_t pressed=control_pad_poll(focused,context);
 tps_controller_frame(focused && home_playing && !game_paused && !intro_active && tr2_shooter.mode && tr2_tps_active(tr2_level_world()->level));
 if(focused && home_playing && !game_paused && !intro_active && tr2_shooter.mode){RECT clip=r;POINT p={0,0};ClientToScreen(host->window,&p);OffsetRect(&clip,p.x,p.y);ClipCursor(&clip);}else ClipCursor(NULL);
 if(!focused)return 0;
 if(control_capture>=0 && title_page==4){
  if(controls_mode?tps_layout:control_layout)for(int code=0;code<TR2_PAD_CODES;code++)if(pressed&(UINT64_C(1)<<code)){
   if(controls_mode)tps_bind(control_capture,code,1);else control_pad_bind(control_capture,code);control_capture=-1;settings_save();menu_sound(111);break;
  }
  return 1;
 }
 if(intro_active){if(pressed&((UINT64_C(1)<<SDL_GAMEPAD_BUTTON_EAST)|(UINT64_C(1)<<SDL_GAMEPAD_BUTTON_START)))intro_skip=1;return 1;}
 if(game_pad_action(pressed,TR2_PAD_PAUSE) && home_playing){control_pause();return 1;}
 if(game_paused)return 1;
 if(home_playing && campaign_screen==PLAY){
  if(game_pad_action(pressed,TR2_PAD_INVENTORY))title_key(VK_ESCAPE);
  if(tr2_home_dead() && pressed)tr2_home_death_input();return 1;
 }
 if(pressed&(UINT64_C(1)<<SDL_GAMEPAD_BUTTON_SOUTH)){title_key(VK_RETURN);ring_held_key=0;}
 if((pressed&(UINT64_C(1)<<SDL_GAMEPAD_BUTTON_EAST)) || game_pad_action(pressed,TR2_PAD_INVENTORY)){title_key(VK_ESCAPE);ring_held_key=0;}
 unsigned nav=0;const int codes[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT};
 const int keys[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT};
 for(int i=0;i<4;i++)if(control_pad_held&(UINT64_C(1)<<codes[i]))nav|=1u<<i;
 Uint64 now=SDL_GetTicks();int repeat=nav && (nav!=control_pad_repeat || now>=control_pad_repeat_at);
 if(repeat){control_pad_repeat_at=now+(nav!=control_pad_repeat?350:100);for(int i=0;i<4;i++)if(nav&(1u<<i)){title_key(keys[i]);ring_held_key=0;}}
 control_pad_repeat=nav;return 1;
}
static int capture_image(const char *path){
 unsigned char *p=malloc((size_t)width*height*3);if(!p)return 0;glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,p);
 FILE *f=fopen(path,"wb");if(!f){free(p);return 0;}fprintf(f,"P6\n%d %d\n255\n",width,height);
 for(int y=height-1;y>=0;y--)fwrite(p+(size_t)y*width*3,3,(size_t)width,f);int ok=!ferror(f);fclose(f);free(p);return ok;
}

static uint32_t home_input(void){
 if(game_paused)return 0;
 /* A tap is handled on keydown. While held, TR2 polls in number-row order
    and takes the first owned weapon. */
 if(home_playing && campaign_screen==PLAY && !intro_active){
  for(int n=0;n<7;n++)if(home_keys['1'+n] && tr2_quick_weapon(quick_weapon_items[n]))break;
 }
 if(home_session && tr2_shooter.mode)return tps_input();
 const uint32_t bits[]={TR2_FORWARD,TR2_BACK,TR2_LEFT,TR2_RIGHT,TR2_STEP_LEFT,TR2_STEP_RIGHT,TR2_WALK,TR2_JUMP,TR2_ACTION,32,0x80000,TR2_LOOK,TR2_ROLL,tr2_home_dead()?256u:0u};
 uint32_t input=0;for(int action=0;action<14;action++)for(int key=0;key<256;key++)if(home_keys[key] && control_matches(action,key)){input|=bits[action];break;}
 input|=control_pad_input();
 if(tr2_home_dead() && (home_keys[VK_ESCAPE] || home_keys[VK_RETURN]))input|=256;
 return input;
}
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
 if(!campaign_ps1())return 1;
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
 int loaded=tr2_level_start(asset_root,level_files[index],index,entry_flags[index],entry_item[index],entry_extra[index],campaign_home,carry,launch_options,launch_weapons);loading_end();if(!loaded)return 0;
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
  int index=slot_levels[slot_cursor];char path[MAX_PATH];slot_path(path,slot_cursor);
  int loaded=0;if(index>=0 && index<(int)level_count && loading_begin(index)){loaded=tr2_level_restore(asset_root,level_files[index],index,path);loading_end();}
  if(!loaded){slot_error=1;
   ring_exit=0;ring_open=1;title_page=1;title_choice=0;campaign_screen=LOAD_SLOTS;
   RingItem *passport=ring_items+133;
   passport->lift=16;passport->frame=14;passport->display_frame=14;
   passport->yaw=menu_descriptor(133)->yaw;passport->closed=passport->lowering=0;
   ring_history=0;
   return 1;}
  launch_options=tr2_level_world()->level->custom.options;audio_close();begin_level_flow(index);
  tr2_home_level_name(level_names[index],0);return 1;
 }
 if(transition==5){tr2_level_remember();return resume_level_flow();}
 if(transition==6)return resume_level_flow();
 if(transition==1){
  int index=launch_level,from_home=launch_campaign_home;launch_level=launch_campaign_home=0;audio_close();
  if(campaign_screen==HOME_RESULTS){tr2_home_close();home_session=home_playing=0;campaign_screen=PLAY;}
  if(start_campaign_level(index,0,from_home))return 1;
  level_available[index]=0;if(!index)home_available=0;return return_to_title();
 }
 return return_to_title();
}
