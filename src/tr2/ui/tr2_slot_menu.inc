#include "../../shared/ui/save_slots.h"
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
