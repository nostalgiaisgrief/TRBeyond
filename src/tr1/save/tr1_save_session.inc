#include "../../shared/ui/save_slots.h"
static void save_path(char *path,int slot){
 char base[MAX_PATH],folder[MAX_PATH];
 if(custom_campaign_id)custom_path(folder,custom_campaign_id,"SAVES");
 else if(front_test)snprintf(folder,sizeof folder,"%s/build/test-saves",install_root);
 else if(campaign_selected==CAMPAIGN_COMBINED){
  if(source_legacy && source_selected==1)snprintf(base,sizeof base,"%s/saves",install_root);
  else{char root[MAX_PATH];source_base(root,source_selected);snprintf(base,sizeof base,"%s/SAVES",root);}
  CreateDirectoryA(base,NULL);snprintf(folder,sizeof folder,"%s/Combined",base);
 }
 else if(campaign_selected==CAMPAIGN_UB)ub_path(folder,"SAVES");
 else if(source_legacy && source_selected==1)snprintf(folder,sizeof folder,"%s/saves",install_root);
 else {source_base(base,source_selected);snprintf(folder,sizeof folder,"%s/SAVES",base);}
 CreateDirectoryA(folder,NULL);
 if(slot==16)snprintf(path,MAX_PATH,"%s/autosave.tsv",folder);
 else tomb_manual_slot_path(path,MAX_PATH,folder,slot,"tsv");
}
static TombInventory autosave_inventory;
static int autosave_switch_held(size_t index);
static int autosave_level_pending,autosave_switch_pending;
static struct AutosaveSwitch { int16_t goal;uint8_t status; } *autosave_switches;
static size_t autosave_switch_count;
static void autosave_reset(int new_level){
 autosave_inventory=play.inventory;autosave_level_pending=new_level;autosave_switch_pending=0;
 free(autosave_switches);autosave_switch_count=objects.source_count;
 autosave_switches=calloc(autosave_switch_count,sizeof *autosave_switches);
 if(!autosave_switches){autosave_switch_count=0;return;}
 for(size_t i=0;i<autosave_switch_count;i++){
  autosave_switches[i].goal=objects.items[i].actor.goal;
  autosave_switches[i].status=objects.items[i].actor.flags&6;
 }
}
/* Compare committed inventory at tick boundaries, after pickups, receptacles and
   Midas conversion have updated their world state. Selecting a key is not use. */
static int autosave_poll(void){
 if(title_mode || cinema_mode || media_busy)return 0;
 if(play.gameplay_options&TOMB_SAVE_CRYSTALS){autosave_level_pending=autosave_switch_pending=0;return 0;}
 int changed=memcmp(autosave_inventory.quest,play.inventory.quest,sizeof play.inventory.quest)!=0 ||
  autosave_inventory.counts[8]!=play.inventory.counts[8] || autosave_inventory.scion!=play.inventory.scion;
 /* Manual land-switch use leaves idle status and changes its goal. Timed
    automatic returns start active, so must not create a second autosave. */
 for(size_t i=0;i<autosave_switch_count && i<objects.count;i++){
  if(autosave_switch_held(i))continue; /* VR partial pulls are not committed. */
  const TombObject *o=objects.items+i;struct AutosaveSwitch *old=autosave_switches+i;
  if(o->object==55 && !old->status && old->goal!=o->actor.goal)
   autosave_switch_pending=1;
  old->goal=o->actor.goal;old->status=o->actor.flags&6;
 }
 if(!(play.gameplay_options&TOMB_AUTOSAVE) || play.lara.health<=0)autosave_switch_pending=0;
 /* Original/TPS finish Lara's pull before saving the resulting trigger state.
    FPS/VR dispatch the action directly, and do not enter these animations. */
 int switch_due=autosave_switch_pending && play.lara.actor.current!=40 && play.lara.actor.current!=41;
 if(switch_due)autosave_switch_pending=0;
 int due=autosave_level_pending || changed || switch_due;
 autosave_inventory=play.inventory;autosave_level_pending=0;
 if(!due || !(play.gameplay_options&TOMB_AUTOSAVE) || play.lara.health<=0 || objects.progress->complete)return 0;
 char path[MAX_PATH];save_path(path,16);
 int ok=tomb_save_write(path,level_number,&play,&objects,&camera,&level_inventory);
 if(!ok)fprintf(stderr,"Autosave could not be written\n");
 return ok;
}
