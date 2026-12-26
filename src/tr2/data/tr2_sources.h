/* Independent source selection, ordered PC then PS1. */
static char source_roots[2][MAX_PATH];
static char gold_root[MAX_PATH],combined_saves[MAX_PATH];
enum { CAMPAIGN_BASE, CAMPAIGN_GOLD, CAMPAIGN_COMBINED, CAMPAIGN_COUNT };
enum { DRAGON_LAIR=17, COLD_WAR, FOOLS_GOLD, FURNACE, KINGDOM, HOME_SWEET_HOME, VEGAS };
static int campaign_selected,campaign_cursor,campaign_load;
static int gold_available(void){
 char path[MAX_PATH];snprintf(path,sizeof path,"%s/import-manifest.json",gold_root);
 FILE *f=fopen(path,"rb");if(!f)return 0;fclose(f);
 for(int i=0;i<=5;i++){
  if(i)snprintf(path,sizeof path,"%s/DATA/LEVEL%d.TR2",gold_root,i);
  else snprintf(path,sizeof path,"%s/DATA/TITLE.TR2",gold_root);
  f=fopen(path,"rb");if(!f)return 0;fclose(f);
 }return 1;
}
static int source_selected[3],source_mask[3];
static int combined(void){return campaign_selected==CAMPAIGN_COMBINED;}
static int gold_only(void){return campaign_selected==CAMPAIGN_GOLD;}
static int campaign_ps1(void){return !gold_only() && source_selected[0]==1;}
/* Save and menu indices follow the campaign. Level scripts and gameplay use native indices. */
static int combined_gold(int index){
 return combined() && ((index>=COLD_WAR && index<=KINGDOM) || index==VEGAS);
}
static int native_level(int index){
 if(!combined())return index;
 if(index==HOME_SWEET_HOME)return 18;
 if(index==VEGAS)return 5;
 return combined_gold(index)?index-DRAGON_LAIR:index;
}
static const char *level_root(int index){return combined_gold(index)?gold_root:asset_root;}
static const char *campaign_root(int campaign){
 return campaign==CAMPAIGN_GOLD?gold_root:source_roots[source_selected[0]];
}
static int source_test_override=-1;
static int source_preset;
static const char *const tr2_preset_names[]={"Optimal","PC","PS1"};
static int source_choose(int category,int preferred){
 return source_mask[category]&(1<<preferred)?preferred:(source_mask[category]&2?1:0);
}
static int source_preset_value(int preset,int category){return source_choose(category,preset==2 || (preset==0 && category==2));}
static int source_preset_matches(int preset){
 for(int i=0;i<3;i++)if(!(gold_only() && i==0) && source_selected[i]!=source_preset_value(preset,i))return 0;
 return 1;
}
static const char *const source_names[]={"PC","PS1"};
static const char *const source_keys[]={"level_source","music_speech_source","fmv_source"};
static int source_file(int source,const char *relative,const char *magic,int length){
 char path[MAX_PATH],bytes[12];snprintf(path,sizeof path,"%s/%s",source_roots[source],relative);
 FILE *f=fopen(path,"rb");if(!f)return 0;int ok=fread(bytes,1,length,f)==(size_t)length && !memcmp(bytes,magic,length);fclose(f);return ok;
}
static void sources_load(void){
 campaign_selected=GetPrivateProfileIntA("Game","Campaign",0,config_path);
 if(campaign_selected<0 || campaign_selected>=CAMPAIGN_COUNT || (campaign_selected && !gold_available()))campaign_selected=CAMPAIGN_BASE;
 source_mask[0]=source_file(0,"DATA/TITLE.TR2","\x2d\0\0\0",4)?1:0;
 int ps1=source_file(1,"levels.ready","TR2PS1L1",8) && source_file(1,"DATA/MAIN.SFX","RIFF",4) && source_file(1,"DATA/TOMBPSX.DAT","\3\0\0\0",4);
 static const char *const levels[]={"TITLE","ASSAULT","WALL","BOAT","VENICE","OPERA","RIG","PLATFORM","UNWATER","KEEL","LIVING","DECK","SKIDOO","MONASTRY","CATACOMB","ICECAVE","EMPRTOMB","FLOATING","XIAN","HOUSE","CUT1","CUT2","CUT3","CUT4"};
 for(unsigned i=0;i<sizeof levels/sizeof *levels;i++){char path[80];snprintf(path,sizeof path,"DATA/%s.TR2",levels[i]);if(!source_file(1,path,"\x2d\0\0\0",4))ps1=0;}
 static const char *const pictures[]={"PIXUS/TITLEUS","PIXUS/LEGALUS","PIX/MANSION","PIX/CHINA","PIX/VENICE","PIX/RIG","PIX/TITAN","PIX/TIBET"};
 for(unsigned i=0;i<sizeof pictures/sizeof *pictures;i++){char path[96];snprintf(path,sizeof path,"Pictures/%s.tbi",pictures[i]);if(!source_file(1,path,"TRBIMG1\0",8))ps1=0;}
 for(int i=1;i<=9;i++){char path[96];snprintf(path,sizeof path,"Pictures/PIX/CREDIT%02d.tbi",i);if(!source_file(1,path,"TRBIMG1\0",8))ps1=0;}
 if(ps1)source_mask[0]|=2;
 source_mask[1]=source_mask[2]=0;
 for(int s=0;s<2;s++){
  int music=1,movies=1;char path[80];
  for(int track=2;track<=61;track++){snprintf(path,sizeof path,"AUDIO/track%02d.wav",track);if(!source_file(s,path,"RIFF",4))music=0;}
  static const char *const names[]={"ANCIENT","CRASH","END","JEEP","LANDING","LOGO","MODERN","MS"};
  for(int i=0;i<8;i++){snprintf(path,sizeof path,"FMV/%s.bmv",names[i]);if(!source_file(s,path,"TRBMOV1\0",8))movies=0;}
  if(music)source_mask[1]|=1<<s;if(movies)source_mask[2]|=1<<s;
 }
 for(int i=0;i<3;i++){
  int s=GetPrivateProfileIntA("Game",source_keys[i],i==2,config_path);
  if(s<0 || s>1 || !(source_mask[i]&(1<<s)))s=(source_mask[i]&1)?0:((source_mask[i]&2)?1:0);
  source_selected[i]=s;
 }
 source_preset=GetPrivateProfileIntA("Game","SourcePreset",0,config_path);
 if(source_preset<0 || source_preset>2 || !source_preset_matches(source_preset))source_preset=-1;
 if(source_test_override>=0 && source_test_override<=1 && (source_mask[0]&(1<<source_test_override)))source_selected[0]=source_test_override;
 tr2_audio_music_root(source_roots[source_selected[1]]);
 snprintf(asset_root,sizeof asset_root,"%s",campaign_root(campaign_selected));
}
static void sources_save(void){
 char value[16];snprintf(value,sizeof value,"%d",source_preset);WritePrivateProfileStringA("Game","SourcePreset",value,config_path);
 for(int i=0;i<3;i++)WritePrivateProfileStringA("Game",source_keys[i],source_selected[i]?"1":"0",config_path);
}
