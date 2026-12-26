#include "../../shared/ui/save_slots.h"
static int slots_available,remembered_slot;
enum { SLOT_ROWS=10 };
static int slot_levels[TOMB_MANUAL_SLOTS+1],slot_modes[TOMB_MANUAL_SLOTS+1],slot_cursor,slot_first,slot_error;
enum { RESTART_SLOT=-1 };
static int campaign_has_saves[CAMPAIGN_COUNT],expansion_available;
static int can_restart(void){return combined() && home_session && current_level>0;}
static int restart_visible(void){return can_restart() && campaign_screen==LOAD_SLOTS;}
static void campaign_slot_path(char path[MAX_PATH],int campaign,int slot){
 char folder[MAX_PATH];
 if(movie_test)snprintf(folder,sizeof folder,"build/tr2-%sslot-test",campaign==CAMPAIGN_COMBINED?"combined-":campaign==CAMPAIGN_GOLD?"gold-":"");
 else snprintf(folder,sizeof folder,"%s/SAVES",campaign==CAMPAIGN_COMBINED?combined_saves:campaign_root(campaign));
 if(slot==TOMB_MANUAL_SLOTS){snprintf(path,MAX_PATH,"%s/autosave.sav",folder);return;}
 tomb_manual_slot_path(path,MAX_PATH,folder,slot,"sav");
}
static void slot_path(char path[MAX_PATH],int slot){campaign_slot_path(path,campaign_selected,slot);}
static int campaign_enabled(int campaign){
 return campaign>=0 && campaign<CAMPAIGN_COUNT && (!campaign || expansion_available) && (!campaign_load || campaign_has_saves[campaign]);
}
static void choose_load_campaign(void){
 campaign_load=1;campaign_cursor=campaign_selected;
 int first=-1;
 for(int campaign=0;campaign<CAMPAIGN_COUNT;campaign++){
  campaign_has_saves[campaign]=0;
  int limit=campaign==CAMPAIGN_COMBINED?VEGAS+1:campaign==CAMPAIGN_GOLD?6:19;
  for(int slot=0;slot<=TOMB_MANUAL_SLOTS;slot++){
   char path[MAX_PATH];campaign_slot_path(path,campaign,slot);
   int index=tr2_slot_level(path);
   if(index>=0 && index<limit){campaign_has_saves[campaign]=1;break;}
  }
  if(first<0 && campaign_enabled(campaign))first=campaign;
 }
 if(first>=0 && !campaign_enabled(campaign_cursor))campaign_cursor=first;
 new_game_page=CAMPAIGN;
}
static int autosave_visible(void){
 return !home_session || (tr2_level_world()->level->custom.options&TR2_AUTOSAVE);
}
static int write_slot(int slot){
 char path[MAX_PATH],folder[MAX_PATH];slot_path(path,slot);
 if(combined() && !movie_test)CreateDirectoryA(combined_saves,NULL);
 snprintf(folder,sizeof folder,"%s",path);*strrchr(folder,'/')=0;CreateDirectoryA(folder,NULL);
 return tr2_level_save(path,current_level);
}
static void write_autosave(void){
 if(!write_slot(TOMB_MANUAL_SLOTS))fprintf(stderr,"TR2B could not write autosave\n");
}
static int scan_slots(void){
 int first=-1;for(int i=0;i<=TOMB_MANUAL_SLOTS;i++){char path[MAX_PATH];slot_path(path,i);slot_levels[i]=tr2_slot_level(path);slot_modes[i]=tr2_slot_mode(path);if(slot_levels[i]>=(int)level_count)slot_levels[i]=-1;if(slot_levels[i]>=0 && (i==TOMB_MANUAL_SLOTS?autosave_visible():first<0))first=i;}
 slots_available=first>=0 || can_restart();return first;
}
static int slot_row(int slot,int with_auto){
 if(slot==RESTART_SLOT)return 0;
 return restart_visible()+(with_auto?(slot==TOMB_MANUAL_SLOTS?0:slot+1):slot);
}
static void scroll_to_slot(int with_auto){
 int row=slot_row(slot_cursor,with_auto);
 slot_first=clamp(slot_first,row-SLOT_ROWS+1,row);
}
static void open_slots(int saving){
 int first=scan_slots();if(!saving && !slots_available)return;
 campaign_screen=saving?SAVE_SLOTS:LOAD_SLOTS;slot_cursor=saving?(remembered_slot<TOMB_MANUAL_SLOTS?remembered_slot:0):(slot_levels[remembered_slot]>=0 && (remembered_slot<TOMB_MANUAL_SLOTS || autosave_visible())?remembered_slot:first);slot_error=0;
 slot_first=0;scroll_to_slot(!saving && autosave_visible() && slot_levels[TOMB_MANUAL_SLOTS]>=0);
}
