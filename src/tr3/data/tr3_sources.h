/* Independent TR3 source categories. Gameplay script remains the PC authority. */
static int tr3_sources[4],tr3_source_ready[4];
static char tr3_ps1_root[MAX_PATH];
static const char *const tr3_source_keys[]={"level_source","picture_source","music_source","fmv_source"};
static const char *const tr3_source_labels[]={"Level Source","Picture Source","Music Source","FMV Source"};
static int tr3_source_change(int category);
static int tr3_source_file(const char *relative,const char *magic,size_t length){
 char path[MAX_PATH],bytes[8];snprintf(path,sizeof path,"%s/%s",tr3_ps1_root,relative);
 FILE *f=fopen(path,"rb");if(!f)return 0;int ok=length<=sizeof bytes && fread(bytes,1,length,f)==length && !memcmp(bytes,magic,length);fclose(f);return ok;
}
static void tr3_sources_load(const char *root){
 snprintf(tr3_ps1_root,sizeof tr3_ps1_root,"%s/Source/TR3/PS1",root);
 for(int i=0;i<4;i++){
  char path[MAX_PATH];snprintf(path,sizeof path,"%s/%s.ready",tr3_ps1_root,tr3_source_keys[i]);
  tr3_source_ready[i]=GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES;
  const char *files[]={"DATA/TITLE.TR2","pix/TITLEUK.BMP","audio/cdaudio.wad","fmv/LOGO.RPL"};
  const char *magic[]={"\x38\0\x18\xff","BM","\0","TRBMOV1\0"};const size_t lengths[]={4,2,1,8};
  tr3_source_ready[i]=tr3_source_ready[i] && tr3_source_file(files[i],magic[i],lengths[i]);
  tr3_sources[i]=GetPrivateProfileIntA("Game",tr3_source_keys[i],0,tr3_config_path)==1 && tr3_source_ready[i];
 }
}
static void tr3_sources_save(void){
 for(int i=0;i<4;i++)WritePrivateProfileStringA("Game",tr3_source_keys[i],tr3_sources[i]?"1":"0",tr3_config_path);
}
static int tr3_source_category(const char *name){
 if(!_strnicmp(name,"pix",3) && (name[3]=='/' || name[3]=='\\'))return 1;
 if(!_strnicmp(name,"audio",5) && (name[5]=='/' || name[5]=='\\'))return 2;
 if(!_strnicmp(name,"fmv",3) && (name[3]=='/' || name[3]=='\\'))return 3;
 if(!_stricmp(name,"data/tombpc.dat") || !_stricmp(name,"data\\tombpc.dat"))return -1;
 return 0;
}
