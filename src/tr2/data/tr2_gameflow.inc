static int read_labels(const unsigned char *p,size_t size,size_t *pos,unsigned count,int cypher,char *out,size_t stride,size_t limit){
 if(count>1024 || *pos+count*2+2>size)return 0;const unsigned char *offset=p+*pos;*pos+=count*2;
 unsigned bytes=tr2_u16(p+*pos);*pos+=2;if(bytes>size-*pos)return 0;
 for(unsigned i=0;i<count;i++){unsigned at=tr2_u16(offset+2*i),j=0;if(at>=bytes)return 0;
  while(at+j<bytes && (p[*pos+at+j]^cypher)){if(j+1>=limit)return 0;out[i*stride+j]=(char)(p[*pos+at+j]^cypher);j++;}
  if(at+j==bytes)return 0;out[i*stride+j]=0;
 }*pos+=bytes;return 1;
}
static int flow_read_source(const char *root,int ps1){
 char path[MAX_PATH];snprintf(path,sizeof path,"%s/DATA/%s",root,ps1?"TOMBPSX.DAT":"TOMBPC.DAT");
 size_t size;unsigned char *p=read_asset_file(fopen(path,"rb"),&size);if(!p)return 0;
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
/* Both original scripts use level numbers starting at one. Preserve the
   base movie/cutscene tables and insert only Gold's playable entries. */
typedef struct {
 char name[128],file[128],labels[10][96],picture[128];
 int music,movie,flags,sunset,item,extra,reward[27];
 uint16_t after;
} CampaignEntry;
static void read_entry(CampaignEntry *e,int i){
 memcpy(e->name,level_names[i],sizeof e->name);
 memcpy(e->file,level_files[i],sizeof e->file);
 memcpy(e->labels,item_labels[i],sizeof e->labels);
 memcpy(e->picture,loading_pictures[i],sizeof e->picture);
 memcpy(e->reward,rewards[i],sizeof e->reward);
 e->music=level_music[i];e->movie=level_movie[i];e->flags=entry_flags[i];
 e->sunset=entry_sunset[i];e->item=entry_item[i];e->extra=entry_extra[i];e->after=flow_after_level[i];
}
static void write_entry(int i,const CampaignEntry *e){
 memcpy(level_names[i],e->name,sizeof e->name);
 memcpy(level_files[i],e->file,sizeof e->file);
 memcpy(item_labels[i],e->labels,sizeof e->labels);
 memcpy(loading_pictures[i],e->picture,sizeof e->picture);
 memcpy(rewards[i],e->reward,sizeof e->reward);
 level_music[i]=e->music;level_movie[i]=e->movie;entry_flags[i]=e->flags;
 entry_sunset[i]=e->sunset;entry_item[i]=e->item;entry_extra[i]=e->extra;flow_after_level[i]=e->after;
}
static int flow_read(void){
 if(!combined())return flow_read_source(asset_root,campaign_ps1());
 if(!flow_read_source(gold_root,0) || level_count!=6)return 0;
 CampaignEntry gold[5],house;
 for(int i=1;i<=5;i++){
  unsigned at=flow_after_level[i];
  /* Gold has no post-level movies or cutscenes. Kingdom now gives
     ordinary results; only Home Sweet Home runs the finale. */
  if(level_movie[i]>=0 || at+1>=GOLD_RESULTS_SCRIPT || flow_words[at]!=(i==4?FLOW_FINALE:FLOW_RESULTS) || flow_words[at+1]!=FLOW_END)return 0;
  read_entry(&gold[i-1],i);
 }
 if(!flow_read_source(asset_root,campaign_ps1()) || level_count!=19)return 0;
 read_entry(&house,18);
 write_entry(HOME_SWEET_HOME,&house);
 for(int i=COLD_WAR;i<=VEGAS;i++)if(combined_gold(i)){
  write_entry(i,&gold[native_level(i)-1]);
  flow_after_level[i]=GOLD_RESULTS_SCRIPT;
 }
 flow_words[GOLD_RESULTS_SCRIPT]=FLOW_RESULTS;
 flow_words[GOLD_RESULTS_SCRIPT+1]=FLOW_END;
 level_count=VEGAS+1;
 return 1;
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
