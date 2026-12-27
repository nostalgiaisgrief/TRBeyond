/* Independent TR3 source categories. Gameplay script remains the PC authority. */
enum { TR3_SOURCE_LEVEL, TR3_SOURCE_MUSIC, TR3_SOURCE_FMV, TR3_SOURCE_COUNT };
static int tr3_sources[TR3_SOURCE_COUNT],tr3_source_ready[TR3_SOURCE_COUNT];
static char tr3_ps1_root[MAX_PATH];
static const char *const tr3_source_keys[]={"level_source","music_source","fmv_source"};
static const char *const tr3_source_labels[]={"Level Source","Music Source","FMV Source"};
static int tr3_source_change(int category);
static int tr3_source_file(const char *relative,const char *magic,size_t length){
 char path[MAX_PATH],bytes[8];snprintf(path,sizeof path,"%s/%s",tr3_ps1_root,relative);
 FILE *f=fopen(path,"rb");if(!f)return 0;int ok=length<=sizeof bytes && fread(bytes,1,length,f)==length && !memcmp(bytes,magic,length);fclose(f);return ok;
}
static void tr3_sources_load(const char *root){
 snprintf(tr3_ps1_root,sizeof tr3_ps1_root,"%s/Source/TR3/PS1",root);
 for(int i=0;i<TR3_SOURCE_COUNT;i++){
  char path[MAX_PATH];snprintf(path,sizeof path,"%s/%s.ready",tr3_ps1_root,tr3_source_keys[i]);
  tr3_source_ready[i]=GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES;
  const char *files[]={"DATA/TITLE.TR2","audio/cdaudio.wad","fmv/LOGO.RPL"};
  const char *magic[]={"\x38\0\x18\xff","\0","TRBMOV1\0"};const size_t lengths[]={4,1,8};
  tr3_source_ready[i]=tr3_source_ready[i] && tr3_source_file(files[i],magic[i],lengths[i]);
  tr3_sources[i]=GetPrivateProfileIntA("Game",tr3_source_keys[i],0,tr3_config_path)==1 && tr3_source_ready[i];
 }
 if(tr3_sources[TR3_SOURCE_LEVEL] && !tr3_source_file("pix/TITLEUK.BMP","BM",2))tr3_sources[TR3_SOURCE_LEVEL]=0;
}
static void tr3_sources_save(void){
 WritePrivateProfileStringA("Game","picture_source",NULL,tr3_config_path);
 for(int i=0;i<TR3_SOURCE_COUNT;i++)WritePrivateProfileStringA("Game",tr3_source_keys[i],tr3_sources[i]?"1":"0",tr3_config_path);
}
static int tr3_source_category(const char *name){
 /* Pictures use the same source as the level. */
 if(!_strnicmp(name,"audio",5) && (name[5]=='/' || name[5]=='\\'))return TR3_SOURCE_MUSIC;
 if(!_strnicmp(name,"fmv",3) && (name[3]=='/' || name[3]=='\\'))return TR3_SOURCE_FMV;
 if(!_stricmp(name,"data/tombpc.dat") || !_stricmp(name,"data\\tombpc.dat"))return -1;
 return TR3_SOURCE_LEVEL;
}
