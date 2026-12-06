/* Compare complete native+presentation snapshots across a real resource reload. */
static int tr3_save_checkpoint_test(int tag){
 snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-save-fixture-%d",tag);
 if(!save_write_slot(14) || !save_load_slot(14) || !save_write_slot(15))return 0;
 char a[MAX_PATH],b[MAX_PATH];save_path(a,14,0);save_path(b,15,0);FILE *fa=fopen(a,"rb"),*fb=fopen(b,"rb");int ok=fa && fb;
 if(ok){for(;;){int x=fgetc(fa),y=fgetc(fb);if(x!=y){ok=0;break;}if(x==EOF)break;}}
 if(fa)fclose(fa);if(fb)fclose(fb);if(ok)fprintf(stderr,"PASS snapshot restoration after interaction %d\n",tag);return ok;
}
/* Advance both the original timeline and a restored timeline through rendering,
   FX allocation, audio RNG and gameplay, then compare complete snapshots. */
static int tr3_save_continuation_test(int tag,int frames,int width,int height){
 snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-save-fixture-%d",tag);if(!save_write_slot(14))return 0;
 for(int run=0;run<2;run++){
  if(run && !save_load_slot(14))return 0;
  for(int t=0;t<frames;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(width,height);}
  if(!save_write_slot(run?13:15))return 0;
 }
 char a[MAX_PATH],b[MAX_PATH];save_path(a,15,0);save_path(b,13,0);FILE *fa=fopen(a,"rb"),*fb=fopen(b,"rb");int ok=fa && fb;
 if(ok)for(;;){int x=fgetc(fa),y=fgetc(fb);if(x!=y){ok=0;break;}if(x==EOF)break;}if(fa)fclose(fa);if(fb)fclose(fb);
 if(ok)fprintf(stderr,"PASS %d rendered frames of identical restored encounter continuation\n",frames);return ok;
}
/* At 640x480, the 512x240 raster repeats each source row twice.
   A model drawn after enlargement breaks this property; sharp UI should.
   Allow fewer than 500 differing colour samples out of 460800 for GL
   nearest-sampling edge precision along the enlargement quad diagonal. */
static unsigned resolution_row_differences(unsigned char *pixels){
 glFinish();glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,640,480,GL_RGB,GL_UNSIGNED_BYTE,pixels);glPixelStorei(GL_PACK_ALIGNMENT,4);
 unsigned differences=0;for(int y=0;y<480;y+=2)for(int x=0;x<640*3;x++)differences+=pixels[(y*640)*3+x]!=pixels[((y+1)*640)*3+x];return differences;
}
static int interpolation_capture_read_only(void){
 const char *paths[]={"work/tr3-interpolation-before.bin","work/tr3-interpolation-after.bin"};
 if(!tr3_save_write(paths[0],start_level,&home,NULL,0))return 0;
 home_render_capture();
 if(!tr3_save_write(paths[1],start_level,&home,NULL,0))return 0;
 FILE *a=fopen(paths[0],"rb"),*b=fopen(paths[1],"rb");int ok=a && b;
 if(ok)for(;;){int x=fgetc(a),y=fgetc(b);if(x!=y){ok=0;break;}if(x==EOF)break;}
 if(a)fclose(a);if(b)fclose(b);return ok;
}
#include "tr3_campaign_route_test.h"
int tr3_new_game_test(int w,int h,int scene){
 #define CHECK_N(condition) do{if(!(condition)){fprintf(stderr,"TR3 New Game failed line %d: %s\n",__LINE__,#condition);return 0;}}while(0)
 if(scene==175){
  visual_width=w;visual_height=h;visual_world_geometry=1;
  glViewport(0,0,w,h);glDisable(GL_SCISSOR_TEST);glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDepthFunc(GL_LEQUAL);
  glMatrixMode(GL_PROJECTION);glLoadIdentity();glFrustum(-20,20,-20,20,20,20480);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDepthRange(.005,.995);
  for(int test=0;test<8;test++){
   glClearColor(0,0,1,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
   visual_far_outside=test==2||test==3;visual_sky_pass=test==3;
   double depth=test==4?19:test==5?20:test==6?21:30000;
   visual_face_begin(3,0,1,1);glColor3f(1,0,0);
   visual_face_vertex(0,-.8*depth,-.8*depth,-depth);visual_face_vertex(1,.8*depth,-.8*depth,-depth);
   double tip=test==1?10000:depth;visual_face_vertex(2,0,.8*tip,-tip);visual_face_end();
   unsigned char pixel[4];float z;glReadPixels(w/2,h/3,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);glReadPixels(w/2,h/3,1,1,GL_DEPTH_COMPONENT,GL_FLOAT,&z);
   int visible=test!=2&&test!=4;CHECK_N(visible?(pixel[0]>240&&pixel[2]<10):(pixel[2]>240&&pixel[0]<10));
   if(visible&&test!=1)CHECK_N(fabs(z-tr3_geometry_depth(depth))<.000002);
   double range[2],projection[16];glGetDoublev(GL_DEPTH_RANGE,range);glGetDoublev(GL_PROJECTION_MATRIX,projection);CHECK_N(fabs(range[0]-.005)<.000001&&fabs(range[1]-.995)<.000001&&projection[10]<-1);
  }
  visual_world_geometry=visual_far_outside=visual_sky_pass=0;glDepthRange(0,1);
  CHECK_N(glGetError()==GL_NO_ERROR);fprintf(stderr,"PASS geometry raster: crossing far plane, indoor far faces, outdoor rejection, sky exception, near 19/20/21, hardware depth and GL state restoration\n");return 1;
 }
 if(scene==129){
  w=640;h=480;
  if(!audio_initialized)audio_initialized=SDL_InitSubSystem(SDL_INIT_AUDIO);
  CHECK_N(audio_initialized && !strcmp(SDL_GetCurrentAudioDriver(),"dummy"));play_audio=1;
 }
 CHECK_N(campaign_count==21 && !strcmp(campaign_levels[1].name,"Jungle") && !strcmp(campaign_levels[20].name,"All Hallows"));
 if(scene>=166 && scene<=173){
  static const int levels[]={1,0,13,16};start_level=levels[(scene-166)/2];tr3_sources[0]=0;detail_water=(scene-166)%2;detail_resolution=detail_force43=0;detail_filtering=1;
  CHECK_N(home_enter() && hybrid_level);int room=-1;
  if(start_level==1)room=11;
  else for(unsigned r=0;r<level->room_count;r++)if((level->rooms[r].flags&1) && level->rooms[r].nx>=4 && level->rooms[r].nz>=4 && level->rooms[r].bottom-level->rooms[r].top>=768){room=(int)r;break;}
  CHECK_N(room>=0);const Tr3Room *r=level->rooms+room;
  home.eye[0]=r->x+r->nx*512;home.eye[1]=(r->top+r->bottom)/2;home.eye[2]=r->z+r->nz*512;
  home.target[0]=home.eye[0]+2048;home.target[1]=home.eye[1];home.target[2]=home.eye[2]+512;home.camera_room=room;
  tr3_home_clock_reset();tr3_title_draw(w,h);fprintf(stderr,"PASS capture %s room %d water style %d\n",campaign_levels[start_level].name,room,detail_water);return glGetError()==GL_NO_ERROR;
 }
 if(scene==165){
  tr3_sources[0]=0;detail_water=1;detail_filtering=1;detail_resolution=detail_force43=0;
  unsigned total=0,crops=0,animated=0;
  for(int index=0;index<21;index++){
   start_level=index;CHECK_N(home_enter());unsigned expected=0;
   for(unsigned r=0;r<level->room_count;r++)if(level->rooms[r].flags&1)expected+=level->rooms[r].quads.count+level->rooms[r].triangles.count;
   CHECK_N(hybrid_face_count==expected);CHECK_N((hybrid_level!=NULL)==(expected!=0));
   total+=expected;crops+=hybrid_crop_count;
   if(index==1){
    FILE *dump=fopen("work/tr3-jungle-runtime-crops.txt","w");CHECK_N(dump);
    for(unsigned r=0;r<level->room_count;r++)if(level->rooms[r].flags&1)for(int n=3;n<=4;n++){
     Tr3Span faces=n==4?level->rooms[r].quads:level->rooms[r].triangles;Tr3HybridFace *maps=n==4?hybrid_rooms[r].quads:hybrid_rooms[r].triangles;
     for(unsigned f=0;f<faces.count;f++)if(maps[f].fixed_uv){
      unsigned pc=tr3_u16(faces.data+f*2*(n+1)+2*n)&32767;const uint8_t *p=level->textures.data+pc*20,*ps=hybrid_level->textures.data+maps[f].texture*20;
      for(int j=0;j<n;j++){
       unsigned page=tr3_u16(ps+2)&32767,u=maps[f].uv[j][0]>>8,v=maps[f].uv[j][1]>>8;size_t off=page*131072+(v*256+u)*2;
       fprintf(dump,"%u %u %u %d %u %u %u %u\n",r,f,pc,j,tr3_u16(p+4+4*j)>>8,tr3_u16(p+6+4*j)>>8,tr3_u16(hybrid_level->tiles16+off),tr3_u16(hybrid_level->ps1_water_tiles+off));
      }
     }
    }CHECK_N(!fclose(dump));
   }
   if(hybrid_level){
    for(unsigned tick=0;tick<321;tick++){
     tr3_texture_animation(hybrid_level,tick,hybrid_texture_map);
     for(unsigned r=0;r<level->room_count;r++)if(level->rooms[r].flags&1)for(int n=3;n<=4;n++){
      Tr3Span faces=n==4?level->rooms[r].quads:level->rooms[r].triangles;
      for(unsigned f=0;f<faces.count;f++){
       const Tr3HybridFace *m=hybrid_water_face(level->rooms+r,n,f);CHECK_N(m && m->texture<hybrid_level->textures.count);
       unsigned t=hybrid_texture_map[m->texture];CHECK_N(t<hybrid_level->textures.count);
       const uint8_t *p=hybrid_level->textures.data+t*20;CHECK_N((tr3_u16(p+2)&32767)<hybrid_level->tile_count);
       if(m->fixed_uv)CHECK_N(t==m->texture);
       if(tick==3 && t!=m->texture)animated++;
       for(int j=0;j<n;j++)CHECK_N(m->fixed_uv || m->corner[j]<n);
      }
     }
    }
    unsigned tick=visual_tick;for(int b=0;b<2;b++){
     detail_water=b;CHECK_N(!b || hybrid_level);visual_tick=25;tr3_home_clock_reset();tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
    }visual_tick=tick;detail_water=1;
    for(unsigned r=0;r<level->room_count;r++)if(!(level->rooms[r].flags&1))CHECK_N(!hybrid_water_face(level->rooms+r,4,0));
   }
   fprintf(stderr,"PASS campaign water %d %s: %u faces, %u crops\n",index,campaign_levels[index].name,expected,hybrid_crop_count);
  }
  CHECK_N(total==25343 && crops==73 && animated>0);
  fprintf(stderr,"PASS all 21 levels: %u wet faces, %u Jungle crops, %u PS1-animated faces across 321 ticks\n",total,crops,animated);
  start_level=5;tr3_sources[0]=1;CHECK_N(home_enter() && !hybrid_level);tr3_title_draw(w,h);return glGetError()==GL_NO_ERROR;
 }
 if(scene==164){
  tr3_sources[0]=0;start_level=5;CHECK_N(home_enter());CHECK_N(hybrid_level && hybrid_face_count==1819);
  unsigned animated=0;
  for(unsigned tick=0;tick<81;tick++){
   tr3_texture_animation(level,tick,texture_map);tr3_texture_animation(hybrid_level,tick,hybrid_texture_map);
   for(unsigned room=0;room<level->room_count;room++)if(level->rooms[room].flags&1)for(int n=3;n<=4;n++){
    Tr3Span faces=n==4?level->rooms[room].quads:level->rooms[room].triangles;
    Tr3HybridFace *maps=n==4?hybrid_rooms[room].quads:hybrid_rooms[room].triangles;
    for(unsigned f=0;f<faces.count;f++){
     unsigned pc=tr3_u16(faces.data+f*2*(n+1)+2*n)&32767,ps=maps[f].texture;
     CHECK_N(hybrid_texture_map[ps]<hybrid_level->textures.count);
     if(tick==3 && texture_map[pc]!=pc){CHECK_N(hybrid_texture_map[ps]!=ps);animated++;}
     if(texture_map[pc]==pc)CHECK_N(hybrid_texture_map[ps]==ps);
    }
   }
  }
  CHECK_N(animated>0);fprintf(stderr,"PASS %u animated Coastal wet faces, 81 synchronized texture steps\n",animated);
  int ready=tr3_source_ready[0];tr3_source_ready[0]=0;hybrid_water_load(campaign_levels[start_level].file);CHECK_N(!hybrid_level && !hybrid_rooms && !detail_editable(8));tr3_source_ready[0]=ready;
  CHECK_N(home_enter() && hybrid_level);start_level=8;CHECK_N(home_enter() && !hybrid_level && !hybrid_rooms);
  tr3_home_clock_reset();tr3_title_draw(w,h);fprintf(stderr,"PASS missing-source fallback and hybrid cleanup on level change\n");return glGetError()==GL_NO_ERROR;
 }
 if(scene>=160 && scene<=163){
  int source=(scene-160)/2,water=(scene-160)%2;
  CHECK_N(tr3_source_ready[0]);tr3_sources[0]=source;
  detail_resolution=detail_force43=detail_particles=0;detail_filtering=1;detail_water=water;
  start_level=5;CHECK_N(home_enter());
  home.room=2;home.x=14087;home.y=-386;home.z=38639;home.yaw=0;
  home.eye[0]=17408;home.eye[1]=512;home.eye[2]=38912;
  home.target[0]=19456;home.target[1]=512;home.target[2]=38912;home.camera_room=5;
  home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=0;
  CHECK_N(level->rooms[5].flags&1);
  if(!source){
   CHECK_N(hybrid_level && hybrid_face_count==1819);
   int ready=tr3_source_ready[0];tr3_source_ready[0]=0;CHECK_N(!detail_editable(8));tr3_source_ready[0]=ready;CHECK_N(detail_editable(8));
   CHECK_N(!hybrid_water_face(level->rooms+2,4,0));
   const Tr3HybridFace *face=hybrid_water_face(level->rooms+5,4,0);CHECK_N((face!=NULL)==water);
   if(water){GLint bound;hybrid_water_bind(face,0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&bound);GLuint above=(GLuint)bound;hybrid_water_bind(face,1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&bound);CHECK_N(above!=(GLuint)bound);}
   detail_filtering=0;detail_filter();GLint filter;glBindTexture(GL_TEXTURE_2D,hybrid_tiles[0][0]);glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,&filter);CHECK_N(filter==GL_NEAREST);detail_filtering=1;detail_filter();
  }else CHECK_N(!hybrid_level);
  tr3_home_clock_reset();tr3_title_draw(w,h);
  fprintf(stderr,"PASS Coastal underwater source %d style %d; eye %d,%d,%d room %d\n",source,water,home.eye[0],home.eye[1],home.eye[2],home.camera_room);
  return glGetError()==GL_NO_ERROR;
 }
 if(scene>=156 && scene<=159){
  int source=(scene-156)/2,water=(scene-156)%2;
  CHECK_N(tr3_source_ready[0]);tr3_sources[0]=0;
  detail_resolution=detail_force43=detail_particles=0;detail_filtering=1;detail_water=water;
  snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-slot1-water-comparison");
  CHECK_N(save_load_slot(0));
  if(source){
   Tr3Home pose=home;Tr3Hair hair=home_hair;
   tr3_sources[0]=1;CHECK_N(home_enter());
   memcpy((char *)&home+offsetof(Tr3Home,x),(char *)&pose+offsetof(Tr3Home,x),offsetof(Tr3Home,sound_count)-offsetof(Tr3Home,x));
   home_hair=hair;
  }
  tr3_home_clock_reset();tr3_title_draw(w,h);
  fprintf(stderr,"Slot 1 comparison: level %d %s; source %d water %d; %dx%d; Lara %d,%d,%d room %d; eye %d,%d,%d target %d,%d,%d\n",start_level,campaign_levels[start_level].name,source,water,w,h,home.x,home.y,home.z,home.room,home.eye[0],home.eye[1],home.eye[2],home.target[0],home.target[1],home.target[2]);
  return glGetError()==GL_NO_ERROR;
 }
 if(scene>=150 && scene<=155){
  int view=(scene-150)/2,source=(scene-150)%2;
  CHECK_N(tr3_source_ready[0]);tr3_sources[0]=0;
  detail_resolution=detail_force43=detail_particles=0;detail_filtering=1;detail_water=1;
  start_level=view==0?0:view==1?1:5;CHECK_N(home_enter());
  if(view==1){home.room=20;home.x=30208;home.y=5375;home.z=39424;home.yaw=0;}
  if(view==2){home.room=4;home.x=20992;home.z=15872;home.y=tr3_home_floor(&home,home.x,-512,home.z);home.yaw=-16384;}
  home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;home.gravity=home.speed=home.fall=home.water=0;
  tr3_home_reset_camera(&home);Tr3Home pose=home;
  if(source){tr3_sources[0]=1;CHECK_N(home_enter());}
  home.x=pose.x;home.y=pose.y;home.z=pose.z;home.room=pose.room;home.yaw=pose.yaw;
  home.animation=pose.animation;home.frame=pose.frame;home.state=home.goal=2;home.gravity=home.speed=home.fall=home.water=0;
  memcpy(home.eye,pose.eye,sizeof home.eye);memcpy(home.target,pose.target,sizeof home.target);home.camera_room=pose.camera_room;
  tr3_home_clock_reset();tr3_title_draw(w,h);
  fprintf(stderr,"Comparison view %d source %d: %dx%d eye %d,%d,%d target %d,%d,%d; filtering On; Water Style PS1\n",view,source,w,h,home.eye[0],home.eye[1],home.eye[2],home.target[0],home.target[1],home.target[2]);
  return glGetError()==GL_NO_ERROR;
 }
 if(scene==140 || scene==141){
  for(int i=0;i<4;i++)CHECK_N(tr3_source_ready[i]);
  const char *names[]={"data/SHORE.TR2","pix/TITLEUK.BMP","audio/cdaudio.wad","fmv/INTR_ENG.RPL"};
  for(int mask=0;mask<16;mask++){
   for(int i=0;i<4;i++)tr3_sources[i]=(mask>>i)&1;
   for(int i=0;i<4;i++){char path[MAX_PATH];CHECK_N(asset_path(path,names[i]));CHECK_N((strstr(path,"/PS1/")!=NULL)==tr3_sources[i]);CHECK_N(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES);}
   for(int i=0;i<21;i++){char path[MAX_PATH];CHECK_N(asset_path(path,campaign_levels[i].picture));CHECK_N((strstr(path,"/PS1/")!=NULL)==tr3_sources[1]);CHECK_N(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES);}
   char path[MAX_PATH];CHECK_N(asset_path(path,"data/tombpc.dat") && !strstr(path,"/PS1/"));
  }
  char old_config[MAX_PATH];strcpy(old_config,tr3_config_path);GetFullPathNameA("work/tr3-sources-test.ini",MAX_PATH,tr3_config_path,NULL);
  detail_save();tr3_sources_save();for(int i=0;i<4;i++)CHECK_N(GetPrivateProfileIntA("Game",tr3_source_keys[i],0,tr3_config_path)==1);
  strcpy(tr3_config_path,old_config);
  CHECK_N(detail_setting(9)==9 && detail_setting(10)==13 && detail_setting(11)==10 && detail_setting(12)==11);
  tr3_sources[0]=0;CHECK_N(tr3_source_change(0) && level->ps1_water_tiles);
  CHECK_N(tr3_source_change(0) && !level->ps1_water_tiles);CHECK_N(tr3_source_change(0) && level->ps1_water_tiles);
  tr3_sources[1]=0;CHECK_N(tr3_source_change(1));
  CHECK_N(tr3_source_change(1));CHECK_N(tr3_source_change(1));
  if(scene==141){detail_open();detail_age=16;detail_row=10;tr3_title_draw(w,h);fprintf(stderr,"PASS independent source requester\n");return glGetError()==GL_NO_ERROR;}
  char path[MAX_PATH];CHECK_N(asset_path(path,"pix/TITLEUK.BMP"));GLuint pic=load_picture_texture(path);CHECK_N(pic);GLint pw,ph;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&pw);glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_HEIGHT,&ph);CHECK_N(pw==512 && ph==256);glDeleteTextures(1,&pic);
  const char *movies[]={"LOGO","INTR_ENG","SAIL_ENG","CRSH_ENG","ENDGAME"};
  for(int i=0;i<5;i++){char name[80];snprintf(name,sizeof name,"fmv/%s.RPL",movies[i]);CHECK_N(asset_path(path,name));Tr3MovieInfo info;Tr3Movie *m=tr3_movie_open(path,&info);CHECK_N(m && info.sample_rate==44100 && info.sample_frames>0);int n=0;while(tr3_movie_next(m))n++;CHECK_N(n==info.frames);tr3_movie_close(m);}
  for(int i=0;i<21;i++)if(*campaign_levels[i].ending_file){char error[200];CHECK_N(asset_path(path,campaign_levels[i].ending_file));Tr3Level *cut=tr3_load(path,error,sizeof error);Tr3Home actor;CHECK_N(cut && tr3_home_cinematic_init(&actor,cut,campaign_levels[i].ending_angle));int lens[2];CHECK_N(tr3_home_cinematic_step(&actor,0,lens));tr3_free(cut);}
  detail_water=1;
  if(!audio_initialized)audio_initialized=SDL_InitSubSystem(SDL_INIT_AUDIO);
  CHECK_N(audio_initialized && !strcmp(SDL_GetCurrentAudioDriver(),"dummy"));
  play_wad(5);CHECK_N(music && music_size>0);play_wad(122);CHECK_N(music && music_size>0);
  for(int i=0;i<21;i++){
   start_level=i;CHECK_N(home_enter() && level->ps1_water_tiles);tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
   for(int tick=0;tick<3;tick++)tr3_home_test_input(0);
   int sound=-1;for(int id=0;id<370;id++){int d=tr3_i16(level->sound_map+id*2);if(d>=0 && (unsigned)d<level->sound_details.count && ((tr3_u16(level->sound_details.data+d*8+6)>>2)&15)){sound=id;break;}}
   CHECK_N(sound>=0 && load_home_effect((unsigned)sound));CHECK_N(home_effects[sound].samples[0].frames>0 && home_effects[sound].samples[0].format.freq==11025);
   fprintf(stderr,"PASS PS1 level %d %s: %u rooms, %u tiles\n",i,campaign_levels[i].name,level->room_count,level->tile_count);
  }
  start_level=5;CHECK_N(home_enter());detail_water=1;
  home.room=4;home.x=20992;home.z=15872;home.y=tr3_home_floor(&home,home.x,-512,home.z);home.water=0;home.yaw=-16384;
  home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;home.gravity=home.speed=home.fall=0;
  tr3_home_reset_camera(&home);tr3_home_clock_reset();tr3_title_draw(w,h);
  fprintf(stderr,"PASS 16 independent source combinations, persisted source keys, native PS1 pictures, five complete movies and all 21 playable levels\n");return 1;
 }
 if(scene==122){
  glDisable(GL_DITHER);
  unsigned char *pixels=malloc(640*480*3);CHECK_N(pixels);detail_force43=0;
  title_ring.opening=1;detail_resolution=0;tr3_title_draw(640,480);unsigned full=resolution_row_differences(pixels);CHECK_N(full>1000);
  detail_resolution=4;tr3_title_draw(640,480);fprintf(stderr,"Title row differences: %u\n",resolution_row_differences(pixels));unsigned low=resolution_row_differences(pixels);CHECK_N(low<500 && low<full/20);CHECK_N(detail_surface.width==512 && detail_surface.height==256);
  title_ring.opening=0;tr3_title_draw(640,480);CHECK_N(resolution_row_differences(pixels)>low+100);
  free(pixels);tr3_title_draw(w,h);fprintf(stderr,"PASS title background and ring share 512x240 raster, with sharp output-resolution labels\n");return glGetError()==GL_NO_ERROR;
 }
 if(scene==117 || scene==119){
  char config[MAX_PATH];GetFullPathNameA("work/tr3-detail-test.ini",MAX_PATH,config,NULL);snprintf(tr3_config_path,sizeof tr3_config_path,"%s",config);
  detail_resolution=detail_force43=detail_framerate=detail_particles=detail_water=0;detail_filtering=1;detail_save();
  for(int t=0;t<48;t++)tr3_title_tick(t==0 || t==24?TOMB_RING_RIGHT:0);
  CHECK_N(title_ring.current==3);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(detail_screen);
  for(int t=0;t<16;t++)tr3_title_tick(0);
  CHECK_N(detail_row==1);tr3_title_tick(32);tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(detail_resolution==1);
  tr3_title_tick(32);tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(detail_force43==1);
  tr3_title_tick(32);tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(tr3_title_framerate()==60);
  tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(tr3_title_framerate()==30);
  tr3_title_tick(32);CHECK_N(detail_row==5 && detail_setting(detail_row)==6);tr3_title_tick(TOMB_RING_LEFT);CHECK_N(!detail_filtering);
  GLint filter;glBindTexture(GL_TEXTURE_2D,textures[0]);glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,&filter);CHECK_N(filter==GL_NEAREST);
  tr3_title_tick(32);CHECK_N(detail_setting(detail_row)==12);CHECK_N(detail_setting(detail_row+1)==8);tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(detail_particles==1);
  CHECK_N(detail_particle_scale(240)==1 && detail_particle_scale(480)==1 && detail_particle_scale(600)==1.25 && detail_particle_scale(768)==1.6 && detail_particle_scale(1080)==2.25);
  tr3_title_tick(32);CHECK_N(detail_setting(detail_row)==8);tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(detail_water==1);
  detail_water=detail_particles=0;detail_load();CHECK_N(detail_particles==1 && detail_water==1);
  detail_load();CHECK_N(detail_resolution==1 && detail_force43==1 && detail_framerate==2 && !detail_filtering);
  detail_open();detail_age=16;tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
  if(scene==117){fprintf(stderr,"PASS title Detail Levels, all editable settings, skipped unavailable rows and persisted settings\n");return 1;}
  tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(!detail_resolution && !detail_force43 && !detail_framerate && detail_filtering && !detail_particles && !detail_water);
  tr3_title_tick(TOMB_RING_BACK);CHECK_N(!detail_screen && menu_return_age==16);
  for(int t=0;t<16;t++)tr3_title_tick(0);CHECK_N(!menu_return_age);
  for(int t=0;t<48;t++)tr3_title_tick(t==0 || t==24?TOMB_RING_LEFT:0);
  CHECK_N(title_ring.current==0);tr3_title_tick(TOMB_RING_SELECT);for(int t=0;t<16;t++)tr3_title_tick(0);
  CHECK_N(ng_page==NG_PASSPORT && ng_passport_pose==19);tr3_title_tick(TOMB_RING_RIGHT);for(int t=0;t<5;t++)tr3_title_tick(0);CHECK_N(ng_passport_pose==24);
  tr3_title_tick(TOMB_RING_LEFT);for(int t=0;t<5;t++)tr3_title_tick(0);CHECK_N(ng_passport_pose==19);
  tr3_title_draw(w,h);fprintf(stderr,"PASS display preset reset, animated option return and title passport page poses\n");return glGetError()==GL_NO_ERROR;
 }
 if(scene==112){
  const char *key1[]={"Racetrack Key","K1","Key Of Ganesha","Gate Key","K1","Smuggler's Key","Commander Bishop's Key","K1","K1","Flue Room Key","Maintenance Key","Boiler Room Key","K1","Generator Access","Keycard Type A","Launch Code Pass","Hut Key","K1","Uli Key","K1","Vault Key"};
  for(int i=0;i<21;i++){CHECK_N(!strcmp(inventory_label(i,228),key1[i]));for(int j=0;j<4;j++){CHECK_N(*inventory_label(i,209+j));CHECK_N(*inventory_label(i,228+j));}}
  CHECK_N(!strcmp(inventory_label(11,209),"Embalming Fluid"));CHECK_N(!strcmp(inventory_label(14,210),"Yellow Security Pass"));CHECK_N(!strcmp(inventory_label(15,212),"Hanger Access Key"));CHECK_N(!strcmp(inventory_label(16,209),"Crowbar"));CHECK_N(!strcmp(inventory_label(17,210),"Lead Acid Battery"));CHECK_N(!strcmp(inventory_label(17,211),"Winch Starter"));CHECK_N(!strcmp(inventory_label(18,209),"Oceanic Mask"));CHECK_N(!strcmp(inventory_label(6,217),"Swamp Map"));CHECK_N(!strcmp(inventory_label(1,231),"Indra Key"));CHECK_N(!strcmp(inventory_label(0,188),"Uzis"));CHECK_N(!strcmp(inventory_label(0,242),"The Eye Of Isis"));CHECK_N(!strcmp(inventory_label(0,201),"Small Medi Pack"));
  fprintf(stderr,"PASS owned inventory string tables, all 21 first-key names, every puzzle/key slot and shared labels\n");return glGetError()==GL_NO_ERROR;
 }
 tr3_title_tick(TOMB_RING_SELECT);for(int i=0;i<16;i++)tr3_title_tick(0);
 CHECK_N(ng_page==NG_PASSPORT && ng_row[NG_PASSPORT]==1);
 if(scene==26){
  snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-save-menu-test");save_scan();ng_row[NG_PASSPORT]=0;
  tr3_title_tick(TOMB_RING_SELECT);CHECK_N(save_screen==2);save_cursor=0;
  tr3_title_tick(TOMB_RING_SELECT);CHECK_N(!save_screen && home_phase==HOME_PLAY && start_level==1 && home.health==777 && home.poison==13);
  tr3_title_draw(w,h);fprintf(stderr,"PASS TR3 saved Jungle loaded through title passport in a fresh process\n");return glGetError()==GL_NO_ERROR;
 }

 tr3_title_tick(TOMB_RING_SELECT);CHECK_N(ng_page==NG_CAMPAIGN);
 for(int page=NG_CAMPAIGN;page<=NG_GAMEPLAY;page++){
  for(int i=0;i<8;i++)tr3_title_tick(32);
  CHECK_N(ng_page==page && ng_row[page]==0);
  tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
  if(scene==page-1)return 1;
  tr3_title_tick(TOMB_RING_SELECT);
 }
 CHECK_N(ng_page==NG_LEVEL && ng_row[NG_LEVEL]==1);
 if(scene==4){tr3_title_draw(w,h);return glGetError()==GL_NO_ERROR;}
 for(int i=0;i<30;i++)tr3_title_tick(32);CHECK_N(ng_row[NG_LEVEL]==20);
 for(int i=0;i<30;i++)tr3_title_tick(16);CHECK_N(ng_row[NG_LEVEL]==0);
 tr3_title_tick(TOMB_RING_BACK);CHECK_N(ng_page==NG_GAMEPLAY);
 tr3_title_tick(TOMB_RING_BACK);CHECK_N(ng_page==NG_MODE);
 tr3_title_tick(TOMB_RING_BACK);CHECK_N(ng_page==NG_CAMPAIGN);
 tr3_title_tick(TOMB_RING_BACK);CHECK_N(ng_page==NG_PASSPORT);
 for(int index=0;index<campaign_count;index++){
  if(index){tr3_title_end();CHECK_N(tr3_title_begin(scene==129));for(int i=0;i<32;i++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);for(int i=0;i<16;i++)tr3_title_tick(0);}
  tr3_title_tick(TOMB_RING_SELECT);tr3_title_tick(TOMB_RING_SELECT);tr3_title_tick(TOMB_RING_SELECT);tr3_title_tick(TOMB_RING_SELECT);
  CHECK_N(ng_page==NG_LEVEL);
  if(index==0)tr3_title_tick(16);else for(int j=1;j<index;j++)tr3_title_tick(32);
  CHECK_N(ng_row[NG_LEVEL]==index);
  tr3_title_tick(TOMB_RING_SELECT);CHECK_N(start_level==index && !ng_page);
  for(int frame=0;frame<180 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;frame++){
   if(home_phase==HOME_LEVEL_MOVIE)startup_next_movie();tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);
  }
  CHECK_N(home_phase==HOME_PLAY && home.level==level && level->lara>=0);
  const unsigned char *spawn=level->items.data+24*level->lara;
  CHECK_N(home.x==tr3_i32(spawn+4) && home.y==tr3_i32(spawn+8) && home.z==tr3_i32(spawn+12));
  if(scene==174){
   detail_ps1_effects=1;home_ps1_effects_clear();
   if(index==0){
    char config[MAX_PATH];GetFullPathNameA("work/tr3-extra-effects-test.ini",MAX_PATH,config,NULL);snprintf(tr3_config_path,sizeof tr3_config_path,"%s",config);
    detail_save();detail_ps1_effects=0;detail_load();CHECK_N(detail_ps1_effects==1);
    detail_open();detail_age=16;detail_row=8;CHECK_N(detail_setting(detail_row)==14 && detail_editable(14));detail_tick(TOMB_RING_RIGHT);CHECK_N(!detail_ps1_effects);detail_tick(TOMB_RING_LEFT);CHECK_N(detail_ps1_effects);detail_screen=0;
    /* Real animation dispatch, with a controlled eligible floor material. */
    Tr3Room *room=level->rooms+home.room;uint16_t materials[4096];CHECK_N(room->sectors.count<=4096);
    for(unsigned n=0;n<room->sectors.count;n++){uint8_t *s=(uint8_t *)room->sectors.data+n*8;materials[n]=tr3_u16(s+2);s[2]&=0xf0;}
    {int left[3],right[3],m[12];CHECK_N(tr3_home_footprint(&home,0x4000,left)&&tr3_home_footprint(&home,0,right));
     tr3_home_visual_joint(&home,3,0,m);CHECK_N(left[0]==(m[3]>>14)&&left[2]==(m[11]>>14));
     tr3_home_visual_joint(&home,6,0,m);CHECK_N(right[0]==(m[3]>>14)&&right[2]==(m[11]>>14));
     CHECK_N(abs(left[0]-right[0])+abs(left[2]-right[2])>32);}
    for(int t=0;t<60;t++)tr3_home_test_input(TR3_FORWARD|TR3_WALK);
    int marks=0;for(int i=0;i<32;i++)marks+=home_footprints[i].life!=0;CHECK_N(marks>0);
    for(unsigned n=0;n<room->sectors.count;n++)memcpy((uint8_t *)room->sectors.data+n*8+2,materials+n,2);
    Tr3Footprint before[32];memcpy(before,home_footprints,sizeof before);for(int t=0;t<5;t++)tr3_title_draw(w,h);CHECK_N(!memcmp(before,home_footprints,sizeof before));
    CHECK_N(startup_test_capture("work/tr3-ps1-extra-footprints-on.ppm",w,h));
    detail_ps1_effects=0;tr3_title_draw(w,h);CHECK_N(startup_test_capture("work/tr3-ps1-extra-footprints-off.ppm",w,h));detail_ps1_effects=1;
    home_phase=HOME_OPTIONS;inventory_age=32;inventory_selected=1;inventory_select_age=16;
    detail_open();detail_age=16;detail_row=8;tr3_title_draw(w,h);CHECK_N(startup_test_capture("work/tr3-ps1-extra-menu.ppm",w,h));detail_screen=0;home_phase=HOME_PLAY;inventory_age=inventory_selected=inventory_select_age=0;
    CHECK_N(tr3_save_checkpoint_test(166));CHECK_N(tr3_save_continuation_test(166,20,w,h));
    /* The optional visual tail must not prevent loading existing saves. */
    {char oldpath[MAX_PATH];save_path(oldpath,12,1);Tr3SaveVisual legacy={0};CHECK_N(tr3_save_write(oldpath,start_level,&home,&legacy,offsetof(Tr3SaveVisual,footprints)));CHECK_N(save_load_slot(12));CHECK_N(!home_footprint_cursor);CHECK_N(save_load_slot(14));}
    fprintf(stderr,"PASS PS1 extra toggle, persisted On/Off, %d authored footsteps, redraw stability and saved continuation\n",marks);
   }
   if(tr3_ps1_debris_level(index) || tr3_ps1_extra_rain_level(index)){
    int wet=tr3_ps1_debris_level(index),peak=0;
    for(unsigned ri=0;ri<level->room_count && !peak;ri++){
     const Tr3Room *r=level->rooms+ri;if(wet?!(r->flags&1):!(r->flags&32) || (r->flags&1))continue;
     home.room=(int)ri;home.x=r->x+r->nx*512;home.z=r->z+r->nz*512;home.y=wet?(r->top+r->bottom)/2:r->bottom;
     home.eye[0]=home.x;home.eye[1]=home.y;home.eye[2]=home.z;home.target[0]=home.x;home.target[1]=home.y;home.target[2]=home.z+1024;
     home_ps1_effects_clear();for(int t=0;t<20;t++)home_effects_tick();
     for(int i=0;i<256;i++)peak+=(wet?home_water_debris[i].x:home_rain[i].x)!=0;
    }
    CHECK_N(peak>0);tr3_home_reset_camera(&home);home_render_capture();tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
    fprintf(stderr,"PASS PS1 extra %s level %d: %d particles from authored room flags\n",wet?"underwater":"rain",index,peak);
    CHECK_N(tr3_save_checkpoint_test(166));
   }
   detail_ps1_effects=0;home_ps1_effects_clear();for(int i=0;i<256;i++)CHECK_N(!home_water_debris[i].x);for(int i=0;i<32;i++)CHECK_N(!home_footprints[i].life);
   if(index==20)return glGetError()==GL_NO_ERROR;continue;
  }
  if(scene==138){
   static const unsigned char whites[21][3]={{18,24,15},{18,24,15},{18,24,15},{18,24,15},{18,24,15},{15,24,24},{31,31,31},{18,18,18},{31,31,31},{31,31,31},{18,18,6},{18,18,6},{18,18,6},{31,31,31},{31,31,31},{31,31,31},{6,15,12},{6,15,12},{6,15,12},{6,15,12},{18,18,6}};
   for(int k=0;k<3;k++)CHECK_N(tr3_water_channel(visual_water_profile,k,31)==whites[index][k]*255u/31u);
   unsigned char *pixels=malloc(256*256*4);CHECK_N(pixels);
   for(int bank=0;bank<2;bank++)for(unsigned tile=0;tile<level->tile_count;tile++){
    glBindTexture(GL_TEXTURE_2D,bank?water_textures[tile]:textures[tile]);glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    for(int i=0;i<65536;i++){unsigned c=tr3_u16(level->tiles16+tile*131072+i*2);
     for(int k=0;k<3;k++){unsigned v=(c>>(10-5*k))&31;CHECK_N(pixels[4*i+k]==(bank?tr3_water_channel(visual_water_profile,k,v):v*255/31));}
     CHECK_N(pixels[4*i+3]==((c&32768)?255:0));
    }
   }
   free(pixels);
   for(int style=0;style<2;style++){
    detail_water=style;GLint binding;unsigned tile=tr3_u16(level->textures.data+mapped_texture(0)*20+2)&32767;
    set_water_texture(0,1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);CHECK_N((GLuint)binding==(style?water_textures[tile]:textures[tile]));
    set_water_texture(0,0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);CHECK_N((GLuint)binding==textures[tile]);
    tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
   }
   /* Exercise the real room draw entry, not just the texture binding helper. */
   unsigned sample=0;while(sample<level->room_count && !level->rooms[sample].quads.count)sample++;CHECK_N(sample<level->room_count);
   Tr3Room geometry=level->rooms[sample];Tr3Span face=geometry.quads;face.count=1;
   unsigned material=tr3_u16(face.data+8),tile=tr3_u16(level->textures.data+mapped_texture(material)*20+2)&32767;
   unsigned saved_flags=level->rooms[home_render_camera_room].flags;visual_mesh=0;
   for(int style=0;style<2;style++)for(int camera=0;camera<2;camera++)for(int wet=0;wet<2;wet++){
    detail_water=style;geometry.flags=(geometry.flags&~1u)|(unsigned)wet;
    level->rooms[home_render_camera_room].flags=(uint16_t)((saved_flags&~1u)|(unsigned)camera);
    home_room_faces(&geometry,face,4);GLint binding;glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);
    CHECK_N(visual_texture_water==(style?camera:(camera || wet)));
    CHECK_N((GLuint)binding==(style && camera?water_textures[tile]:textures[tile]));
    /* Static/actor selection remains camera OR object room for both styles. */
    int object_room=home_render_camera_room;unsigned flags=level->rooms[object_room].flags;
    if(!camera)level->rooms[object_room].flags=(uint16_t)((flags&~1u)|(unsigned)wet);
    visual_item_light(1024,object_room,home.x,home.y,home.z,4096);
    CHECK_N(!!visual_water==(camera || wet));visual_mesh=0;
    level->rooms[object_room].flags=(uint16_t)flags;
   }
   level->rooms[home_render_camera_room].flags=(uint16_t)saved_flags;detail_water=0;tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
   fprintf(stderr,"PASS PC/PS1 camera-room palette matrix and object rules: level %d\n",index);
   fprintf(stderr,"PASS water palettes, both texture banks/alpha and live style switching: level %d\n",index);
   if(index==20)return 1;continue;
  }
  if(scene==136 || scene==137){
   if(index!=1)continue;
   Tr3HomeItem *corpse=NULL;for(unsigned i=0;i<tr3_home_item_count(&home);i++)if(tr3_home_item(&home,i)->object==28){corpse=(Tr3HomeItem *)tr3_home_item(&home,i);break;}CHECK_N(corpse);
   corpse->x=home.x;corpse->z=home.z+512;corpse->y=home.y;corpse->room=home.room;corpse->health=0;corpse->active=1;corpse->status=1;
   const uint8_t *model=tr3_model(level,28);corpse->animation=tr3_u16(model+16)+11;corpse->state=corpse->goal=9;corpse->frame=tr3_i16(level->animations.data+32*corpse->animation+18);
   int item=(int)(corpse-tr3_home_item(&home,0));
   for(int t=0;t<4;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(corpse->after_death>0 && corpse->after_death<32);
   int blood=0;for(int i=0;i<192;i++)blood+=home_sparks[i].on && home_sparks[i].sr==224 && home_sparks[i].blend==1;CHECK_N(blood>0);if(scene==137)return glGetError()==GL_NO_ERROR;
   int age=corpse->after_death;for(int i=0;i<8;i++)tr3_title_draw(w,h);CHECK_N(corpse->after_death==age);
   CHECK_N(tr3_save_checkpoint_test(136));CHECK_N(tr3_save_continuation_test(136,60,w,h));corpse=(Tr3HomeItem *)tr3_home_item(&home,item);CHECK_N(corpse->after_death==32);
   fprintf(stderr,"PASS completed tiger death emits corpse blood, redraw does not advance it, saved continuation reaches stop\n");return glGetError()==GL_NO_ERROR;
  }
  if(scene==135){
   if(index!=9)continue;
   for(int t=0;t<60;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}
   const uint8_t *sky=tr3_model(level,355);CHECK_N(sky && tr3_u16(sky+4)==1);
   const uint8_t *frame=level->frames.data+tr3_u32(level->animations.data+tr3_u16(sky+16)*32);
   CHECK_N(tr3_i16(frame+14)==-548);CHECK_N(glGetError()==GL_NO_ERROR);
   fprintf(stderr,"PASS Thames sky: rotation-only horizon, frame offset -548 excluded\n");return 1;
  }
  if(index==1 && scene==129)return campaign_route_test(w,h);
  if((index==16 || index==19) && (scene==132 || scene==133 || scene==134)){
   if(scene==134)detail_particles=1;
   int peak=0;for(int t=0;t<180;t++){tr3_home_test_input(0);tr3_title_draw(w,h);int alive=0;for(int i=0;i<256;i++)alive+=home_snow[i].x!=0;if(alive>peak)peak=alive;}
   CHECK_N(index==19 || peak>0);Tr3RainDrop before[256];memcpy(before,home_snow,sizeof before);for(int i=0;i<5;i++)tr3_title_draw(w,h);CHECK_N(!memcmp(before,home_snow,sizeof before));
   CHECK_N(tr3_save_checkpoint_test(132));CHECK_N(tr3_save_continuation_test(132,60,w,h));fprintf(stderr,"PASS snow level %d: peak %d flakes, read-only drawing and save continuation\n",index,peak);if(index==19 || scene==133 || scene==134)return glGetError()==GL_NO_ERROR;continue;
  }
  if(scene==132 || scene==133 || scene==134)continue;
  if(index==1 && scene==131){
   int peak=0;for(int t=0;t<180;t++){tr3_home_test_input(0);tr3_title_draw(w,h);int alive=0;for(int i=0;i<256;i++)alive+=home_rain[i].x!=0;if(alive>peak)peak=alive;}
   CHECK_N(peak>0);Tr3RainDrop before[256];memcpy(before,home_rain,sizeof before);
   for(int i=0;i<5;i++)tr3_title_draw(w,h);CHECK_N(!memcmp(before,home_rain,sizeof before));
   CHECK_N(tr3_save_checkpoint_test(131));CHECK_N(tr3_save_continuation_test(131,60,w,h));
   fprintf(stderr,"PASS Jungle rain: peak %d drops, read-only rendering and saved continuation\n",peak);return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==130){
   CHECK_N(tr3_save_load("work/tr3-campaign-temple-current.sav",2,&home,NULL,0));
   tr3_home_clock_reset();tr3_title_draw(w,h);
   fprintf(stderr,"Temple route inspection: %d %d %d room %d yaw %d\n",home.x,home.y,home.z,home.room,home.yaw);
   return glGetError()==GL_NO_ERROR;
  }
  if(scene==128){
   tr3_home_update(1./30,0);tr3_home_update(1./30,0);tr3_home_update(1./60,0);tr3_title_draw(w,h);
   CHECK_N(home_render_tick>=3 && fabs(home_render_alpha-.5)<1e-8 && interpolation_capture_read_only() && glGetError()==GL_NO_ERROR);
   fprintf(stderr,"PASS interpolation capture/render and unchanged native snapshot: level %d\n",index);
  }
  if(index==0 && scene==126){
   for(int tick=0;tick<45;tick++)tr3_home_update(1./30,TR3_FORWARD);
   CHECK_N(home_render_tick>1 && home_render_entries[0].pose.tick==home_render_tick);
   Tr3Home fixed=home;unsigned tick=visual_tick;float first[16],second[16];
   home_simulation_accumulator=1./120;home_render_prepare();CHECK_N(fabs(home_render_alpha-.25)<1e-9 && home_render_lara_matrix(0,-1,first));
   double eye0=home_render_eye[0];tr3_title_draw(640,480);
   home_simulation_accumulator=1./40;home_render_prepare();CHECK_N(fabs(home_render_alpha-.75)<1e-9 && home_render_lara_matrix(0,-1,second));
   CHECK_N(fabs(first[12]-second[12])>.1 && fabs(home_render_eye[0]-eye0)>.1);
   tr3_title_draw(640,480);CHECK_N(visual_tick==tick && home.x==fixed.x && home.y==fixed.y && home.z==fixed.z && home.frame==fixed.frame && !memcmp(home.eye,fixed.eye,sizeof home.eye));
   CHECK_N(home_render_braid.tick==home_render_tick && interpolation_capture_read_only());
   /* Native weapon meshes and attachments use the same sampled skeleton. */
   Tr3Carry carry;tr3_home_carry(&home,&carry);carry.pistols=1;tr3_home_restore_carry(&home,&carry,0);tr3_home_clock_reset();tr3_home_update(1./30,32);
   for(int n=0;n<40;n++)tr3_home_update(1./30,0);
   home_simulation_accumulator=1./60;home_render_prepare();CHECK_N(home_render_lara_matrix(13,home_render_lara_mesh(13),first));tr3_title_draw(640,480);CHECK_N(interpolation_capture_read_only());
   /* A relocation cuts both skeleton and camera, rather than flying through rooms. */
   home.x+=4096;home.eye[0]+=4096;home.target[0]+=4096;home_render_capture();CHECK_N(home_render_entries[0].pose.reset && !memcmp(home_render_camera[0],home_render_camera[1],sizeof home_render_camera[0]));
   TombRenderNode *root=home_render_entries[0].pose.nodes;CHECK_N(!memcmp(root->previous,root->current,sizeof root->current));
   c_paused=1;tr3_home_update(1./60,0);CHECK_N(!home_render_tick && !home_render_enabled);c_paused=0;
   home.x=fixed.x;home.y=fixed.y;home.z=fixed.z;tr3_home_reset_camera(&home);tr3_home_update(1./30,0);home_simulation_accumulator=1./60;tr3_title_draw(w,h);
   fprintf(stderr,"PASS intermediate Lara/camera poses, braid and armed attachments, read-only capture, teleport and pause resets\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==127){
   int found=-1;for(unsigned i=0;i<tr3_home_item_count(&home);i++)if(tr3_home_item(&home,i)->object==70){found=i;break;}CHECK_N(found>=0);
   Tr3HomeItem *shiva=(Tr3HomeItem *)tr3_home_item(&home,found);shiva->health=0;shiva->status=2;shiva->visual_active=255;
   home_render_enabled=1;CHECK_N(interpolation_capture_read_only() && shiva->visual_active==255);
   Tr3RenderEntry *entry=home_render_entries+found+1;CHECK_N(entry->pose.tick==home_render_tick);
   int node=0;float first[16],second[16];CHECK_N(tomb_render_sample(&entry->pose,home_render_tick,node,entry->pose.nodes[node].identity,1,first));
   shiva->x+=64;home_render_capture();CHECK_N(tomb_render_sample(&entry->pose,home_render_tick,node,entry->pose.nodes[node].identity,.5,second));CHECK_N(fabs(second[12]-first[12]-32)<.1);
   CHECK_N(interpolation_capture_read_only() && shiva->visual_active==255);
   home_render_enabled=0;tr3_title_draw(w,h);fprintf(stderr,"PASS world-object midpoint interpolation and read-only Shiva capture without disintegration/RNG events\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==0 && scene==125){
   snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-simulation-clock-fixture");CHECK_N(save_write_slot(14));
   Tr3Home reference={0};Tr3Statistics reference_stats={0};const int rates[]={30,60,144};
   for(int run=0;run<3;run++){
    CHECK_N(save_load_slot(14));tr3_home_clock_reset();unsigned first=visual_tick;int rate=rates[run];
    for(int frame=0;frame<rate*6;frame++){tr3_home_update(1./rate,frame<rate*4?TR3_FORWARD:0);tr3_title_draw(640,480);}
    Tr3Statistics stats;tr3_home_statistics(&home,&stats);CHECK_N(visual_tick-first==180 && home_simulation_accumulator<1e-9);
    if(!run){reference=home;reference_stats=stats;}else{
     CHECK_N(home.x==reference.x && home.y==reference.y && home.z==reference.z && home.room==reference.room && home.yaw==reference.yaw);
     CHECK_N(home.animation==reference.animation && home.frame==reference.frame && home.state==reference.state && home.health==reference.health && home.speed==reference.speed && home.fall==reference.fall);
     CHECK_N(stats.ticks==reference_stats.ticks && stats.distance==reference_stats.distance);
    }
    fprintf(stderr,"PASS %d rendered FPS: 180 gameplay ticks, matching movement/animation/health/statistics\n",rate);
   }
   CHECK_N(save_load_slot(14));unsigned tick=visual_tick;
   tr3_home_update(1./120,32);CHECK_N(visual_tick==tick && home_simulation_actions==32);
   tr3_home_update(1./120,0);CHECK_N(visual_tick==tick && home_simulation_actions==32);
   tr3_home_update(1./60,0);CHECK_N(visual_tick==tick+1 && !home_simulation_actions);
   tr3_home_update(.2,0);CHECK_N(visual_tick==tick+7);
   tr3_home_update(1./60,TR3_FLARE);CHECK_N(home_simulation_actions==TR3_FLARE);
   c_paused=1;tr3_home_update(5,0);CHECK_N(visual_tick==tick+7 && home_simulation_accumulator==0 && !home_simulation_actions);
   c_paused=0;tr3_home_update(1./60,0);CHECK_N(visual_tick==tick+7);tr3_home_update(1./60,0);CHECK_N(visual_tick==tick+8);
   home_inventory_open(HOME_INVENTORY);tr3_home_update(5,TR3_FORWARD);CHECK_N(visual_tick==tick+8 && home_simulation_accumulator==0);
   home_phase=HOME_PLAY;tr3_home_update(1./60,0);tr3_home_clock_reset();tr3_home_update(1./60,0);CHECK_N(visual_tick==tick+8);
   CHECK_N(save_load_slot(14));CHECK_N(home_simulation_accumulator==0 && !home_simulation_actions);
   tr3_title_draw(w,h);fprintf(stderr,"PASS simulation independence from menu ticks, sub-tick action latching, catch-up, pause/menu/reset/load boundaries\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==0 && scene==124){
   unsigned char *pixels=malloc(720*540*6);CHECK_N(pixels);home_phase=HOME_OPTIONS;inventory_age=32;detail_open();detail_age=16;glDisable(GL_DITHER);
   for(int kind=0;kind<2;kind++){
    int rw=kind?160:720,rh=kind?100:540;size_t bytes=(size_t)rw*rh*3;
    for(int pass=0;pass<2;pass++){
     int width=pass?960:720;glViewport(0,0,width,540);glDisable(GL_SCISSOR_TEST);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
     glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,kind?width:640,kind?540:480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
     if(kind)home_ammo_text("  123",width,540);else{detail_ui_viewport(width,540);detail_draw();}
     glFinish();glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(kind?width-rw:(width-rw)/2,kind?540-rh:0,rw,rh,GL_RGB,GL_UNSIGNED_BYTE,pixels+pass*bytes);glPixelStorei(GL_PACK_ALIGNMENT,4);
    }
    unsigned different=0,lit=0;for(size_t i=0;i<bytes;i++){different+=pixels[i]!=pixels[bytes+i];lit+=pixels[i]!=0;}
    fprintf(stderr,"%s 4:3/widescreen crop differences %u, lit samples %u\n",kind?"Ammo":"Menu",different,lit);CHECK_N(lit>100 && different<100);
   }
   detail_ui_viewport(640,720);GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);CHECK_N(viewport[0]==0 && viewport[1]==120 && viewport[2]==640 && viewport[3]==480);
   free(pixels);detail_force43=0;tr3_title_draw(w,h);fprintf(stderr,"PASS proportional centred menu panels/text, right-anchored ammo glyphs and tall-window fitting\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==0 && scene==123){
   glDisable(GL_DITHER);
   unsigned char *pixels=malloc(640*480*6);CHECK_N(pixels);int font=font_base;detail_force43=0;home_inventory_open(HOME_INVENTORY);inventory_age=32;font_base=-1;
   detail_resolution=0;tr3_title_draw(640,480);CHECK_N(resolution_row_differences(pixels)>1000);
   detail_resolution=4;tr3_title_draw(640,480);unsigned low=resolution_row_differences(pixels+640*480*3);fprintf(stderr,"Inventory row differences: %u\n",low);CHECK_N(low<500);
   unsigned long long error=0;for(int i=0;i<640*480*3;i++)error+=abs(pixels[i]-pixels[640*480*3+i]);double mean=(double)error/(640*480*3);
   fprintf(stderr,"Full versus 512x240 mean RGB difference: %.3f\n",mean);CHECK_N(mean<20);
   font_base=font;tr3_title_draw(640,480);CHECK_N(resolution_row_differences(pixels)>low+100);
   /* Exercise widescreen portal clipping and the letterboxed output path. */
   detail_force43=0;tr3_title_draw(960,540);CHECK_N(visual_width==683 && visual_height==240);CHECK_N(fabs(visual_pixel_scale-683.*540/(240*960))<.000001);
   detail_force43=1;tr3_title_draw(960,540);CHECK_N(visual_width==512 && visual_height==240 && fabs(visual_pixel_scale-1.6)<.000001);
   free(pixels);tr3_title_draw(w,h);fprintf(stderr,"PASS world/inventory native raster, preserved framing, sharp labels, widescreen and forced 4:3\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==0 && (scene==118 || scene==120 || scene==121)){
   Tr3Carry carry;tr3_home_carry(&home,&carry);carry.owned[3]=carry.owned[5]=1;carry.ammo[3]=carry.ammo[5]=20;tr3_home_restore_carry(&home,&carry,0);
   int entries[32],found=0,n=home_inventory_list(0,entries);for(int i=0;i<n;i++){int object=home_inventory_items[entries[i]].object;if(object==189 || object==191)found++;}CHECK_N(found==2);
   tr3_title_tick(TOMB_RING_BACK);for(int t=0;t<32;t++)tr3_title_tick(0);CHECK_N(home_phase==HOME_INVENTORY && inventory_age==32);
   if(scene==121){
    carry.small=1;tr3_home_restore_carry(&home,&carry,0);home.health=400;n=home_inventory_list(0,entries);
    for(int i=0;i<n;i++)if(home_inventory_items[entries[i]].object==201)option_index=i;
    tr3_title_tick(TOMB_RING_SELECT);CHECK_N(inventory_motion==3 && tr3_home_inventory_count(&home,201)==1);
    for(int t=0;t<25;t++){tr3_title_tick(0);tr3_home_test_input(TR3_FORWARD);if(t%4==0)tr3_title_draw(w,h);}
    CHECK_N(inventory_motion==4 && inventory_item_frame==25 && inventory_select_age==16 && home.health==400);
    for(int t=0;t<25;t++){tr3_title_tick(0);if(t%4==0)tr3_title_draw(w,h);}
    CHECK_N(inventory_motion==1 && inventory_item_frame==0 && !inventory_selected);
    for(int t=0;t<32;t++)tr3_title_tick(0);CHECK_N(home_phase==HOME_PLAY && home.health==900 && !tr3_home_inventory_count(&home,201));
    tr3_title_draw(w,h);fprintf(stderr,"PASS animated medipack selection, authored final frame, reverse animation, delayed single use and ring close\n");return glGetError()==GL_NO_ERROR;
   }
   Tr3Statistics before,after;tr3_home_statistics(&home,&before);
   tr3_title_tick(32);for(int t=0;t<48;t++){tr3_title_tick(0);tr3_home_test_input(TR3_FORWARD);if(t%8==0)tr3_title_draw(w,h);}
   tr3_home_statistics(&home,&after);CHECK_N(home_phase==HOME_OPTIONS && !inventory_motion && inventory_age==32 && before.ticks==after.ticks);
   tr3_title_tick(TOMB_RING_RIGHT);for(int t=0;t<24;t++)tr3_title_tick(0);CHECK_N(option_index==3);
   tr3_title_tick(TOMB_RING_SELECT);for(int t=0;t<16;t++)tr3_title_tick(0);CHECK_N(detail_screen && inventory_select_age==16);
   if(scene==118){tr3_title_draw(w,h);fprintf(stderr,"PASS inventory missing weapons, animated ring switch, frozen simulation and in-game Detail Levels\n");return glGetError()==GL_NO_ERROR;}
   detail_resolution=4;detail_force43=1;tr3_title_draw(w,h);CHECK_N(visual_width==512 && visual_height==240 && glGetError()==GL_NO_ERROR);
   tr3_title_tick(TOMB_RING_BACK);for(int t=0;t<16;t++)tr3_title_tick(0);CHECK_N(!inventory_selected && home_phase==HOME_OPTIONS);
   tr3_title_tick(16);for(int t=0;t<48;t++)tr3_title_tick(0);CHECK_N(home_phase==HOME_INVENTORY);
   tr3_title_tick(TOMB_RING_BACK);for(int t=0;t<31;t++){tr3_title_tick(0);tr3_home_test_input(TR3_FORWARD);CHECK_N(home_phase==HOME_INVENTORY);}
   tr3_title_tick(0);CHECK_N(home_phase==HOME_PLAY && !inventory_motion);tr3_title_draw(w,h);
   fprintf(stderr,"PASS in-game option return, low resolution rendering, ring return and 32-tick close\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==1 && scene==115){
   play_wad(34);CHECK_N(music);home.health=0;tr3_home_test_input(0);tr3_home_test_input(0);CHECK_N(home_death_ticks==1 && !music);Tr3HomeItem *lara=(Tr3HomeItem*)tr3_home_item(&home,level->lara);lara->flags|=0x100;tr3_home_test_input(0);tr3_home_test_input(0);CHECK_N(home_death_ticks==3);for(int t=0;t<304;t++)tr3_home_test_input(0);CHECK_N(home_phase==HOME_PASSPORT);for(int t=0;t<32;t++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(passport_page==2);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_TITLE);fprintf(stderr,"PASS first-death music stop, doubled disintegration timer and death passport exit\n");return glGetError()==GL_NO_ERROR;
  }
  if((index==9 || index==12) && scene==116){
   int height=tr3_death_height(index);
   home.y=height;home.health=1000;tr3_home_test_input(0);tr3_home_test_input(0);CHECK_N(home.health<=0 && home_death_ticks==270);fprintf(stderr,"PASS level %d authored fatal height\n",index);if(index==12)return glGetError()==GL_NO_ERROR;
  }
  if(index==0 && scene==113){
   home.health=0;for(int t=0;t<120;t++)tr3_home_test_input(0);CHECK_N(home_death_ticks==60 && home_phase==HOME_PLAY);tr3_title_tick(TOMB_RING_BACK);tr3_home_test_input(0);tr3_home_test_input(0);CHECK_N(home_phase==HOME_PLAY);tr3_title_tick(TOMB_RING_BACK);tr3_home_test_input(0);CHECK_N(home_phase==HOME_TITLE);fprintf(stderr,"PASS Home death input threshold and automatic title routing\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==1 && scene==114){
   snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-death-menu-fixture");home.health=777;CHECK_N(save_write_slot(14));home.health=0;
   for(int t=0;t<122;t++)tr3_home_test_input(0);CHECK_N(home_death_ticks==61 && home_phase==HOME_PLAY);tr3_title_tick(TOMB_RING_BACK);for(int t=0;t<4;t++)tr3_home_test_input(0);CHECK_N(home_phase==HOME_PASSPORT && passport_page==0 && inventory_selected);
   for(int t=0;t<32;t++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_BACK);CHECK_N(home_phase==HOME_PASSPORT);tr3_title_tick(TOMB_RING_RIGHT);CHECK_N(passport_page==2);tr3_title_tick(TOMB_RING_LEFT);CHECK_N(passport_page==0);save_open(1);CHECK_N(!save_screen);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(save_screen==2);save_tick(TOMB_RING_BACK);CHECK_N(!save_screen && home_phase==HOME_PASSPORT);CHECK_N(save_load_slot(14));CHECK_N(home.health==777 && !home_death_ticks && !home_death_requested && home_phase==HOME_PLAY);
   home.health=0;for(int t=0;t<602;t++)tr3_home_test_input(0);CHECK_N(home_phase==HOME_PLAY && home_death_ticks==301);for(int t=0;t<4;t++)tr3_home_test_input(0);CHECK_N(home_phase==HOME_PASSPORT);for(int t=0;t<32;t++)tr3_title_tick(0);tr3_title_draw(w,h);fprintf(stderr,"PASS shared death automatic/input timing, non-cancellable passport, no Save page, load cancel and restored live game\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==20 && scene==108){
   for(int n=14;n<=15;n++){CHECK_N(home_enter());Tr3HomeItem *p=(Tr3HomeItem*)tr3_home_item(&home,n);p->active=p->status=1;p->yaw=0;home.x=p->x;home.y=p->y;home.z=p->z+512;home.room=p->room;home.yaw=-32768;tr3_home_reset_camera(&home);int hit=0;
    for(int t=0;t<900;t++){if(home.health<1000)hit=1;home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(hit);CHECK_N(tr3_save_checkpoint_test(108));CHECK_N(tr3_save_continuation_test(108,60,w,h));p=(Tr3HomeItem*)tr3_home_item(&home,n);p->health=0;for(int t=0;t<240;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(p->health<=0);CHECK_N(tr3_save_checkpoint_test(108));
   }fprintf(stderr,"PASS All Hallows guard/dog attacks, deaths and rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==20 && scene==109){
   Tr3HomeItem *p=(Tr3HomeItem*)tr3_home_item(&home,9);home.x=p->x;home.y=p->y;home.z=p->z+371;home.room=p->room;home.yaw=p->yaw;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);int z=p->z,riding=0;
   for(int t=0;t<240;t++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);if(home.state==70)riding=1;}fprintf(stderr,"zip riding%d Lara state%d pos%d,%d,%d room%d hands%d zip state%d status%d pos%d,%d,%d\n",riding,home.state,home.x,home.y,home.z,home.room,home.hands_busy,p->state,p->status,p->x,p->y,p->z);CHECK_N(riding && p->z!=z);CHECK_N(tr3_save_checkpoint_test(109));CHECK_N(tr3_save_continuation_test(109,30,w,h));for(int t=0;t<400;t++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}p=(Tr3HomeItem*)tr3_home_item(&home,9);CHECK_N(!p->active && home.state!=70);fprintf(stderr,"PASS All Hallows zipline mounting, travel, save continuation and release\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==20 && scene==110){
   CHECK_N(tr3_save_checkpoint_test(110));home.room=21;home.x=32256;home.z=38400;home.y=tr3_home_floor(&home,home.x,level->rooms[21].top+256,home.z);home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;for(int t=0;t<8 && !tr3_home_completed(&home);t++)tr3_home_step(&home,0);CHECK_N(tr3_home_completed(&home));home_finish();CHECK_N(home_phase==HOME_STATISTICS && start_level==20 && loading_picture);tr3_title_draw(w,h);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_TITLE);fprintf(stderr,"PASS All Hallows saved level, authored exit, statistics and title return\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==20 && scene==111){
   home.y=9999;home.health=1000;home.gravity=1;home.fall=0;tr3_home_step(&home,0);CHECK_N(home.health>0);home.y=10000;for(int t=0;t<2;t++)tr3_home_test_input(0);CHECK_N(home.health<=0 && home_phase==HOME_PLAY);for(int t=0;t<60;t++)tr3_home_test_input(0);CHECK_N(home_phase==HOME_PLAY);for(int t=0;t<6;t++)tr3_home_test_input(0);CHECK_N(home_phase==HOME_PASSPORT);tr3_title_draw(w,h);fprintf(stderr,"PASS All Hallows fatal-height boundary and delayed death passport\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==19 && scene==107){
   Tr3Carry carry={0};tr3_home_carry(&home,&carry);carry.history[1]=(Tr3Statistics){.ticks=1234,.kills=40000,.medipacks=200,.secrets=63};carry.history[2]=(Tr3Statistics){.ticks=5678,.kills=40000,.medipacks=201,.secrets=15};tr3_home_restore_carry(&home,&carry,19);CHECK_N(tr3_save_checkpoint_test(107));tr3_home_carry(&home,&ending_carry);CHECK_N(ending_carry.history[1].ticks==1234 && ending_carry.history[2].medipacks==201);ending_totals();CHECK_N(ending_statistics.ticks==6912 && ending_statistics.secrets==10 && ending_total_kills==80000 && ending_total_medipacks==401);
   home_phase=HOME_STATISTICS;ending_statistics.secrets=57;ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_TITLE);
   start_level=19;home_phase=HOME_STATISTICS;ending_statistics.secrets=58;ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(start_level==20 && carry_pending);for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}CHECK_N(home_phase==HOME_PLAY && start_level==20);fprintf(stderr,"PASS campaign history save/load, wide totals, 57-secret title return and 58-secret All Hallows unlock\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==19 && scene==102){
   Tr3HomeItem *boss=(Tr3HomeItem*)tr3_home_item(&home,22);boss->active=boss->status=1;int oldx=boss->x,oldz=boss->z;for(int t=0;t<240;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(boss->x!=oldx || boss->z!=oldz);CHECK_N(tr3_save_checkpoint_test(102));CHECK_N(tr3_save_continuation_test(102,60,w,h));boss=(Tr3HomeItem*)tr3_home_item(&home,22);
   boss->health=0;int recovered=0;for(int t=0;t<1800;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(boss->health==200){recovered=1;break;}}fprintf(stderr,"Willard recovery health%d state%d goal%d frame%d timer%d status%d room%d\n",boss->health,boss->state,boss->goal,boss->frame,boss->age,boss->status,boss->room);CHECK_N(recovered);CHECK_N(tr3_save_checkpoint_test(102));fprintf(stderr,"PASS Meteorite Cavern Willard arena movement, stun recovery and rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==19 && scene==105){
   Tr3HomeItem *boss=(Tr3HomeItem*)tr3_home_item(&home,22);home.x=boss->x;home.z=boss->z+3072;home.y=boss->y;home.room=boss->room;home.yaw=-32768;home.health=1000;boss->active=boss->status=1;boss->yaw=0;boss->animation=tr3_u16(tr3_model(level,49)+16)+13;boss->frame=tr3_i16(level->animations.data+32*boss->animation+16)+39;boss->state=boss->goal=10;tr3_home_reset_camera(&home);
   for(int t=0;t<300 && home.health>0;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}fprintf(stderr,"Willard plasma health%d burn%d\n",home.health,home.burning);CHECK_N(home.health<=0 && (home.burning&2));for(int t=0;t<8;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}fprintf(stderr,"PASS Willard homing plasma kills Lara with green burning effects\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==19 && scene==106){
   Tr3HomeItem *guard=(Tr3HomeItem*)tr3_home_item(&home,28);home.x=guard->x;home.y=guard->y;home.z=guard->z+512;home.room=guard->room;home.yaw=-32768;home.health=1000;guard->yaw=0;guard->active=guard->status=1;tr3_home_reset_camera(&home);int shots=0;
   for(int t=0;t<600;t++){if(home.health<1000)shots=1;home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}fprintf(stderr,"SMG test health%d state%d goal%d pos%d,%d,%d Lara%d,%d,%d room%d/%d\n",guard->health,guard->state,guard->goal,guard->x,guard->y,guard->z,home.x,home.y,home.z,guard->room,home.room);CHECK_N(shots);CHECK_N(tr3_save_checkpoint_test(106));CHECK_N(tr3_save_continuation_test(106,60,w,h));guard=(Tr3HomeItem*)tr3_home_item(&home,28);guard->health=0;for(int t=0;t<150;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(guard->status==2);fprintf(stderr,"PASS Meteorite Cavern SMG guard shooting, saved continuation and death\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==19 && scene==104){
   for(int n=23;n<=26;n++){Tr3HomeItem *p=(Tr3HomeItem*)tr3_home_item(&home,n);int obj=p->object;home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=home.pitch=home.roll=home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);for(int t=0;t<160;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}CHECK_N(tr3_home_inventory_count(&home,obj)==1 && !tr3_home_completed(&home));CHECK_N(tr3_save_checkpoint_test(104));}
   Tr3HomeItem *boss=(Tr3HomeItem*)tr3_home_item(&home,22);boss->active=boss->status=1;boss->health=0;for(int t=0;t<1800 && boss->health<=0;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(boss->health==200 && boss->item_flags[1]==1);boss->health=0;home.x=boss->x;home.y=boss->y;home.z=boss->z+2048;home.room=boss->room;home.yaw=-32768;tr3_home_reset_camera(&home);
   for(int t=0;t<900 && boss->status!=2;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(boss->status==2 && tr3_home_tony(&home)->dead);CHECK_N(tr3_save_checkpoint_test(104));fprintf(stderr,"PASS four independent artefact pickups, final recovery, Willard permanent death and saved completion state\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==19 && scene==103){
   home.room=29;home.x=22016;home.z=26112;home.y=tr3_home_floor(&home,home.x,level->rooms[29].top+256,home.z);home.health=1000;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;for(int t=0;t<8 && !tr3_home_completed(&home);t++)tr3_home_step(&home,0);CHECK_N(tr3_home_completed(&home));home_finish();CHECK_N(home_phase==HOME_END_MOVIE && startup_movie && startup_stage==START_ENDGAME);startup_movie_advance(startup_info.frames);CHECK_N(home_phase==HOME_CREDITS);
   for(int t=0;t<5000 && home_phase==HOME_CREDITS;t++){tr3_title_tick(0);tr3_title_draw(w,h);}CHECK_N(home_phase==HOME_STATISTICS && loading_picture);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_TITLE);fprintf(stderr,"PASS Meteorite Cavern exit, ending movie, all credit pictures, final statistics and title return\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==18 && scene==98){
   for(int pass=0;pass<2;pass++){CHECK_N(home_enter());int n=pass?41:130;Tr3HomeItem *enemy=(Tr3HomeItem*)tr3_home_item(&home,n);enemy->x=home.x-1024;enemy->z=home.z;enemy->y=home.y-(pass?0:256);enemy->room=home.room;enemy->yaw=16384;enemy->active=enemy->status=1;home.yaw=-16384;tr3_home_reset_camera(&home);
    for(int t=0;t<120;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_save_checkpoint_test(98));CHECK_N(tr3_save_continuation_test(98,60,w,h));enemy=(Tr3HomeItem*)tr3_home_item(&home,n);home.health=1000;tr3_home_test_input(32);for(int t=0;t<100;t++)tr3_home_test_input(0);
    for(int t=0;t<2000 && enemy->health>0;t++){home.health=1000;home.yaw=(int16_t)(atan2(enemy->x-home.x,enemy->z-home.z)*10430.378350470453);tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}fprintf(stderr,"Tinnos enemy%d health%d state%d\n",n,enemy->health,enemy->state);CHECK_N(enemy->health<=0);for(int t=0;t<200;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_save_checkpoint_test(98));CHECK_N(tr3_save_continuation_test(98,60,w,h));
   }fprintf(stderr,"PASS Tinnos insect and warrior targeting, deaths, effects and save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==18 && scene==99){
   Tr3HomeItem *nest=(Tr3HomeItem*)tr3_home_item(&home,37);nest->room=home.room;nest->x=home.x-2048;nest->y=home.y-512;nest->z=home.z;nest->active=nest->status=1;nest->timer=150;nest->health=150;int seen=0;
   for(int t=0;t<1400;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);for(int j=26;j<=28;j++){const Tr3HomeItem *p=tr3_home_item(&home,j);if(p->active && p->status==1)seen|=1<<(j-26);}if(t==700){CHECK_N(tr3_save_checkpoint_test(99));CHECK_N(tr3_save_continuation_test(99,60,w,h));nest=(Tr3HomeItem*)tr3_home_item(&home,37);}}
   fprintf(stderr,"Tinnos nest pool mask%d timer%d\n",seen,nest->timer);CHECK_N(seen==6);
   /* The original emitter-relative status lookup sees active waterfall 63 and skips wasp 26. */
   Tr3HomeItem *waterfall=(Tr3HomeItem*)tr3_home_item(&home,63);waterfall->status=waterfall->active=0;nest->item_flags[0]=0;
   for(int t=0;t<8;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);const Tr3HomeItem *p=tr3_home_item(&home,26);if(p->active && p->status==1)seen|=1;}
   CHECK_N(seen==7);CHECK_N(tr3_save_checkpoint_test(99));fprintf(stderr,"PASS Tinnos nest original status-lookup quirk, complete insect pool and saved continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==18 && scene==100){
   home.room=115;home.x=11264;home.y=1280;home.z=79360;home.yaw=-32768;home.speed=home.fall=home.gravity=home.water=0;tr3_home_reset_camera(&home);Tr3HomeItem *dragon=(Tr3HomeItem*)tr3_home_item(&home,99);dragon->flags=0x3e00;dragon->active=dragon->status=1;dragon->health=90;int seen=0;
   for(int t=0;t<300;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(dragon->item_flags[1]>0)seen=1;if(t==150){CHECK_N(tr3_save_checkpoint_test(100));CHECK_N(tr3_save_continuation_test(100,60,w,h));dragon=(Tr3HomeItem*)tr3_home_item(&home,99);}}
   CHECK_N(seen);CHECK_N(tr3_save_checkpoint_test(100));fprintf(stderr,"PASS Tinnos dragon flame animation, particles and saved continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==18 && scene==101){
   home.room=206;home.x=17920;home.z=65024;home.y=tr3_home_floor(&home,home.x,level->rooms[206].top+256,home.z);home.health=1000;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;for(int t=0;t<8 && !tr3_home_completed(&home);t++)tr3_home_step(&home,0);CHECK_N(tr3_home_completed(&home));home_finish();CHECK_N(home_phase==HOME_CINEMATIC);for(int t=0;t<10000 && home_phase==HOME_CINEMATIC;t++){ending_tick(0);tr3_title_draw(w,h);}CHECK_N(home_phase==HOME_STATISTICS);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(start_level==19);for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}CHECK_N(home_phase==HOME_PLAY);fprintf(stderr,"PASS Tinnos authored exit, complete cinematic, statistics and Meteorite Cavern loading\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==17 && scene==96){
   Tr3HomeItem *mutant=(Tr3HomeItem*)tr3_home_item(&home,47),*worker=(Tr3HomeItem*)tr3_home_item(&home,74);worker->x=mutant->x;worker->y=mutant->y;worker->z=mutant->z+1024;worker->room=mutant->room;worker->yaw=-32768;worker->active=worker->status=mutant->active=mutant->status=1;mutant->yaw=0;home.x=mutant->x+768;home.z=mutant->z+2048;home.room=mutant->room;home.y=tr3_home_floor(&home,home.x,mutant->y,home.z);home.yaw=-32768;tr3_home_reset_camera(&home);int burn=0,gas=0,fire=0;
   for(int t=0;t<2400 && mutant->health>0;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(mutant->item_flags[3]>burn)burn=mutant->item_flags[3];for(int j=home_fx.active.head;j>=0;j=home_fx.active.next[j])if(home_fx.object[j]==307){if(home_bubbles[j].counter)gas=1;else fire=1;}if(t==200){CHECK_N(tr3_save_checkpoint_test(96));CHECK_N(tr3_save_continuation_test(96,60,w,h));mutant=(Tr3HomeItem*)tr3_home_item(&home,47);worker=(Tr3HomeItem*)tr3_home_item(&home,74);}}
   fprintf(stderr,"Mines worker fight: burn%d mutant%d worker%d gas%d fire%d\n",burn,mutant->health,worker->health,gas,fire);CHECK_N(burn>80 && mutant->health<=0 && worker->health==36);for(int t=0;t<100;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_save_checkpoint_test(96));fprintf(stderr,"PASS Mines worker targets mutant, burns it to death and preserves friendly health\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==17 && scene==97){
   for(int side=0;side<2;side++){CHECK_N(home_enter());Tr3HomeItem *cart=(Tr3HomeItem*)tr3_home_item(&home,54);home.x=cart->x+200;home.y=cart->y;home.z=cart->z;home.room=cart->room;home.yaw=cart->yaw;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;for(int t=0;t<3;t++)tr3_home_test_input(TR3_ACTION);Tr3CourseSnapshot course;CHECK_N(tr3_home_course(&home,&course) && course.vehicle==54);cart->health=49;cart->item_flags[0]=0;home.animation=tr3_u16(tr3_model(level,11)+16)+45;home.frame=tr3_i16(level->animations.data+32*home.animation+16);home.state=home.goal=4;
    for(int t=0;t<500;t++){tr3_home_test_input(TR3_ROLL|(side?TR3_RIGHT:TR3_LEFT));tr3_title_draw(w,h);tr3_home_course(&home,&course);if(course.vehicle<0)break;}fprintf(stderr,"Mines dismount side%d vehicle%d state%d\n",side,course.vehicle,home.state);CHECK_N(course.vehicle<0);CHECK_N(tr3_save_checkpoint_test(97));
   }fprintf(stderr,"PASS Mines stopped-cart dismounts on both sides\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==17 && scene==94){
   for(int pass=0;pass<3;pass++){CHECK_N(home_enter());int n=pass==0?54:pass==1?62:72;Tr3HomeItem *cart=(Tr3HomeItem*)tr3_home_item(&home,n);home.x=cart->x+200;home.y=cart->y;home.z=cart->z;home.room=cart->room;home.yaw=cart->yaw;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;tr3_home_reset_camera(&home);
    for(int t=0;t<300;t++){tr3_home_test_input(t<2?TR3_ACTION:0);tr3_title_draw(w,h);}Tr3CourseSnapshot course;tr3_home_course(&home,&course);fprintf(stderr,"Cart%d mounted=%d state%d pos%d,%d flags%x\n",n,course.vehicle,home.state,cart->x,cart->z,cart->health);fprintf(stderr,"Cart anim %d frame %d base %d goal %d\n",home.animation,home.frame,tr3_u16(tr3_model(level,11)+16),home.goal);fprintf(stderr,"phase %d health%d screens%d,%d,%d\n",home_phase,home.health,save_screen,c_screen,sound_screen);CHECK_N(course.vehicle==n);int x=cart->x,z=cart->z;CHECK_N(tr3_save_checkpoint_test(94));CHECK_N(tr3_save_continuation_test(94,30,w,h));cart=(Tr3HomeItem*)tr3_home_item(&home,n);
    for(int t=0;t<60;t++){home.health=1000;tr3_home_test_input(TR3_CROUCH);tr3_title_draw(w,h);}fprintf(stderr,"Cart%d travel %d,%d state%d health%d\n",n,cart->x-x,cart->z-z,home.state,home.health);CHECK_N(cart->x!=x || cart->z!=z);CHECK_N(tr3_save_checkpoint_test(94));
   }fprintf(stderr,"PASS Mines three carts boarding, travel, ducking and rendered save continuation fixtures\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==17 && scene==95){
   home.room=3;home.x=7680;home.z=14848;home.y=tr3_home_floor(&home,home.x,level->rooms[3].top+256,home.z);home.health=1000;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;for(int t=0;t<8 && !tr3_home_completed(&home);t++)tr3_home_step(&home,0);CHECK_N(tr3_home_completed(&home));home_finish();CHECK_N(home_phase==HOME_STATISTICS);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(start_level==18);for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}CHECK_N(home_phase==HOME_PLAY);fprintf(stderr,"PASS Mines authored exit, statistics and Lost City of Tinnos loading\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==17 && scene==93){
   for(int pass=0;pass<3;pass++){CHECK_N(home_enter());int n=pass==0?147:pass==1?47:74;Tr3HomeItem *enemy=(Tr3HomeItem *)tr3_home_item(&home,n);CHECK_N(enemy->object==(pass==0?46:pass==1?42:50));enemy->active=1;enemy->status=1;enemy->yaw=0;enemy->x=home.x;enemy->y=home.y;enemy->z=home.z-1024;enemy->room=home.room;home.x=enemy->x;home.y=enemy->y;home.z=enemy->z+1024;home.room=enemy->room;home.yaw=-32768;home.speed=home.fall=home.gravity=home.water=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
    if(pass==2){for(int t=0;t<60;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(home.health==1000);}
    tr3_home_test_input(32);for(int t=0;t<80;t++)tr3_home_test_input(0);int hp=enemy->health;
    for(int t=0;t<1600 && enemy->health>0;t++){home.health=1000;home.yaw=(int16_t)(atan2(enemy->x-home.x,enemy->z-home.z)*10430.378350470453);tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}fprintf(stderr,"Mines creature %d health %d state %d Lara %d poison %d\n",n,enemy->health,enemy->state,home.health,home.poison);CHECK_N(enemy->health<hp);CHECK_N(enemy->health<=0);home.health=1000;CHECK_N(tr3_save_checkpoint_test(93));CHECK_N(tr3_save_continuation_test(93,60,w,h));
   }fprintf(stderr,"PASS Mines three creature render/target/damage/death and saved continuation fixtures\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==16 && scene==92){
   const Tr3HomeItem *key=tr3_home_item(&home,102);home.x=key->x;home.y=key->y-300;home.z=key->z;home.room=key->room;home.water=1;home.animation=108;home.frame=tr3_i16(level->animations.data+32*108+16);home.state=home.goal=13;home.air=1800;home.health=1000;home.speed=home.fall=home.gravity=home.hands_busy=0;tr3_home_reset_camera(&home);
   for(int t=0;t<200;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}int cold=tr3_home_exposure(&home);CHECK_N(cold>=0 && cold<600);CHECK_N(tr3_save_checkpoint_test(92));CHECK_N(tr3_home_exposure(&home)==cold);CHECK_N(tr3_save_continuation_test(92,30,w,h));
   home.x=32256;home.y=-3712;home.z=4608;home.room=12;home.water=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;tr3_home_reset_camera(&home);cold=tr3_home_exposure(&home);for(int t=0;t<100;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_home_exposure(&home)>cold);fprintf(stderr,"PASS Antarctica underwater cold meter, warming and saved exposure continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==16 && scene==91){
   for(int side=0;side<2;side++){CHECK_N(home_enter());Tr3HomeItem *boat=(Tr3HomeItem*)tr3_home_item(&home,3);home.x=boat->x;home.y=boat->y;home.z=boat->z;home.room=boat->room;home.yaw=boat->yaw;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
    for(int t=0;t<200;t++)tr3_home_test_input(0);Tr3CourseSnapshot course;CHECK_N(tr3_home_course(&home,&course) && course.vehicle==3);
    for(int t=0;t<200;t++){home.health=1000;tr3_home_test_input(TR3_ROLL|(side?TR3_RIGHT:TR3_LEFT));tr3_title_draw(w,h);tr3_home_course(&home,&course);if(course.vehicle<0)break;}fprintf(stderr,"Boat exit side%d vehicle%d state%d water%d\n",side,course.vehicle,home.state,home.water);CHECK_N(course.vehicle<0);CHECK_N(tr3_save_checkpoint_test(91));
   }fprintf(stderr,"PASS Antarctica boat left/right dismounts and save restoration\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==16 && scene==89){
   CHECK_N(startup_open_movie(START_ANTARCTICA));home_phase=HOME_LEVEL_MOVIE;tr3_title_draw(w,h);startup_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_LEVEL_MOVIE);startup_tick(2);CHECK_N(home_phase==HOME_LOAD_FADE_IN);CHECK_N(home_enter());home_phase=HOME_PLAY;
   home.room=85;home.x=44544;home.z=59904;home.y=tr3_home_floor(&home,home.x,level->rooms[85].top+256,home.z);home.health=1000;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
   for(int t=0;t<8 && !tr3_home_completed(&home);t++)tr3_home_step(&home,0);CHECK_N(tr3_home_completed(&home));home_finish();CHECK_N(home_phase==HOME_CINEMATIC && strstr(campaign_levels[16].ending_file,"cut3"));for(int t=0;t<120;t++){ending_tick(0);tr3_title_draw(w,h);}ending_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_STATISTICS);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(start_level==17);for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}CHECK_N(home_phase==HOME_PLAY);fprintf(stderr,"PASS Antarctica intro movie/skip, authored exit, CUT3, statistics and RX-Tech Mines transition\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==16 && scene==90){
   Tr3HomeItem *emitter=(Tr3HomeItem*)tr3_home_item(&home,14);emitter->active=1;emitter->status=1;emitter->flags=0x3e00;home.room=emitter->room;home.x=emitter->x-1024;home.y=emitter->y;home.z=emitter->z;tr3_home_reset_camera(&home);int seen=0;
   for(int t=0;t<80;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);const Tr3GunShell *fx;const uint8_t *alive;int n=tr3_home_gun_shells(&home,&fx,&alive);for(int j=0;j<n;j++)if(home_fx.active.linked[j] && home_fx.object[j]==307)seen=1;}CHECK_N(seen);CHECK_N(tr3_save_checkpoint_test(90));CHECK_N(tr3_save_continuation_test(90,60,w,h));fprintf(stderr,"PASS Antarctica animated emitter, particles and rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==16 && scene==87){
   for(int pass=0;pass<2;pass++){CHECK_N(home_enter());int n=pass?150:89;Tr3HomeItem *enemy=(Tr3HomeItem *)tr3_home_item(&home,n);CHECK_N(enemy->object==(pass?41:39) && enemy->health==(pass?16:34));enemy->active=1;enemy->status=1;home.x=enemy->x;home.y=enemy->y;home.z=enemy->z-(pass?300:1024);home.room=enemy->room;home.yaw=0;home.speed=home.fall=home.gravity=home.water=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
    for(int t=0;t<800 && home.health==1000;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}fprintf(stderr,"Antarctica enemy %d health %d Lara %d state %d\n",n,enemy->health,home.health,enemy->state);CHECK_N(home.health<1000);CHECK_N(tr3_save_checkpoint_test(87));CHECK_N(tr3_save_continuation_test(87,60,w,h));enemy=(Tr3HomeItem *)tr3_home_item(&home,n);home.health=1000;tr3_home_test_input(32);for(int t=0;t<100;t++)tr3_home_test_input(0);
    for(int t=0;t<1600 && enemy->health>0;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}CHECK_N(enemy->health<=0);CHECK_N(tr3_save_checkpoint_test(87));
   }fprintf(stderr,"PASS Antarctica RX-Tech guard/husky attacks, pistol targeting/death and save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==16 && scene==88){
   Tr3HomeItem *boat=(Tr3HomeItem *)tr3_home_item(&home,3);CHECK_N(boat->object==15);home.x=boat->x;home.y=boat->y;home.z=boat->z;home.room=boat->room;home.yaw=boat->yaw;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   for(int t=0;t<200;t++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}Tr3CourseSnapshot course;CHECK_N(tr3_home_course(&home,&course) && course.vehicle==3);int x=boat->x,z=boat->z;for(int t=0;t<200;t++){home.health=1000;tr3_home_test_input(TR3_ACTION|TR3_RIGHT);tr3_title_draw(w,h);}fprintf(stderr,"Boat displacement %d %d speed %d room %d state %d\n",boat->x-x,boat->z-z,boat->speed,boat->room,home.state);CHECK_N(boat->x!=x || boat->z!=z);CHECK_N(tr3_save_checkpoint_test(88));CHECK_N(tr3_save_continuation_test(88,60,w,h));fprintf(stderr,"PASS Antarctica boat mount, acceleration/steering, collision and save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==15 && scene==86){
   for(int kind=66;kind<=68;kind++){
    CHECK_N(home_enter());int index=-1,beacon=-1;for(unsigned j=0;j<level->items.count;j++){if(index<0 && tr3_home_item(&home,j)->object==kind)index=(int)j;if(beacon<0 && tr3_home_item(&home,j)->object==318)beacon=(int)j;}CHECK_N(index>=0 && beacon>=0);
    Tr3HomeItem *laser=(Tr3HomeItem *)tr3_home_item(&home,index),*light=(Tr3HomeItem *)tr3_home_item(&home,beacon);laser->active=1;laser->status=1;laser->flags=0x3e00;laser->health=1;light->active=1;light->status=1;light->flags=0x3e00;home.x=laser->x;home.z=laser->z;home.y=laser->y+500;home.room=laser->room;home.health=1000;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=0;tr3_home_reset_camera(&home);
    Tr3LaserVertex vertices[231];CHECK_N(tr3_home_security_laser(&home,index,vertices)>=9);CHECK_N(home.health==(kind==66?1000:kind==67?990:0));CHECK_N(light->item_flags[3]&0x4000);int yaw=light->yaw;home.x-=4096;home.health=1000;for(int t=0;t<8;t++)tr3_home_test_input(0);CHECK_N(light->yaw!=yaw);CHECK_N(tr3_save_checkpoint_test(86));CHECK_N(tr3_save_continuation_test(86,30,w,h));
   }
   CHECK_N(home_enter());int index=-1;for(unsigned j=0;j<level->items.count;j++)if(tr3_home_item(&home,j)->object==291){index=(int)j;break;}CHECK_N(index>=0);Tr3HomeItem *laser=(Tr3HomeItem *)tr3_home_item(&home,index);laser->active=1;laser->status=1;laser->flags=0x3e00;int x=laser->x,z=laser->z;home.x=x;home.z=z;home.y=laser->y;home.room=laser->room;home.health=1000;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=0;tr3_home_reset_camera(&home);
   for(int t=0;t<4;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}fprintf(stderr,"Moving laser damage health=%d x=%d z=%d\n",home.health,laser->x,laser->z);CHECK_N(home.health<=975);home.x-=4096;for(int t=0;t<60;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(laser->x!=x || laser->z!=z);CHECK_N(tr3_save_checkpoint_test(86));CHECK_N(tr3_save_continuation_test(86,60,w,h));fprintf(stderr,"PASS Area 51 alarm/damage/lethal beams, alarm beacons, moving laser damage and rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==15 && scene==85){
   int pickup=-1;for(unsigned j=0;j<level->items.count;j++)if(tr3_home_item(&home,j)->object==165){pickup=(int)j;break;}CHECK_N(pickup>=0);
   const Tr3HomeItem *weapon=tr3_home_item(&home,pickup);home.x=weapon->x;home.y=weapon->y;home.z=weapon->z;home.room=weapon->room;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;
   for(int t=0;t<180 && !tr3_home_inventory_count(&home,190);t++)tr3_home_step(&home,TR3_ACTION);CHECK_N(tr3_home_inventory_count(&home,190));for(int t=0;t<120;t++)tr3_home_step(&home,0);
   int entries[32],found=0,count=home_inventory_list(0,entries);for(int j=0;j<count;j++)if(home_inventory_items[entries[j]].object==190)found=1;CHECK_N(found);
   Tr3HomeItem *guard=(Tr3HomeItem *)tr3_home_item(&home,230);guard->active=1;guard->status=1;home.room=guard->room;home.x=guard->x-1024;home.y=guard->y;home.z=guard->z;home.yaw=16384;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;tr3_home_reset_camera(&home);
   CHECK_N(tr3_home_inventory_select(&home,190));for(int t=0;t<160;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_home_gun_type(&home)==5 && home.hands_busy==4);
   int ammo=tr3_home_weapon_ammo(&home),shell_seen=0;for(int t=0;t<600 && guard->health>0;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);const Tr3GunShell *shells;const uint8_t *alive;int n=tr3_home_gun_shells(&home,&shells,&alive);for(int j=0;j<n;j++)if(alive[j] && shells[j].object==366)shell_seen=1;}
   fprintf(stderr,"MP5 ammo %d -> %d guard hp %d shell %d\n",ammo,tr3_home_weapon_ammo(&home),guard->health,shell_seen);CHECK_N(guard->health<=0 && shell_seen && tr3_home_weapon_ammo(&home)<ammo);CHECK_N(tr3_save_checkpoint_test(85));CHECK_N(tr3_save_continuation_test(85,60,w,h));
   home.yaw=-16384;ammo=tr3_home_weapon_ammo(&home);for(int t=0;t<60;t++){home.health=1000;tr3_home_test_input(TR3_ACTION|TR3_FORWARD|TR3_WALK);tr3_title_draw(w,h);}CHECK_N(tr3_home_weapon_ammo(&home)<ammo);CHECK_N(tr3_save_checkpoint_test(85));CHECK_N(tr3_save_continuation_test(85,30,w,h));fprintf(stderr,"PASS Area 51 MP5 pickup, inventory, stationary/moving fire, soldier targeting/death, shells and save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==15 && scene==82){
   Tr3HomeItem *guard=(Tr3HomeItem *)tr3_home_item(&home,230);CHECK_N(guard->object==63 && guard->health==45);guard->active=1;guard->status=1;home.x=guard->x-1024;home.z=guard->z;home.y=guard->y;home.room=guard->room;home.health=1000;tr3_home_reset_camera(&home);
   for(int t=0;t<600 && home.health==1000;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}fprintf(stderr,"Area 51 guard state %d Lara health %d\n",guard->state,home.health);CHECK_N(home.health<1000);CHECK_N(tr3_save_checkpoint_test(82));CHECK_N(tr3_save_continuation_test(82,60,w,h));
   CHECK_N(home_enter());for(int n=225;n<=226;n++){Tr3HomeItem *orca=(Tr3HomeItem *)tr3_home_item(&home,n);orca->active=1;orca->status=1;int x=orca->x,z=orca->z;home.room=orca->room;home.x=orca->x;home.y=orca->y;home.z=orca->z+1024;tr3_home_reset_camera(&home);for(int t=0;t<120;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(orca->x!=x || orca->z!=z);CHECK_N(orca->health==-16384);CHECK_N(tr3_save_checkpoint_test(82));CHECK_N(tr3_save_continuation_test(82,60,w,h));}fprintf(stderr,"PASS Area 51 soldiers, orcas and rendered save continuations\n");return 1;
  }
  if(index==15 && scene==83){
   Tr3HomeItem *missile=(Tr3HomeItem *)tr3_home_item(&home,70);missile->active=1;missile->status=1;missile->flags=0x3e00;home.x=missile->x-12000;home.y=missile->y;home.z=missile->z;home.room=missile->room;tr3_home_reset_camera(&home);int y=missile->y;
   for(int t=0;t<360;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}fprintf(stderr,"missile checkpoint y=%d initial=%d fall=%d state=%d goal=%d required=%d active=%d status=%d Lara=%d burn=%d phase=%d\n",missile->y,y,missile->fall,missile->state,missile->goal,missile->required,missile->active,missile->status,home.health,home.burning,home_phase);CHECK_N(missile->y<y && missile->fall<0);CHECK_N(tr3_save_checkpoint_test(83));CHECK_N(tr3_save_continuation_test(83,60,w,h));
   for(int t=0;t<1800;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}missile=(Tr3HomeItem *)tr3_home_item(&home,70);fprintf(stderr,"Area 51 missile status %d state %d goal %d required %d\n",missile->status,missile->state,missile->goal,missile->required);CHECK_N(missile->status==3);CHECK_N(tr3_home_item(&home,72)->goal==2 && tr3_home_item(&home,77)->goal==2);CHECK_N(tr3_save_checkpoint_test(83));fprintf(stderr,"PASS Area 51 missile launch, linked machinery, effects and save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==15 && scene==84){
   const Tr3HomeItem *stone=tr3_home_item(&home,44);home.x=stone->x;home.y=stone->y;home.z=stone->z;home.room=stone->room;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;tr3_home_set_regions(&home,32|64|128);tr3_home_reset_camera(&home);CHECK_N(tr3_save_checkpoint_test(84));
   for(int t=0;t<240 && !tr3_home_completed(&home);t++)tr3_home_step(&home,TR3_ACTION);CHECK_N(tr3_home_completed(&home) && tr3_home_inventory_count(&home,241));home_finish();CHECK_N(home_phase==HOME_STATISTICS && ending_regions==480);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_GLOBE && globe_row==5);fprintf(stderr,"PASS Area 51 Element 115 pickup, Nevada completion and Antarctica globe unlock\n");return 1;
  }
  if(index==14 && scene==81){
   const Tr3HomeItem *card=tr3_home_item(&home,179);home.x=card->x;home.y=card->y;home.z=card->z;home.room=card->room;home.yaw=0;home.animation=222;home.frame=tr3_i16(level->animations.data+222*32+16);home.state=home.goal=71;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;tr3_home_reset_camera(&home);
   for(int t=0;t<240 && !tr3_home_inventory_count(&home,210);t++){tr3_home_test_input(TR3_ACTION|TR3_CROUCH);tr3_title_draw(w,h);}fprintf(stderr,"Compound card179 inventory=%d state=%d animation=%d room=%d xyz=%d,%d,%d\n",tr3_home_inventory_count(&home,210),home.state,home.animation,home.room,home.x,home.y,home.z);CHECK_N(tr3_home_inventory_count(&home,210));CHECK_N(tr3_save_checkpoint_test(81));CHECK_N(tr3_save_continuation_test(81,60,w,h));fprintf(stderr,"PASS Compound low-clearance keycard pickup and save continuation\n");return 1;
  }
  if(index==14 && scene==80){
   const int lasers[]={2,52,191};
   for(int k=0;k<3;k++){CHECK_N(home_enter());Tr3HomeItem *laser=(Tr3HomeItem *)tr3_home_item(&home,lasers[k]),*gun=(Tr3HomeItem *)tr3_home_item(&home,194);laser->flags=0x3e00;laser->active=1;laser->status=1;laser->health=1;gun->flags=0x3e00;gun->active=1;gun->status=1;home.x=laser->x;home.z=laser->z;home.y=laser->y+500;home.room=laser->room;home.health=1000;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;tr3_home_reset_camera(&home);CHECK_N(tr3_save_checkpoint_test(80));
    gun=(Tr3HomeItem *)tr3_home_item(&home,194);Tr3LaserVertex a[231],b[231];int n=tr3_home_security_laser(&home,lasers[k],a),health=home.health;CHECK_N(n>=9 && (gun->item_flags[3]&0x4000));CHECK_N(health==(k==0?1000:k==1?990:0));CHECK_N(save_load_slot(14));int m=tr3_home_security_laser(&home,lasers[k],b);CHECK_N(m==n && home.health==health && !memcmp(a,b,(size_t)n*sizeof *a));tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
   }
   CHECK_N(home_enter());Tr3HomeItem *gun=(Tr3HomeItem *)tr3_home_item(&home,194);gun->active=1;gun->status=1;gun->flags=0x3e00;gun->item_flags[3]|=0x4000;home.x=gun->x;home.z=gun->z+1024;home.y=gun->y;home.room=gun->room;home.health=1000;tr3_home_reset_camera(&home);int fired=0;for(int t=0;t<400;t++){tr3_home_test_input(0);tr3_title_draw(w,h);if(gun->age){fired=1;break;}}fprintf(stderr,"Security gun state=%d age=%d health=%d Lara=%d\n",gun->state,gun->age,gun->health,home.health);CHECK_N(fired);CHECK_N(tr3_save_checkpoint_test(80));CHECK_N(tr3_save_continuation_test(80,30,w,h));gun=(Tr3HomeItem *)tr3_home_item(&home,194);gun->health=0;tr3_home_step(&home,0);CHECK_N(gun->status==2);tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);fprintf(stderr,"PASS Compound laser alarm/damage/death, repeatable saved draw, security gun fire/destruction\n");return 1;
  }
  if(index==14 && scene==79){
   Tr3HomeItem *prisoner=(Tr3HomeItem *)tr3_home_item(&home,4),*guard=(Tr3HomeItem *)tr3_home_item(&home,165);CHECK_N(prisoner->object==62 && guard->object==60);guard->room=prisoner->room;guard->x=prisoner->x;guard->y=prisoner->y;guard->z=prisoner->z-128;guard->yaw=0;prisoner->yaw=-32768;prisoner->active=guard->active=1;prisoner->status=guard->status=1;home.x=prisoner->x+2048;home.z=prisoner->z;home.y=prisoner->y;home.room=prisoner->room;tr3_home_reset_camera(&home);
   int prisoner_hit=0,guard_hit=0;for(int t=0;t<1200;t++){tr3_home_test_input(0);tr3_title_draw(w,h);if(prisoner->health<20)prisoner_hit=1;if(guard->health<25)guard_hit=1;if(prisoner_hit && guard_hit)break;}fprintf(stderr,"Compound fight: prisoner hp=%d state=%d guard hp=%d state=%d\n",prisoner->health,prisoner->state,guard->health,guard->state);CHECK_N(prisoner_hit && guard_hit);CHECK_N(tr3_save_checkpoint_test(79));CHECK_N(tr3_save_continuation_test(79,60,w,h));
   CHECK_N(home_enter());Tr3HomeItem *armed=(Tr3HomeItem *)tr3_home_item(&home,17);armed->active=1;armed->status=1;armed->flags=0x3e00;home.x=armed->x;home.z=armed->z-1024;home.y=armed->y;home.room=armed->room;home.health=1000;tr3_home_reset_camera(&home);int shot=0;for(int t=0;t<600;t++){tr3_home_test_input(0);tr3_title_draw(w,h);if(home.health<1000){shot=1;break;}}fprintf(stderr,"Compound armed guard state=%d health=%d Lara=%d\n",armed->state,armed->health,home.health);CHECK_N(shot);CHECK_N(tr3_save_checkpoint_test(79));CHECK_N(tr3_save_continuation_test(79,60,w,h));fprintf(stderr,"PASS Compound armed guard fire and restored encounter\n");return 1;
  }
  if(index==14 && scene==78){
   Tr3Carry entry;tr3_home_carry(&home,&entry);CHECK_N(!entry.pistols && !entry.flares && !entry.large && entry.small==1);for(int j=0;j<7;j++)CHECK_N(!entry.owned[j] && !entry.ammo[j]);CHECK_N(tr3_save_checkpoint_test(78));
   const int pickups[]={223,221,240,212},inventory[]={187,185,192,210};
   for(int j=0;j<4;j++){
    if(j==3){Tr3HomeItem *carrier=(Tr3HomeItem *)tr3_home_item(&home,209);carrier->health=0;carrier->active=1;carrier->status=1;for(int t=0;t<300;t++)tr3_home_step(&home,0);}
    const Tr3HomeItem *p=tr3_home_item(&home,pickups[j]);home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;tr3_home_reset_camera(&home);
    for(int t=0;t<180 && !tr3_home_inventory_count(&home,inventory[j]);t++)tr3_home_step(&home,TR3_ACTION);CHECK_N(tr3_home_inventory_count(&home,inventory[j]));for(int t=0;t<120;t++)tr3_home_step(&home,0);
    int entries[32],found=0,n=home_inventory_list(j==3,entries);for(int k=0;k<n;k++)if(home_inventory_items[entries[k]].object==inventory[j])found=1;CHECK_N(found);
    if(j==0){CHECK_N(!tr3_home_inventory_count(&home,185));CHECK_N(tr3_home_inventory_select(&home,187));for(int t=0;t<80;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_home_gun_type(&home)==2 && home.hands_busy==4);int ammo=tr3_home_weapon_ammo(&home);for(int t=0;t<30;t++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}CHECK_N(tr3_home_weapon_ammo(&home)<ammo);tr3_home_test_input(32);for(int t=0;t<100;t++)tr3_home_test_input(0);CHECK_N(!home.hands_busy);}
   }
   CHECK_N(tr3_save_checkpoint_test(78));CHECK_N(tr3_save_continuation_test(78,30,w,h));fprintf(stderr,"PASS Compound confiscation, actual equipment/keycard recovery, inventory and independent Desert Eagle use\n");
   const Tr3HomeItem *panel=tr3_home_item(&home,211);home.yaw=panel->yaw;CHECK_N(home.yaw==0);home.x=panel->x;home.z=panel->z+362;home.y=panel->y;home.room=panel->room;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;CHECK_N(tr3_home_inventory_select(&home,210));tr3_home_step(&home,0);CHECK_N(home.hands_busy==1 && home.state==43);CHECK_N(tr3_save_checkpoint_test(78));CHECK_N(tr3_save_continuation_test(78,60,w,h));for(int t=0;t<200;t++)tr3_home_test_input(0);CHECK_N(tr3_home_item(&home,211)->object==218 && !tr3_home_inventory_count(&home,210));fprintf(stderr,"PASS Compound keycard panel and use-animation save continuation\n");
   home.room=94;home.x=57856;home.z=62976;home.y=tr3_home_floor(&home,home.x,home.y,home.z);home.health=1000;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
   for(int t=0;t<8 && !tr3_home_completed(&home);t++)tr3_home_step(&home,0);CHECK_N(tr3_home_completed(&home));home_finish();CHECK_N(home_phase==HOME_CINEMATIC);for(int t=0;t<120;t++){ending_tick(0);tr3_title_draw(w,h);}CHECK_N(glGetError()==GL_NO_ERROR);ending_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_STATISTICS);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(start_level==15);for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}CHECK_N(home_phase==HOME_PLAY);Tr3Carry next;tr3_home_carry(&home,&next);CHECK_N(next.pistols && next.owned[1] && next.owned[6]);fprintf(stderr,"PASS Compound authored exit, owned cinematic, statistics and Area 51 equipment carry\n");return 1;
  }
  if(index==13 && scene==77){
   const Tr3HomeItem *key=tr3_home_item(&home,61);CHECK_N(key->object==225);home.x=key->x;home.y=key->y;home.z=key->z;home.room=key->room;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;
   for(int t=0;t<180 && !tr3_home_inventory_count(&home,229);t++)tr3_home_step(&home,TR3_ACTION);CHECK_N(tr3_home_inventory_count(&home,229)==1);
   const Tr3HomeItem *det=tr3_home_item(&home,37);home.x=det->x;home.y=det->y;home.z=det->z;home.room=det->room;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;tr3_home_reset_camera(&home);
   CHECK_N(tr3_home_inventory_select(&home,229));tr3_home_step(&home,0);CHECK_N(home.state==1 && home.hands_busy==1 && !tr3_home_inventory_count(&home,229));
   CHECK_N(tr3_save_checkpoint_test(77));CHECK_N(tr3_save_continuation_test(77,60,w,h));
   for(int t=0;t<400;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(home.hands_busy==0 && home.state==2 && tr3_home_item(&home,37)->status==2);CHECK_N(tr3_save_checkpoint_test(77));fprintf(stderr,"PASS Nevada detonator key pickup, activation, animation, trigger and save continuation\n");
   const Tr3HomeItem *uzi=tr3_home_item(&home,44);CHECK_N(uzi->object==163);home.x=uzi->x;home.y=uzi->y;home.z=uzi->z;home.room=uzi->room;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;
   for(int t=0;t<180 && !tr3_home_inventory_count(&home,188);t++)tr3_home_step(&home,TR3_ACTION);CHECK_N(tr3_home_inventory_count(&home,188)==1);for(int t=0;t<120;t++)tr3_home_step(&home,0);
   int entries[32],found_uzi=0,inventory_count=home_inventory_list(0,entries);for(int j=0;j<inventory_count;j++)if(home_inventory_items[entries[j]].object==188)found_uzi=1;CHECK_N(found_uzi);
   CHECK_N(tr3_home_inventory_select(&home,188));for(int t=0;t<80;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_home_gun_type(&home)==3 && home.hands_busy==4);
   int ammo=tr3_home_weapon_ammo(&home);for(int t=0;t<60;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}CHECK_N(tr3_home_weapon_ammo(&home)<ammo && tr3_home_weapon_ammo(&home)>0);CHECK_N(tr3_save_checkpoint_test(77));CHECK_N(tr3_save_continuation_test(77,30,w,h));fprintf(stderr,"PASS Nevada Uzi pickup, dual fire, ammunition and rendered save continuation\n");
   CHECK_N(home_enter());Tr3HomeItem *guard=(Tr3HomeItem *)tr3_home_item(&home,59);CHECK_N(guard->object==65 && guard->health==15);guard->active=1;guard->status=1;home.x=guard->x;home.y=guard->y;home.z=guard->z-300;home.room=guard->room;home.yaw=0;tr3_home_reset_camera(&home);int damage=0;
   for(int t=0;t<800;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(home.health<1000){damage=1000-home.health;break;}}CHECK_N(damage==40 || damage==50);CHECK_N(tr3_save_checkpoint_test(77));CHECK_N(tr3_save_continuation_test(77,60,w,h));fprintf(stderr,"PASS Nevada baton guard activation, melee damage and save continuation\n");
   CHECK_N(home_enter());Tr3HomeItem *fence=(Tr3HomeItem *)tr3_home_item(&home,73);CHECK_N(fence->object==292 && fence->yaw==-32768);fence->active=1;fence->status=1;fence->flags|=0x3e00;home.x=fence->x-512;home.z=fence->z-512;home.y=fence->y-512;home.room=fence->room;home.health=1000;tr3_home_reset_camera(&home);CHECK_N(tr3_save_checkpoint_test(77));
   for(int run=0;run<2;run++){if(run)CHECK_N(save_load_slot(14));for(int t=0;t<4 && home.health>0;t++)tr3_home_step(&home,0);CHECK_N(home.health<=0 && tr3_home_electrocuted(&home));tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);}fprintf(stderr,"PASS Nevada fence electrocution and rendering from a restored approach\n");CHECK_N(home_enter());
   home.room=143;home.x=60928;home.z=80384;home.y=tr3_home_floor(&home,home.x,home.y,home.z);home.health=1000;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
   for(int t=0;t<8 && !tr3_home_completed(&home);t++)tr3_home_step(&home,0);CHECK_N(tr3_home_completed(&home));home_finish();CHECK_N(home_phase==HOME_CINEMATIC);for(int t=0;t<120;t++){ending_tick(0);tr3_title_draw(w,h);}CHECK_N(glGetError()==GL_NO_ERROR);ending_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_STATISTICS);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(start_level==14);for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}CHECK_N(home_phase==HOME_PLAY);Tr3Carry confiscated;tr3_home_carry(&home,&confiscated);CHECK_N(!confiscated.pistols && !confiscated.flares && !confiscated.large && confiscated.small==1);for(int j=0;j<7;j++)CHECK_N(!confiscated.owned[j] && !confiscated.ammo[j] && !confiscated.boxes[j]);fprintf(stderr,"PASS Nevada authored exit, ending cinematic, statistics and High Security Compound progression\n");return 1;
  }
  if(index==12 && scene==76){
   Tr3HomeItem *boss=(Tr3HomeItem *)tr3_home_item(&home,9);CHECK_N(boss && boss->object==57 && tr3_home_item(&home,12)->room==255);
   boss->active=1;boss->status=1;home.room=boss->room;home.x=boss->x;home.y=boss->y;home.z=boss->z-4096;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=0;tr3_home_reset_camera(&home);
   int base=tr3_u16(tr3_model(level,57)+16),fired=0;
   for(int mode=0;mode<3;mode++){
    int state=mode==0?4:mode==1?5:8,anim=base;while(anim<(int)level->animations.count && tr3_i16(level->animations.data+32*anim+6)!=state)anim++;CHECK_N(anim<(int)level->animations.count);
    if(state==5)anim=base+5;boss->animation=anim;boss->frame=tr3_i16(level->animations.data+32*anim+16)+(state==5?35:state==8?13:0);boss->state=state;boss->goal=1;boss->health=299;
    for(int t=0;t<12;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);for(unsigned j=level->items.count;j<tr3_home_item_count(&home);j++)if(tr3_home_item(&home,j)->object==371)fired=1;}
    CHECK_N(boss->health==300);if(mode==1)CHECK_N(startup_test_capture("work/tr3-city-volley.ppm",w,h));CHECK_N(tr3_save_checkpoint_test(76));CHECK_N(tr3_save_continuation_test(76,30,w,h));boss=(Tr3HomeItem *)tr3_home_item(&home,9);
   }
   CHECK_N(fired);fprintf(stderr,"PASS Sophia recharge/volleys, health restoration and rendered encounter saves\n");
   Tr3HomeItem *box=(Tr3HomeItem *)tr3_home_item(&home,33);box->active=1;box->status=1;
   for(int t=0;t<700;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);boss=(Tr3HomeItem *)tr3_home_item(&home,9);if(t==100){CHECK_N(tr3_save_checkpoint_test(76));CHECK_N(tr3_save_continuation_test(76,30,w,h));}boss=(Tr3HomeItem *)tr3_home_item(&home,9);if(t==350)CHECK_N(startup_test_capture("work/tr3-city-death.ppm",w,h));if(boss->status==2)break;}
   fprintf(stderr,"Sophia death status %d room %d state %d frame %d health %d flag %d explode %d rings %d last %d artefact %d\n",boss->status,boss->room,boss->state,boss->frame,boss->health,boss->item_flags[2],tr3_home_tony(&home)->explode,tr3_home_tony(&home)->rings,tr3_home_tony(&home)->ring[5].on,tr3_home_item(&home,12)->room);CHECK_N(boss->status==2 && !boss->active && tr3_home_item(&home,12)->room!=255);CHECK_N(tr3_save_checkpoint_test(76));
   const Tr3HomeItem *stone=tr3_home_item(&home,12);home.x=stone->x;home.y=stone->y;home.z=stone->z;home.room=stone->room;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;
   for(int t=0;t<180 && !tr3_home_completed(&home);t++){home.health=1000;tr3_home_step(&home,TR3_ACTION);}CHECK_N(tr3_home_completed(&home) && tr3_home_inventory_count(&home,242)==1);
   home_finish();CHECK_N(home_phase==HOME_STATISTICS && (ending_regions&128));tr3_title_draw(w,h);ending_tick(0);ending_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_GLOBE);tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
   fprintf(stderr,"PASS Sophia fuse-box defeat, artefact pickup, London statistics and world selection\n");return 1;
  }
  if(index==12 && scene==75){
   Tr3HomeItem *box=(Tr3HomeItem *)tr3_home_item(&home,33);CHECK_N(box && box->object==373);
   home.room=14;home.x=38400;home.y=-12160;home.z=54784;home.yaw=-32768;home.speed=home.fall=home.gravity=0;home.water=0;
   home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   /* Bullet LOS/activation is checked in tr3_city_objects_reference.py.
      This fixture starts immediately after that activation. */
   int base=box->animation;box->active=1;box->status=1;
   for(int t=0;t<6;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}
   CHECK_N(box->animation==base+1 && tr3_home_item(&home,9)->item_flags[2]==1);
   CHECK_N(glGetError()==GL_NO_ERROR && tr3_save_checkpoint_test(75));
   CHECK_N(tr3_save_continuation_test(75,60,w,h));
   fprintf(stderr,"PASS City electrical machinery rendering and save continuation; Sophia defeat animation active\n");return 1;
  }
  if(index==11 && scene==74){
   const int vehicles[]={108,117,199};
   for(int n=0;n<3;n++){
    CHECK_N(home_enter());Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,vehicles[n]);CHECK_N(p->object==19);p->flags=0x3e00;p->active=1;p->status=1;p->active_order=0x7fffffff;
    Tr3Carry gear;tr3_home_carry(&home,&gear);gear.ammo[3]=100;tr3_home_restore_carry(&home,&gear,11);
    home.x=p->x;home.y=p->y-128;home.z=p->z;home.room=p->room;home.yaw=p->yaw;home.pitch=home.roll=home.gravity=home.speed=home.fall=home.hands_busy=0;home.water=1;home.animation=108;home.frame=tr3_i16(level->animations.data+108*32+16);home.state=home.goal=13;home.health=1000;home.air=1800;tr3_home_reset_camera(&home);
    tr3_home_test_input(TR3_ACTION);Tr3CourseSnapshot course;CHECK_N(tr3_home_course(&home,&course) && course.vehicle==vehicles[n]);
    for(int t=0;t<180;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(home.state==5 && (p->open&1));
    for(int t=0;t<180;t++){tr3_home_test_input(TR3_JUMP|TR3_ACTION|TR3_LEFT);tr3_title_draw(w,h);}
    tr3_home_carry(&home,&gear);CHECK_N(gear.ammo[3]<=94);CHECK_N(tr3_dynamic_count>0);const Tr3UpvWakes *wake=tr3_home_upv_wakes(&home);CHECK_N(wake && wake->shade);
    CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,60,w,h));
    fprintf(stderr,"PASS UPV %d mount, drive, repeat fire, effects and rendered save continuation\n",vehicles[n]);
   }
   return glGetError()==GL_NO_ERROR;
  }
  if(index==11 && scene==73){
   /* Staged live encounter and rendered save continuation, not route coverage. */
   const int actors[]={26,110,155,186};
   for(int n=0;n<4;n++){
    CHECK_N(home_enter());Tr3HomeItem *actor=(Tr3HomeItem *)tr3_home_item(&home,actors[n]);CHECK_N(actor->object==26 && actor->health==20);
    actor->active=1;actor->active_order=0x7fffffff;actor->status=1;
    home.room=actor->room;home.x=actor->x+(int)lround(1200*sin(actor->yaw*PI/32768));home.y=actor->y;home.z=actor->z+(int)lround(1200*cos(actor->yaw*PI/32768));
    home.health=1000;home.air=1800;home.yaw=(int16_t)(actor->yaw+32768);home.water=1;home.gravity=home.speed=home.fall=0;home.animation=108;home.frame=tr3_i16(level->animations.data+108*32+16);home.state=home.goal=13;tr3_home_reset_camera(&home);
    int bolt=0,damage=0;for(int t=0;t<1200 && !(bolt && damage);t++){
     home.health=1000;home.air=1800;tr3_home_test_input(0);tr3_title_draw(w,h);
     for(int j=home_fx.active.head;j>=0;j=home_fx.active.next[j])if(home_fx.object[j]==306)bolt=1;
     if(home.health<1000)damage=1;
    }
    fprintf(stderr,"Lud diver %d bolt %d damage %d state %d\n",actors[n],bolt,damage,actor->state);CHECK_N(bolt && damage);
    CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,60,w,h));
   }
   fprintf(stderr,"PASS Lud divers in rendered gameplay and restored encounter continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==10 && scene==70){
   const int actors[]={22,77},health[]={16,20};
   for(int n=0;n<2;n++){
    CHECK_N(home_enter());Tr3HomeItem *actor=(Tr3HomeItem *)tr3_home_item(&home,actors[n]);CHECK_N(actor->health==health[n]);actor->active=1;actor->active_order=0x7fffffff;actor->status=1;actor->yaw=0;actor->hit=1;
    home.room=actor->room;home.x=actor->x;home.y=actor->y;home.z=actor->z+(n?400:600);home.health=1000;home.yaw=-32768;home.water=home.gravity=home.speed=home.fall=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
    int damage=0;for(int t=0;t<1800;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(home.health<1000)damage=1;}
    fprintf(stderr,"Aldwych actor %d damage %d state %d Lara %d %d %d room%d actor %d %d %d room%d\n",actors[n],damage,actor->state,home.x,home.y,home.z,home.room,actor->x,actor->y,actor->z,actor->room);CHECK_N(damage);CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,30,w,h));
   }
   CHECK_N(home_enter());Tr3HomeItem *train=(Tr3HomeItem *)tr3_home_item(&home,53);CHECK_N(train->object==110);train->flags=0x3e00;train->active=1;train->active_order=0x7fffffff;train->status=1;
   int x=train->x,z=train->z;for(int t=0;t<4;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(train->x!=x || train->z!=z);CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,12,w,h));
   fprintf(stderr,"PASS Aldwych dog, club enemy and train with rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==10 && scene==72){
   CHECK_N(home_enter());Tr3HomeItem *actor=(Tr3HomeItem *)tr3_home_item(&home,77);
   /* Explicit dormant-branch fixture, never applied to normal level data. */
   actor->age=1;actor->active=1;actor->active_order=0x7fffffff;actor->status=1;actor->yaw=0;actor->hit=1;
   home.room=actor->room;home.x=actor->x;home.y=actor->y;home.z=actor->z+400;home.yaw=-32768;home.water=home.gravity=home.speed=home.fall=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   int attached=0;for(int t=0;t<1800 && !home.burning;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);for(int j=0;j<192;j++)if(home_sparks[j].on && home_sparks[j].fx==77 && (home_sparks[j].flags&0x1080)==0x1080)attached=1;}
   CHECK_N(attached && home.burning);int burn_fx=0;for(int i=home_fx.active.head;i>=0;i=home_fx.active.next[i])if(home_bubbles[i].object==329 && home_bubbles[i].shade<0)burn_fx=1;CHECK_N(burn_fx);
   CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,30,w,h));
   fprintf(stderr,"PASS dormant club flame attachment, live ignition FX and rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==10 && scene==71){
   CHECK_N(!strcmp(campaign_levels[10].ending_file,"cuts\\cut5.TR2") && campaign_levels[10].ending_music==63 && campaign_levels[10].ending_angle==16384);
   Tr3Carry equipment;tr3_home_carry(&home,&equipment);equipment.small=4;tr3_home_restore_carry(&home,&equipment,10);tr3_home_set_regions(&home,96);
   home_finish();CHECK_N(home_phase==HOME_CINEMATIC);
   for(int t=0;t<20000 && home_phase==HOME_CINEMATIC;t++){tr3_title_tick(0);tr3_title_draw(w,h);}
   CHECK_N(home_phase==HOME_STATISTICS && start_level==10);tr3_title_draw(w,h);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);
   for(int t=0;t<400 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && start_level==11 && tr3_home_regions(&home)==96);Tr3Carry carried;tr3_home_carry(&home,&carried);CHECK_N(!memcmp(&equipment,&carried,sizeof carried));CHECK_N(tr3_save_checkpoint_test(scene));
   fprintf(stderr,"PASS complete CUT5 cinematic, Aldwych statistics, Lud's Gate entry and saved carry\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==9 && scene==69){
   CHECK_N(!strcmp(campaign_levels[9].ending_file,"cuts\\cut2.TR2") && campaign_levels[9].ending_music==67 && campaign_levels[9].ending_angle==49152);
   Tr3Carry equipment;tr3_home_carry(&home,&equipment);CHECK_N(equipment.pistols);equipment.owned[3]=1;equipment.ammo[3]=17;equipment.small=4;tr3_home_restore_carry(&home,&equipment,9);tr3_home_set_regions(&home,96);
   home.room=178;home.x=57856;home.y=-20736;home.z=55808;home.water=home.gravity=home.fall=home.speed=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;
   for(int t=0;t<4 && home_phase==HOME_PLAY;t++)tr3_home_test_input(0);
   CHECK_N(home_phase==HOME_CINEMATIC);
   for(int t=0;t<20000 && home_phase==HOME_CINEMATIC;t++){tr3_title_tick(0);tr3_title_draw(w,h);}
   CHECK_N(home_phase==HOME_STATISTICS && start_level==9);tr3_title_draw(w,h);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);
   for(int t=0;t<400 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && start_level==10 && tr3_home_regions(&home)==96);
   Tr3Carry carried;tr3_home_carry(&home,&carried);CHECK_N(!memcmp(&equipment,&carried,sizeof carried));CHECK_N(tr3_save_checkpoint_test(scene));
   fprintf(stderr,"PASS Thames authored exit, complete CUT2 cinematic, statistics, Aldwych entry, inventory/region carry and reload\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==9 && scene==68){
   const int actors[]={30,24,2,85},health[]={4,8,45,28};
   for(int n=0;n<4;n++){
    CHECK_N(home_enter());Tr3HomeItem *actor=(Tr3HomeItem *)tr3_home_item(&home,actors[n]);CHECK_N(actor->health==health[n]);actor->active=1;actor->active_order=0x7fffffff;actor->status=1;actor->yaw=0;
    home.room=actor->room;home.x=actor->x;home.y=actor->y;home.z=actor->z+(n>=2?500:100);home.health=1000;home.yaw=-32768;home.water=home.gravity=home.speed=home.fall=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
    int damage=0;for(int t=0;t<360;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(home.health<1000)damage=1;}
    fprintf(stderr,"Thames actor %d damage %d state %d\n",actors[n],damage,actor->state);CHECK_N(damage);CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,30,w,h));
   }
   CHECK_N(home_enter());Tr3HomeItem *robot=(Tr3HomeItem *)tr3_home_item(&home,65);robot->active=1;robot->active_order=0x7fffffff;robot->status=1;
   home.room=robot->room;home.x=robot->x+1800;home.y=robot->y;home.z=robot->z;home.health=1000;tr3_home_reset_camera(&home);
   int rx=robot->x,rz=robot->z;for(int t=0;t<160;t++){home.health=1000;home.burning=0;tr3_home_test_input(0);tr3_title_draw(w,h);}
   CHECK_N(robot->x!=rx || robot->z!=rz);CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,30,w,h));
   fprintf(stderr,"PASS rendered Thames rat, crow, gunman, guard and cleaner encounters and saved continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==8 && scene==65){
   const Tr3HomeItem *p=tr3_home_item(&home,11);CHECK_N(p->object==162);home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;
   home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   for(int t=0;t<240;t++){home.health=1000;tr3_home_test_input(t<20?TR3_ACTION:0);tr3_title_draw(w,h);}CHECK_N(tr3_home_inventory_count(&home,187)==1);CHECK_N(tr3_home_inventory_select(&home,187));
   for(int t=0;t<180;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}int pose[9];CHECK_N(tr3_home_gun_type(&home)==2 && tr3_home_gun_pose(&home,0,pose)==4);CHECK_N(tr3_save_checkpoint_test(scene));
   int before=tr3_home_weapon_ammo(&home);for(int t=0;t<40;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}CHECK_N(tr3_home_weapon_ammo(&home)<before);CHECK_N(tr3_save_continuation_test(scene,30,w,h));
   fprintf(stderr,"PASS Desert Eagle authored pickup, draw, live fire, effects and saved continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==8 && (scene==66 || scene==67)){
   home.room=28;home.x=52736;home.y=-5376;home.z=57856;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_test_input(0);
   Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,60);CHECK_N(p->active && p->health==200);home.room=29;home.x=p->x-1400;home.y=p->y;home.z=p->z;tr3_home_reset_camera(&home);int attacks=0,summoned=0;
   for(int t=0;t<2400;t++){home.health=1000;home.burning=0;tr3_home_test_input(0);tr3_title_draw(w,h);const Tr3Puna *b=tr3_home_puna_state(&home);attacks|=1<<p->state;if(scene==67 && b->charge>70 && b->beam_count>8){fprintf(stderr,"PASS rendered Puna attack capture\n");return glGetError()==GL_NO_ERROR;}if(b->lizard){summoned=1;break;}}
   fprintf(stderr,"Puna states %x summon %d\n",attacks,summoned);CHECK_N((attacks&6)==6 && summoned);home.health=1000;home.burning=0;CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,40,w,h));
   p=(Tr3HomeItem *)tr3_home_item(&home,60);
   Tr3HomeItem *lizard=(Tr3HomeItem *)tr3_home_item(&home,61);lizard->health=0;for(int t=0;t<200 && tr3_home_puna_state(&home)->lizard;t++){home.health=1000;home.burning=0;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(!tr3_home_puna_state(&home)->lizard);
   Tr3Carry guns;tr3_home_carry(&home,&guns);guns.owned[1]=1;guns.ammo[1]=5000;tr3_home_restore_carry(&home,&guns,8);CHECK_N(tr3_home_inventory_select(&home,187));home.yaw=16384;
   for(int t=0;t<12000 && p->health>0;t++){const Tr3HomeItem *place=tr3_home_puna_state(&home)->lizard?tr3_home_item(&home,61):p;home.x=place->x-1400;home.y=place->y;home.z=place->z;home.room=place->room;home.health=1000;home.burning=home.fall=home.gravity=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;const Tr3HomeItem *aim=tr3_home_puna_state(&home)->lizard?tr3_home_item(&home,61):p;home.yaw=tr3_angle(aim->z-home.z,aim->x-home.x);tr3_home_test_input(t%64?TR3_ACTION:0);tr3_title_draw(w,h);}
   fprintf(stderr,"Puna health after live Desert Eagle fire %d\n",p->health);CHECK_N(p->health<=0);
   home.x=p->x-1400;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=16384;tr3_home_reset_camera(&home);for(int t=0;t<800 && p->status!=2;t++){home.health=1000;home.burning=0;tr3_home_test_input(0);tr3_title_draw(w,h);}fprintf(stderr,"death status %d room %d dagger %d\n",p->status,p->room,tr3_home_item(&home,62)->room);CHECK_N(p->status==2 && tr3_home_item(&home,62)->room==29);
   const Tr3HomeItem *dagger=tr3_home_item(&home,62);home.x=dagger->x;home.y=dagger->y;home.z=dagger->z;home.room=dagger->room;home.yaw=home.pitch=home.roll=home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;home.health=1000;home.burning=0;
   for(int t=0;t<240 && home_phase==HOME_PLAY;t++){tr3_home_test_input(t<20?TR3_ACTION:0);tr3_title_tick(0);tr3_title_draw(w,h);}
   CHECK_N(home_phase==HOME_STATISTICS && (ending_regions&64) && !startup_movie);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_GLOBE);
   fprintf(stderr,"PASS Puna real activation, attacks, summoned lizard, checkpoint continuation, death and Ora Dagger drop\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==8 && scene==64){
   const int platforms[]={43,48,49,50,51,52,53,54,55,56,57};
   for(unsigned n=0;n<sizeof platforms/sizeof *platforms;n++){
    CHECK_N(home_enter());home.room=15;home.x=39424;home.z=51712;home.y=-17920;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_test_input(0);CHECK_N(tr3_home_flipped(&home));
    Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,platforms[n]);int top=p->y-512;
    home.x=p->x;home.y=top;home.z=p->z;home.room=p->room;home.yaw=home.pitch=home.roll=home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.health=1000;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
    CHECK_N(tr3_home_floor(&home,home.x,home.y,home.z)==top);
    for(int t=0;t<180 && p->state<2;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(p->state>=2);
    home.health=1000;CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,20,w,h));
   }
   fprintf(stderr,"PASS all eleven Temple of Puna collapsing platforms: top support, natural trigger activation, collapse and rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==8 && scene==63){
   Tr3Carry equipment;tr3_home_carry(&home,&equipment);equipment.small=3;equipment.owned[5]=1;equipment.ammo[5]=7;tr3_home_restore_carry(&home,&equipment,8);tr3_home_set_regions(&home,32);
   CHECK_N(tr3_save_checkpoint_test(scene));home_finish();CHECK_N(home_phase==HOME_STATISTICS && start_level==8 && ending_regions==96 && !startup_movie);
   tr3_title_draw(w,h);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_GLOBE && globe_unavailable[1]==1 && globe_unavailable[0]==1);
   for(int t=0;t<300 && !globe_aligned;t++){tr3_title_tick(0);tr3_title_draw(w,h);}CHECK_N(globe_aligned && globe_row==2);
   tr3_title_tick(TOMB_RING_SELECT);for(int t=0;t<600 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && start_level==13 && tr3_home_regions(&home)==96);Tr3Carry carried;tr3_home_carry(&home,&carried);CHECK_N(!memcmp(&equipment,&carried,sizeof carried));
   CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Temple of Puna statistics, no FMV, South Pacific completion, world selection, inventory/region carry and save reload\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==5 && scene==47){
   CHECK_N(!strcmp(campaign_levels[1].ending_file,"cuts\\cut6.TR2") && !strcmp(campaign_levels[2].ending_file,"cuts\\cut9.TR2") && !strcmp(campaign_levels[5].ending_file,"cuts\\cut1.TR2"));
   Tr3Carry equipment;tr3_home_carry(&home,&equipment);equipment.owned[3]=1;equipment.ammo[3]=13;equipment.small=3;tr3_home_restore_carry(&home,&equipment,5);tr3_home_set_regions(&home,32);
   home_finish();CHECK_N(home_phase==HOME_CINEMATIC && cinematic_frame==1);
   for(int frame=0;frame<20000 && home_phase==HOME_CINEMATIC;frame++){tr3_title_tick(0);tr3_title_draw(w,h);}
   CHECK_N(home_phase==HOME_STATISTICS && start_level==5);tr3_title_draw(w,h);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);
   for(int frame=0;frame<400 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;frame++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && start_level==6 && tr3_home_regions(&home)==32 && tr3_home_music(&home,1)==33);
   Tr3Carry carried;tr3_home_carry(&home,&carried);CHECK_N(!memcmp(&equipment,&carried,sizeof carried));CHECK_N(tr3_save_checkpoint_test(scene));
   fprintf(stderr,"PASS Coastal authored CUT1 ending, complete cinematic, statistics, Crash Site entry, inventory/region carry and save reload\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==5 && scene==48){
   int pickup=-1;for(unsigned i=0;i<level->items.count;i++)if(tr3_home_item(&home,i)->object==164)pickup=(int)i;CHECK_N(pickup>=0);
   const Tr3HomeItem *p=tr3_home_item(&home,pickup);home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=0;home.pitch=-4550;home.water=1;
   home.animation=108;home.frame=tr3_i16(level->animations.data+32*108+16);home.state=home.goal=13;tr3_home_reset_camera(&home);
   for(int t=0;t<300 && !tr3_home_inventory_count(&home,189);t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}
   CHECK_N(tr3_home_inventory_count(&home,189)==1 && tr3_home_item(&home,pickup)->status==3);
   for(int t=0;t<120;t++)tr3_home_test_input(0);CHECK_N(tr3_home_inventory_select(&home,189));
   for(int t=0;t<180;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}int pose[9];CHECK_N(tr3_home_gun_type(&home)==8 && tr3_home_gun_pose(&home,0,pose)==4);
   Tr3Carry equipment;tr3_home_carry(&home,&equipment);equipment.ammo[3]=9;tr3_home_restore_carry(&home,&equipment,5);
   for(int t=0;t<300;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}
   CHECK_N(tr3_home_weapon_ammo(&home)<5);CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_save_continuation_test(scene,30,w,h));
   fprintf(stderr,"PASS Coastal real underwater harpoon pickup, draw, sustained fire/reload, rendered effects and save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==5 && scene==49){
   const int enemies[]={28,177,39};
   for(int n=0;n<3;n++){
    CHECK_N(home_enter());int id=enemies[n];Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,id);p->active=1;p->status=1;
    /* Independent encounter fixture: activate one authored placement. */
    home.room=p->room;home.x=p->x+(int)(sin(p->yaw*3.141592653589793/32768)*700);home.z=p->z+(int)(cos(p->yaw*3.141592653589793/32768)*700);home.y=p->y;home.yaw=(int16_t)(p->yaw+32768);
    home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=0;home.water=n==2?1:0;home.animation=n==2?108:103;home.frame=tr3_i16(level->animations.data+32*home.animation+16);home.state=home.goal=n==2?13:2;
    if(n!=2)home.y=tr3_home_floor(&home,home.x,home.y,home.z);tr3_home_reset_camera(&home);
    for(int t=0;t<900 && home.health==1000;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}
    CHECK_N(home.health<1000);CHECK_N(tr3_save_continuation_test(scene+n,20,w,h));
    p=(Tr3HomeItem *)tr3_home_item(&home,id);home.health=1000;
    if(n==2){Tr3Carry equipment;tr3_home_carry(&home,&equipment);equipment.owned[3]=1;equipment.ammo[3]=100;tr3_home_restore_carry(&home,&equipment,5);CHECK_N(tr3_home_inventory_select(&home,189));}
    else tr3_home_test_input(32);
    for(int t=0;t<180;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}
    for(int t=0;t<2000 && p->health>0;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}
    CHECK_N(p->health<=0);for(int t=0;t<180;t++)tr3_home_test_input(0);CHECK_N(tr3_save_checkpoint_test(scene+n));
    fprintf(stderr,"PASS Coastal enemy %d rendered attack, save continuation, weapon targeting and death\n",id);
   }
   return glGetError()==GL_NO_ERROR;
  }
  if(index==6 && scene==53){
   CHECK_N(!strcmp(campaign_levels[6].ending_file,"cuts\\cut4.TR2") && campaign_levels[6].ending_music==65 && campaign_levels[6].ending_angle==16384);
   Tr3Carry equipment;tr3_home_carry(&home,&equipment);equipment.owned[6]=1;equipment.ammo[6]=17;equipment.small=4;tr3_home_restore_carry(&home,&equipment,6);tr3_home_set_regions(&home,32);
   home_finish();CHECK_N(home_phase==HOME_CINEMATIC);
   for(int t=0;t<20000 && home_phase==HOME_CINEMATIC;t++){tr3_title_tick(0);tr3_title_draw(w,h);}
   CHECK_N(home_phase==HOME_STATISTICS && start_level==6);tr3_title_draw(w,h);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);
   for(int t=0;t<400 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && start_level==7 && tr3_home_regions(&home)==32 && tr3_home_music(&home,1)==36);
   Tr3Carry carried;tr3_home_carry(&home,&carried);CHECK_N(!memcmp(&equipment,&carried,sizeof carried));CHECK_N(tr3_save_checkpoint_test(64));
   fprintf(stderr,"PASS Crash CUT4 complete cinematic, statistics, Madubu entry, inventory/region carry and save reload\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==7 && scene==57){
   Tr3Carry before;tr3_home_carry(&home,&before);tr3_home_set_regions(&home,32);
   const Tr3HomeItem *sw=tr3_home_item(&home,96);home.room=sw->room;home.x=sw->x+(int)lround(sin(sw->yaw*PI/32768)*108);home.y=sw->y;home.z=sw->z+(int)lround(cos(sw->yaw*PI/32768)*108);home.yaw=sw->yaw;home.water=1;home.animation=108;home.frame=tr3_i16(level->animations.data+108*32+16);home.state=home.goal=13;home.speed=home.fall=home.gravity=home.pitch=home.roll=0;
   for(int t=0;t<80 && home.state!=40;t++)tr3_home_test_input(TR3_ACTION);CHECK_N(home.state==40);
   for(int t=0;t<400;t++)tr3_home_test_input(0);CHECK_N(tr3_home_item(&home,95)->open);
   home.x=59904;home.z=72192;home.room=96;home.y=13056;
   for(int t=0;t<8 && home_phase==HOME_PLAY;t++)tr3_home_test_input(0);
   if(home_phase!=HOME_STATISTICS)fprintf(stderr,"Madubu exit phase %d room %d xyz %d %d %d complete %d\n",home_phase,home.room,home.x,home.y,home.z,tr3_home_completed(&home));
   CHECK_N(home_phase==HOME_STATISTICS && start_level==7);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);
   for(int t=0;t<400 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && start_level==8 && tr3_home_regions(&home)==32);Tr3Carry after;tr3_home_carry(&home,&after);CHECK_N(!memcmp(&before,&after,sizeof before));CHECK_N(tr3_save_checkpoint_test(68));
   fprintf(stderr,"PASS Madubu authored exit trigger, statistics, Temple of Puna loading and inventory carry\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==7 && scene==58){
   const Tr3HomeItem *p=tr3_home_item(&home,118);CHECK_N(p->object==166);home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;
   home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   for(int t=0;t<240;t++){tr3_home_test_input(t<20?TR3_ACTION:0);tr3_title_draw(w,h);}CHECK_N(tr3_home_inventory_count(&home,191)==1);CHECK_N(tr3_home_inventory_select(&home,191));
   for(int t=0;t<180;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}int pose[9];CHECK_N(tr3_home_gun_type(&home)==6 && tr3_home_gun_pose(&home,0,pose)==4);CHECK_N(tr3_save_checkpoint_test(69));
   int fired=0;for(int t=0;t<120;t++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);for(unsigned i=level->items.count;i<tr3_home_item_count(&home);i++){const Tr3HomeItem *q=tr3_home_item(&home,i);if(q->object==309 && q->active){CHECK_N(!q->item_flags[0]);fired=1;}}}
   CHECK_N(fired);CHECK_N(tr3_save_continuation_test(69,60,w,h));fprintf(stderr,"PASS Madubu rocket pickup, draw, ordinary projectile, effects and saved continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==7 && scene==59){
   const int ids[]={33,44,45,96,113,133};
   for(int n=0;n<6;n++){
    CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,ids[n]);int old=p->state,wet=p->object==130,distance=wet?108:362;
    home.x=p->x+(int)lround(sin(p->yaw*PI/32768)*distance);home.y=p->y;home.z=p->z+(int)lround(cos(p->yaw*PI/32768)*distance);home.room=p->room;home.yaw=p->yaw;home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=0;home.water=wet;
    home.animation=wet?108:103;home.frame=tr3_i16(level->animations.data+32*home.animation+16);home.state=home.goal=wet?13:2;tr3_home_reset_camera(&home);
    for(int t=0;t<400;t++){home.health=1000;tr3_home_test_input(t<10?TR3_ACTION:0);if(!(t%20))tr3_title_draw(w,h);}
    fprintf(stderr,"Madubu switch %d state %d -> %d Lara %d hands %d\n",ids[n],old,p->state,home.state,home.hands_busy);CHECK_N(p->state!=old && !home.hands_busy);
    if(ids[n]==33)CHECK_N(tr3_home_item(&home,34)->open);
    if(ids[n]==96)CHECK_N(tr3_home_item(&home,95)->open);
    if(ids[n]==133)CHECK_N(tr3_home_item(&home,132)->open);
    CHECK_N(tr3_save_checkpoint_test(71+n));
   }
   fprintf(stderr,"PASS all six Madubu buttons/levers, underwater switches, linked doors and saved interactions\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==7 && scene==61){
   Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,65);p->active=p->status=1;
   home.room=p->room;home.x=p->x+(int)lround(sin(p->yaw*PI/32768)*1300);home.z=p->z+(int)lround(cos(p->yaw*PI/32768)*1300);home.y=p->y;home.yaw=(int16_t)(p->yaw+32768);home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   home.x=85504;home.y=-18432;home.z=37100;home.yaw=0;tr3_home_reset_camera(&home);
   int gas=0;for(int t=0;t<1200 && !gas;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);Tr3EffectSlots *fx=tr3_home_effect_slots(&home);for(int j=fx->active.head;j>=0;j=fx->active.next[j])if(fx->object[j]==307)gas=1;}
   if(!gas)fprintf(stderr,"Gas fixture: lizard state %d goal %d active %d xyz %d %d %d room %d, Lara state %d xyz %d %d %d room %d poison %d\n",p->state,p->goal,p->active,p->x,p->y,p->z,p->room,home.state,home.x,home.y,home.z,home.room,home.poison);
   CHECK_N(gas);CHECK_N(tr3_save_continuation_test(77,100,w,h));CHECK_N(tr3_save_checkpoint_test(77));fprintf(stderr,"PASS Madubu live lizard gas attack, particle rendering, FX lifetime and saved continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==7 && scene==60){
   Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,47);p->active=p->status=1;
   tr3_home_test_input(0);tr3_home_test_input(0);const Tr3Bat *b=tr3_home_bats(&home);CHECK_N(b && (b[0].flags&1));CHECK_N(tr3_save_continuation_test(70,60,w,h));tr3_title_draw(w,h);
   fprintf(stderr,"PASS Madubu bat emitter, rendered wings and deterministic saved swarm continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==7 && (scene==56 || scene==62)){
   Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,31);
   home.x=p->x;home.y=p->y;home.z=p->z-256;home.room=p->room;home.yaw=0;home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;
   home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   home.water=2;home.animation=114;home.frame=tr3_i16(level->animations.data+32*114+16);home.state=home.goal=33;home.y=tr3_home_water_height(&home)+1;
   tr3_home_test_input(TR3_ACTION);tr3_home_test_input(TR3_ACTION);Tr3CourseSnapshot c;tr3_home_course(&home,&c);CHECK_N(c.vehicle==31);
   for(int t=0;t<600 && home.state!=1;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(home.state==1 && tr3_home_kayak_paddle(&home));
   CHECK_N(tr3_save_checkpoint_test(67));
   if(scene==62){for(int t=0;t<900;t++){tr3_home_test_input(TR3_ROLL|TR3_RIGHT);tr3_title_draw(w,h);tr3_home_course(&home,&c);if(c.vehicle<0)break;}CHECK_N(c.vehicle<0 && !home.hands_busy);fprintf(stderr,"PASS Madubu kayak original roll/right dismount through complete animation\n");return glGetError()==GL_NO_ERROR;}
   for(int t=0;t<100;t++){tr3_home_test_input(TR3_FORWARD);tr3_title_draw(w,h);}p=(Tr3HomeItem *)tr3_home_item(&home,31);CHECK_N(p->speed!=0);
   CHECK_N(tr3_save_continuation_test(67,120,w,h));CHECK_N(tr3_save_checkpoint_test(67));
   fprintf(stderr,"PASS Madubu kayak mount, paddle mesh, forward strokes and rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==6 && scene==55){
   Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,110);p->active=p->status=1;
   /* Shot activation is exercised by the native pistol fixture. Here retain
      the authored fall and render its water entry across a resource reload. */
   home.x=65024;home.y=1792;home.z=25088;home.room=61;home.water=1;home.air=1800;home.health=1000;home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=0;
   home.animation=108;home.frame=tr3_i16(level->animations.data+32*108+16);home.state=home.goal=13;tr3_home_reset_camera(&home);
   CHECK_N(tr3_save_checkpoint_test(66));CHECK_N(tr3_save_continuation_test(66,240,w,h));p=(Tr3HomeItem *)tr3_home_item(&home,110);
   CHECK_N(p->room==61 && p->item_flags[1]);CHECK_N(tr3_save_checkpoint_test(66));
   fprintf(stderr,"PASS Crash carcass fall, water splash, feeding latch and rendered save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==6 && scene==54){
   Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,2);p->status=0;
   home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=p->yaw;home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;
   home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   tr3_home_test_input(TR3_ACTION);Tr3CourseSnapshot course;tr3_home_course(&home,&course);CHECK_N(course.vehicle==2);
   for(int t=0;t<200 && home.state!=2;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(home.state==2);
   for(int t=0;t<20;t++){tr3_home_test_input(TR3_LEFT|TR3_FORWARD);tr3_title_draw(w,h);}
   tr3_home_test_input(TR3_ACTION);tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);int rocket=-1;for(unsigned i=level->items.count;i<tr3_home_item_count(&home);i++)if(tr3_home_item(&home,i)->object==309 && tr3_home_item(&home,i)->active)rocket=(int)i;
   CHECK_N(rocket>=0);CHECK_N(tr3_save_continuation_test(65,60,w,h));
   for(int t=0;t<300;t++){tr3_home_test_input(TR3_ROLL);tr3_title_draw(w,h);tr3_home_course(&home,&course);if(course.vehicle<0)break;}
   CHECK_N(course.vehicle==-1 && !home.hands_busy);CHECK_N(tr3_save_checkpoint_test(65));
   fprintf(stderr,"PASS Crash mounted gun: mount, aim, rocket, rendered save continuation and dismount\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==6 && scene==52){
   Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,74);p->active=p->status=1;
   home.room=p->room;home.x=p->x;home.z=p->z+2000;home.y=p->y;home.yaw=-32768;
   home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   CHECK_N(tr3_save_checkpoint_test(63));p=(Tr3HomeItem *)tr3_home_item(&home,74);
   for(int t=0;t<1200 && home.health>0;t++){p->hit=1;tr3_home_test_input(0);tr3_title_draw(w,h);}
   CHECK_N(home.health<0 && home.goal==6 && p->state==8);
   for(int t=0;t<120;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}
   CHECK_N(home.health<0);fprintf(stderr,"PASS Crash Site T. rex rendered fatal attack, extra animation and camera\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==6 && scene==51){
   Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,3);p->active=p->status=1;
   home.room=p->room;home.x=p->x+(int)(sin(p->yaw*3.141592653589793/32768)*1800);home.z=p->z+(int)(cos(p->yaw*3.141592653589793/32768)*1800);home.y=p->y;home.yaw=(int16_t)(p->yaw+32768);
   home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
   tr3_home_test_input(32);for(int t=0;t<90;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}
   for(int t=0;t<600 && p->health==30;t++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}
   CHECK_N(p->health>0 && p->health<30);tr3_home_test_input(32);home.health=1000;
   for(int t=0;t<1200 && home.health==1000;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}
   CHECK_N(home.health<1000);CHECK_N(tr3_save_continuation_test(62,80,w,h));
   p=(Tr3HomeItem *)tr3_home_item(&home,3);p->health=0;home.health=1000;
   for(int t=0;t<200;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(p->status==2);CHECK_N(tr3_save_checkpoint_test(62));
   fprintf(stderr,"PASS Crash Site soldier rendered retaliation, gun effects, death and save continuation\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==6 && scene==50){
   const int enemies[]={45,0};
   for(int n=0;n<2;n++){
    CHECK_N(home_enter());int id=enemies[n];Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,id);p->active=p->status=1;
    int distance=n?650:220;home.room=p->room;home.x=p->x+(int)(sin(p->yaw*3.141592653589793/32768)*distance);home.z=p->z+(int)(cos(p->yaw*3.141592653589793/32768)*distance);home.y=p->y;home.yaw=(int16_t)(p->yaw+32768);
    home.pitch=home.roll=home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
    /* The compy fixture supplies repeated hit stimuli to exercise pack anger. */
    for(int t=0;t<1800 && home.health==1000;t++){if(!n)p->hit=1;tr3_home_test_input(0);tr3_title_draw(w,h);}
    CHECK_N(home.health<1000);CHECK_N(tr3_save_continuation_test(60+n,40,w,h));
    p=(Tr3HomeItem *)tr3_home_item(&home,id);home.health=1000;p->health=0;
    for(int t=0;t<200;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}
    CHECK_N(p->status==2);CHECK_N(tr3_save_checkpoint_test(60+n));
    fprintf(stderr,"PASS Crash Site creature %d rendered attack, death and save continuation\n",id);
   }
   return glGetError()==GL_NO_ERROR;
  }
  if(index==4 && scene>=44 && scene<=46){
   Tr3Carry equipment;tr3_home_carry(&home,&equipment);equipment.owned[6]=1;equipment.ammo[6]=17;equipment.small=3;equipment.flares=11;tr3_home_restore_carry(&home,&equipment,4);
   home_finish();CHECK_N(home_phase==HOME_END_MOVIE && startup_stage==START_SAIL && startup_movie);
   tr3_title_draw(w,h);startup_movie_advance(startup_info.frames/2);tr3_title_draw(w,h);
   if(scene==44)CHECK_N(startup_test_capture("work/tr3-india-sailing.ppm",w,h));
   if(scene==45)tr3_title_tick(2);else startup_movie_advance(startup_info.frames);
   CHECK_N(home_phase==HOME_STATISTICS && start_level==4 && !startup_movie);tr3_title_draw(w,h);
   tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_GLOBE && globe_row==1 && ending_regions==32);
   for(int i=0;i<160;i++){tr3_title_tick(0);tr3_title_draw(w,h);}CHECK_N(globe_aligned);
   for(int j=44;j<scene;j++){tr3_title_tick(TOMB_RING_RIGHT);for(int i=0;i<160;i++){tr3_title_tick(0);tr3_title_draw(w,h);}}
   int destination=scene==44?5:scene==45?13:9;CHECK_N(globe_levels[globe_row]==destination);
   char capture[80];snprintf(capture,sizeof capture,"work/tr3-india-globe-%d.ppm",scene);CHECK_N(startup_test_capture(capture,w,h));
   tr3_title_tick(TOMB_RING_SELECT);
   for(int i=0;i<400 && home_phase!=HOME_PLAY && home_phase!=HOME_FAILED;i++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && start_level==destination && tr3_home_regions(&home)==32);
   CHECK_N(tr3_home_music(&home,1)==(destination==5?32:destination==13?33:73));
   Tr3Carry carried;tr3_home_carry(&home,&carried);CHECK_N(!memcmp(&equipment,&carried,sizeof carried));CHECK_N(tr3_save_checkpoint_test(scene));CHECK_N(tr3_home_regions(&home)==32);
   fprintf(stderr,"PASS India movie/statistics/globe to %s, inventory carry and completed-region save/load\n",campaign_levels[start_level].name);return glGetError()==GL_NO_ERROR;
  }
  if(index==4 && scene==43){
   Tr3Carry equipment;tr3_home_carry(&home,&equipment);equipment.owned[6]=1;equipment.ammo[6]=8;tr3_home_restore_carry(&home,&equipment,4);
   CHECK_N(tr3_home_inventory_select(&home,192));for(int i=0;i<180;i++){tr3_home_test_input(0);tr3_title_draw(w,h);}
   int pose[9];CHECK_N(tr3_home_gun_type(&home)==7 && tr3_home_gun_pose(&home,0,pose)==4 && pose[7]);
   int projectile=-1;for(int i=0;i<180 && projectile<0;i++){
    tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);
    for(unsigned j=level->items.count;j<tr3_home_item_count(&home);j++)if(tr3_home_item(&home,j)->object==311 && tr3_home_item(&home,j)->active)projectile=(int)j;
   }
   CHECK_N(projectile>=0 && tr3_home_weapon_ammo(&home)==7);CHECK_N(tr3_save_checkpoint_test(scene));
   CHECK_N(tr3_save_continuation_test(scene,260,w,h));CHECK_N(!tr3_home_item(&home,(unsigned)projectile)->active);
   CHECK_N(tr3_home_inventory_select(&home,185));for(int i=0;i<180;i++){tr3_home_test_input(0);tr3_title_draw(w,h);}
   CHECK_N(tr3_home_gun_type(&home)==1 && tr3_home_gun_pose(&home,0,pose)==4);
   fprintf(stderr,"PASS grenade draw, fire, ammo, projectile/fuse, save continuation and pistol switch\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==4 && scene==40){
   CHECK_N(tr3_home_item(&home,27)->room==255);CHECK_N(tr3_save_checkpoint_test(scene));
   int pickups=0;for(unsigned i=0;i<level->items.count;i++){
    const Tr3HomeItem *p=tr3_home_item(&home,i);if(!((p->object>=167 && p->object<=178) && p->object!=168))continue;
    int object=p->object;home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;home.health=1000;tr3_home_reset_camera(&home);
    for(int tick=0;tick<180;tick++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}CHECK_N(tr3_home_item(&home,i)->status==3);pickups++;CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Kaliya pickup %u object %d and save/load\n",i,object);
   }
   for(unsigned i=0;i<level->items.count;i++){const Tr3HomeItem *p=tr3_home_item(&home,i);if(p->object!=180)continue;home.x=p->x;home.y=p->y;home.z=p->z;home.room=p->room;home.health=400;home.poison=100;home.speed=home.fall=home.gravity=home.water=0;tr3_home_test_input(0);tr3_home_test_input(0);CHECK_N(tr3_home_item(&home,i)->status==3 && home.health==900 && home.poison==0);CHECK_N(tr3_save_checkpoint_test(scene));}
   CHECK_N(pickups==9 && tr3_home_inventory_count(&home,192)==1);fprintf(stderr,"PASS all nine Kaliya ordinary pickups, grenade-launcher ownership, and snapshots\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==4 && (scene==39 || scene==41 || scene==42)){
   Tr3HomeItem *boss=(Tr3HomeItem *)tr3_home_item(&home,25);CHECK_N(boss && boss->object==73 && tr3_home_item(&home,27)->room==255);
   boss->active=1;home.room=boss->room;home.x=boss->x+2048;home.y=boss->y;home.z=boss->z;home.yaw=-16384;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=0;tr3_home_reset_camera(&home);
   unsigned states=0,fire=0;for(int tick=0;tick<800;tick++){
    home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);boss=(Tr3HomeItem *)tr3_home_item(&home,25);states|=1u<<boss->state;
    for(int i=0;i<TR3_EFFECT_COUNT;i++)if(home_fx.active.linked[i] && home_fx.object[i]==283)fire|=1u<<home_bubbles[i].counter;
    if(scene==41 && tick==400)return glGetError()==GL_NO_ERROR;
    if(tick==70 || tick==240){home.health=1000;CHECK_N(tr3_save_checkpoint_test(scene));if(tick==240)CHECK_N(tr3_save_continuation_test(scene,120,w,h));}
   }
   fprintf(stderr,"Tony states %x fire types %x stage %d health %d\n",states,fire,boss->item_flags[3],boss->health);CHECK_N((states&0x3e)==0x3e && (fire&7)==7);
   if(scene==42){tr3_home_test_input(32);tr3_home_test_input(32);for(int t=0;t<100;t++)tr3_home_test_input(0);
    for(int t=0;t<3000 && boss->health>0;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);boss=(Tr3HomeItem *)tr3_home_item(&home,25);}CHECK_N(boss->health<=0);fprintf(stderr,"PASS Tony defeated by live pistol targeting and damage\n");
   }else boss->health=0;for(int tick=0;tick<900;tick++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(tick==125){home.health=1000;CHECK_N(tr3_save_checkpoint_test(scene));}boss=(Tr3HomeItem *)tr3_home_item(&home,25);if(boss->status==2)break;}
   fprintf(stderr,"Tony death status %d state %d frame %d explode %d rings %d last %d life %d drop room %d\n",boss->status,boss->state,boss->frame,tr3_home_tony(&home)->explode,tr3_home_tony(&home)->rings,tr3_home_tony(&home)->ring[5].on,tr3_home_tony(&home)->ring[5].life,tr3_home_item(&home,27)->room);
   CHECK_N(boss->status==2 && !boss->active && tr3_home_item(&home,27)->room!=255);home.health=1000;CHECK_N(tr3_save_checkpoint_test(scene));
   const Tr3HomeItem *stone=tr3_home_item(&home,27);home.x=stone->x;home.y=stone->y;home.z=stone->z;home.room=stone->room;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.water=home.hands_busy=0;
   for(int tick=0;tick<180 && !tr3_home_completed(&home);tick++){home.health=1000;tr3_home_step(&home,TR3_ACTION);}CHECK_N(tr3_home_completed(&home) && tr3_home_inventory_count(&home,240)==1 && !save_write_slot(14));
   fprintf(stderr,"PASS Tony activation, all living states, fireball types, death/drop and mid-encounter/death/post-death save restoration\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==3 && (scene==37 || scene==38)){
   for(int attempt=0;attempt<(scene==37?2:1);attempt++){
    CHECK_N(home_enter());Tr3HomeItem *bike=(Tr3HomeItem *)tr3_home_item(&home,4);
    home.room=bike->room;home.x=bike->x;home.y=bike->y;home.z=bike->z-350;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.hands_busy=home.water=0;
    for(int t=0;t<4;t++)tr3_home_test_input(TR3_ACTION);
    Tr3CourseSnapshot course;tr3_home_course(&home,&course);CHECK_N(course.vehicle==4);
    for(int t=0;t<160;t++)tr3_home_test_input(0);
    if(scene==38){
     int found=0;for(unsigned room=0;room<level->room_count && !found;room++)if(level->rooms[room].flags&1){
      const Tr3Room *rm=level->rooms+room;
      for(int x=1;x<rm->nx-1 && !found;x++)for(int z=1;z<rm->nz-1 && !found;z++){
       Tr3Home probe=home;probe.room=room;probe.x=rm->x+x*1024+512;probe.z=rm->z+z*1024+512;probe.y=rm->top+256;
       int floor=tr3_home_floor(&probe,probe.x,probe.y,probe.z),water=tr3_home_water_height(&probe);
       if(floor>probe.y+512 && water!=-32512){bike->x=probe.x;bike->y=probe.y;bike->z=probe.z;bike->room=room;bike->floor=floor;found=1;}
      }
     }CHECK_N(found);
    }else{bike->y=bike->floor-(attempt?2048:512);bike->fall=attempt?250:50;}
    home.x=bike->x;home.y=bike->y;home.z=bike->z;home.room=bike->room;
    int base=tr3_u16(tr3_model(level,11)+16);home.animation=base+25;home.frame=tr3_i16(level->animations.data+32*home.animation+16);home.state=home.goal=8;tr3_home_reset_camera(&home);
    if(scene==37 && attempt){tr3_home_test_input(0);CHECK_N(tr3_save_checkpoint_test(scene));}bike=(Tr3HomeItem *)tr3_home_item(&home,4);
    int destroyed=0;
    for(int t=0;t<180;t++){
     tr3_home_test_input(0);tr3_title_draw(w,h);tr3_home_course(&home,&course);
     if(course.vehicle<0){destroyed=1;break;}
     if(bike->y==bike->floor)break;
    }
    if(scene==37 && !attempt){CHECK_N(!destroyed && home.health>0);continue;}
    CHECK_N(destroyed && home.health<=0 && bike->status==2 && bike->room==255);
    int parts=0,sparks=0,bubbles=0;for(int i=0;i<TR3_EFFECT_COUNT;i++)if(home_fx.active.linked[i]){parts+=home_fx.object[i]==303;bubbles+=home_fx.object[i]==297;}
    for(int i=0;i<192;i++)sparks+=home_sparks[i].on!=0;
    CHECK_N(parts>0 && sparks>0 && !save_write_slot(14));
    if(scene==37)CHECK_N(tr3_home_lara_mesh_mask(&home)!=~0u);else CHECK_N(bubbles>0);
    fprintf(stderr,"PASS River quad %s: removal, death, %d debris, %d sparks, %d bubbles, dead-save rejection\n",scene==37?"safe/fatal falls and airborne snapshot":"underwater destruction",parts,sparks,bubbles);
    for(int t=0;t<8;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(glGetError()==GL_NO_ERROR);
   }return 1;
  }
  if(index==3 && scene==36){
   const Tr3HomeItem *bike=tr3_home_item(&home,4);CHECK_N(bike && bike->object==16);
   home.room=bike->room;home.x=bike->x;home.y=bike->y;home.z=bike->z-350;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=home.hands_busy=0;home.water=0;tr3_home_reset_camera(&home);
   for(int t=0;t<4;t++)tr3_home_test_input(TR3_ACTION);
   Tr3CourseSnapshot course;tr3_home_course(&home,&course);CHECK_N(course.vehicle==4);CHECK_N(tr3_save_checkpoint_test(scene));
   for(int t=0;t<160;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_save_checkpoint_test(scene));
   for(int t=0;t<30;t++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}CHECK_N(tr3_save_checkpoint_test(scene));
   fprintf(stderr,"PASS River quad mounting, idle/driving snapshots and rendering\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==3 && scene==35){
   CHECK_N(tr3_home_inventory_count(&home,185)==1);CHECK_N(tr3_save_checkpoint_test(scene));
   home_finish();CHECK_N(home_phase==HOME_STATISTICS && start_level==3);
   tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(start_level==4 && carry_pending);
   for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && tr3_home_inventory_count(&home,185)==1);
   fprintf(stderr,"PASS River Ganges snapshot, direct statistics, Caves of Kaliya load and carried pistols\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==3 && scene==34){
   int birds[7],count=0;for(unsigned i=0;i<tr3_home_item_count(&home);i++)if(tr3_home_item(&home,i)->object==29 && count<7)birds[count++]=(int)i;CHECK_N(count==7);
   for(int b=0;b<count;b++){
    CHECK_N(home_enter());Tr3HomeItem *bird=(Tr3HomeItem *)tr3_home_item(&home,birds[b]);bird->active=1;
    home.room=bird->room;home.x=bird->x;home.y=bird->y;home.z=bird->z-768;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;home.water=0;tr3_home_reset_camera(&home);
    int flew=0;for(int t=0;t<300;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(bird->state==1 || bird->state==3 || bird->state==6)flew=1;}
    CHECK_N(flew);home.health=1000;CHECK_N(tr3_save_checkpoint_test(scene));bird=(Tr3HomeItem *)tr3_home_item(&home,birds[b]);bird->health=0;
    for(int t=0;t<600 && bird->status!=2;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}
    if(bird->status!=2)fprintf(stderr,"bird %d death state %d goal %d y %d floor %d room %d fall %d gravity %d active %d status %d\n",birds[b],bird->state,bird->goal,bird->y,bird->floor,bird->room,bird->fall,bird->gravity,bird->active,bird->status);if(bird->status!=2)fprintf(stderr,"anim %d frame %d phase %d\n",bird->animation,bird->frame,home_phase);CHECK_N(bird->status==2 && !bird->active);fprintf(stderr,"PASS River vulture %d flying encounter, snapshot and death\n",birds[b]);
   }return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==33){
   const int objects[]={91,107,111,116,333,305};
   for(unsigned k=0;k<sizeof objects/sizeof *objects;k++){
    CHECK_N(home_enter());unsigned n=0;for(;n<tr3_home_item_count(&home);n++)if(tr3_home_item(&home,n)->object==objects[k])break;CHECK_N(n<tr3_home_item_count(&home));
    Tr3HomeItem *p=(Tr3HomeItem *)tr3_home_item(&home,n);p->active=1;p->flags=0x3e00;
    home.room=p->room;home.x=p->x;home.z=p->z-1024;home.y=tr3_home_floor(&home,home.x,p->y,home.z);home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;home.water=0;tr3_home_reset_camera(&home);
    for(int t=0;t<180;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);if(t==70){home.health=1000;CHECK_N(tr3_save_checkpoint_test(scene));}}
    if(objects[k]==91)CHECK_N(tr3_home_item_count(&home)>level->items.count);
    CHECK_N(glGetError()==GL_NO_ERROR);fprintf(stderr,"PASS Temple object %d live controller/render and mid-cycle save/load\n",objects[k]);
   }return 1;
  }
  if(index==2 && scene==32){
   Tr3HomeItem *enemy=(Tr3HomeItem *)tr3_home_item(&home,47);CHECK_N(enemy && enemy->object==70);enemy->active=1;
   home.room=enemy->room;home.x=enemy->x;home.y=enemy->y;home.z=enemy->z-1100;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;home.water=0;tr3_home_reset_camera(&home);
   int killed=0;for(int t=0;t<1600 && !killed;t++){home.health=1;tr3_home_test_input(0);tr3_title_draw(w,h);killed=home.health<0 && enemy->state==6;}
   CHECK_N(killed);int anim=home.animation;CHECK_N(!save_write_slot(14));for(int t=0;t<240;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}
   CHECK_N(home.health<0 && home.animation>=anim && home.camera_control[0]==30940 && home.camera_control[1]==-4550);
   fprintf(stderr,"PASS Temple Shiva lethal contact, extra Lara animation, kill camera and dead-state save rejection\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==30){
   Tr3HomeItem *enemy=(Tr3HomeItem *)tr3_home_item(&home,47);CHECK_N(enemy && enemy->object==70);enemy->active=1;
   home.room=enemy->room;home.x=enemy->x;home.y=enemy->y;home.z=enemy->z-2400;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;home.water=0;tr3_home_reset_camera(&home);
   for(int t=0;t<300;t++){home.health=1000;tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(enemy->state!=4);
   CHECK_N(tr3_save_checkpoint_test(scene));enemy=(Tr3HomeItem *)tr3_home_item(&home,47);
   tr3_home_test_input(32);for(int t=0;t<80;t++)tr3_home_test_input(0);
   for(int t=0;t<5000 && enemy->status!=2;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}
   fprintf(stderr,"Shiva health %d status %d state %d Lara %d gun %d\n",enemy->health,enemy->status,enemy->state,home.health,tr3_home_gun_type(&home));
   CHECK_N(enemy->health<=0 && enemy->status==2);for(int t=0;t<80;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}CHECK_N(tr3_save_checkpoint_test(scene));
   fprintf(stderr,"PASS Temple Shiva awakening/render, live pistol encounter, death/render and save restoration\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==31){
   tr3_home_inventory_select(&home,185);home_finish();CHECK_N(home_phase==HOME_CINEMATIC);
   for(int t=0;t<20000 && home_phase==HOME_CINEMATIC;t++){tr3_title_tick(0);tr3_title_draw(w,h);}
   CHECK_N(home_phase==HOME_STATISTICS && start_level==2);tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(start_level==3 && carry_pending);
   for(int t=0;t<180 && home_phase!=HOME_PLAY;t++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
   CHECK_N(home_phase==HOME_PLAY && tr3_home_inventory_count(&home,185)==1);fprintf(stderr,"PASS Temple CUT2 playback, statistics and River Ganges loading with carried pistols\n");return glGetError()==GL_NO_ERROR;
  }
  if(index==2 && scene==28){
   Tr3HomeItem *snake=(Tr3HomeItem *)tr3_home_item(&home,11);CHECK_N(snake && snake->object==69 && snake->health==-16384);
   snake->active=1;home.room=snake->room;home.x=snake->x;home.y=snake->y;home.z=snake->z-700;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;home.speed=home.fall=home.gravity=0;
   tr3_home_reset_camera(&home);for(int t=0;t<100;t++)tr3_home_test_input(0);CHECK_N(snake->health==8);
   CHECK_N(tr3_save_checkpoint_test(scene));snake=(Tr3HomeItem *)tr3_home_item(&home,11);
   tr3_home_test_input(32);for(int t=0;t<80;t++)tr3_home_test_input(0);
   for(int t=0;t<1000 && snake->status!=2;t++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}
   CHECK_N(snake->health<=0 && snake->status==2 && !snake->active && glGetError()==GL_NO_ERROR);
   fprintf(stderr,"PASS Temple cobra awakening, save/load mid-encounter, pistol targeting/hits, death and rendering\n");return 1;
  }
  if(index==2 && scene==29){
   const Tr3HomeItem *sw=tr3_home_item(&home,83);CHECK_N(sw && sw->object==130);
   home.room=sw->room;home.x=sw->x;home.y=sw->y;home.z=sw->z+108;home.yaw=sw->yaw;home.water=1;home.animation=108;home.frame=tr3_i16(level->animations.data+108*32+16);home.state=home.goal=13;home.speed=home.fall=home.gravity=home.pitch=home.roll=0;
   tr3_home_reset_camera(&home);tr3_home_test_input(TR3_ACTION);CHECK_N(home.state==40 && home.hands_busy);
   CHECK_N(tr3_save_checkpoint_test(scene));sw=tr3_home_item(&home,83);
   for(int t=0;t<400;t++){tr3_home_test_input(0);tr3_title_draw(w,h);}
   fprintf(stderr,"switch finish: Lara %d hands %d switch %d anim %d frame %d health %d\n",home.state,home.hands_busy,sw->state,home.animation,home.frame,home.health);
   CHECK_N(home.state==13 && !home.hands_busy && sw->state==0 && glGetError()==GL_NO_ERROR);
   fprintf(stderr,"PASS Temple underwater switch interaction, save/load during use, completed toggle and free hands\n");return 1;
  }
  if(index==1){
   if(scene==25 || scene==27){
    snprintf(save_test_directory,sizeof save_test_directory,"work/tr3-save-menu-test");
    home.room=21;home.x=28160;home.z=35328;home.y=tr3_home_floor(&home,home.x,home.y,home.z);
    for(int t=0;t<8;t++)tr3_home_test_input(0);CHECK_N(tr3_home_item(&home,17)->active);
    home.health=777;home.poison=13;int x=home.x,y=home.y,z=home.z;
    tr3_controls_key(VK_F5,0,1);CHECK_N(save_screen==1);tr3_controls_key(VK_F5,0,0);
    for(int t=0;t<30;t++)tr3_home_test_input(TR3_FORWARD);CHECK_N(home.x==x && home.y==y && home.z==z);
    for(int t=0;t<30;t++)tr3_title_tick(32);CHECK_N(save_cursor==15 && save_first==6);
    tr3_title_draw(w,h);if(scene==27)return glGetError()==GL_NO_ERROR;save_cursor=save_first=0;tr3_title_tick(TOMB_RING_SELECT);CHECK_N(!save_screen && !save_error);
    home.x+=2048;home.health=-1;for(int t=0;t<122;t++)tr3_home_test_input(0);tr3_title_tick(TOMB_RING_BACK);for(int t=0;t<4;t++)tr3_home_test_input(0);CHECK_N(home_phase==HOME_PASSPORT && passport_page==0);
    for(int t=0;t<32;t++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(save_screen==2);tr3_title_tick(TOMB_RING_SELECT);
    CHECK_N(!save_screen && home_phase==HOME_PLAY && home.health==777 && home.poison==13 && home.x==x && home.y==y && home.z==z);
    CHECK_N(tr3_home_item(&home,17)->active);CHECK_N(save_write_slot(1));tr3_title_draw(w,h);
    tr3_controls_key(VK_F6,0,1);CHECK_N(save_screen==2);tr3_controls_key(VK_F6,0,0);tr3_title_tick(TOMB_RING_BACK);CHECK_N(!save_screen && home_phase==HOME_PLAY);
    fprintf(stderr,"PASS TR3 F5 save, slot scrolling/pause, death passport load, active enemy restoration and F6 cancellation\n");return glGetError()==GL_NO_ERROR;
   }

   CHECK_N(tr3_home_inventory_count(&home,185)==1 && tr3_home_inventory_count(&home,203)==2);
   CHECK_N(tr3_home_inventory_count(&home,201)==1 && tr3_home_inventory_count(&home,202)==1);
   int entries[32],count=home_inventory_list(0,entries),small=0,large=0;
   for(int j=0;j<count;j++){small|=home_inventory_items[entries[j]].object==201;large|=home_inventory_items[entries[j]].object==202;}
   CHECK_N(small && large);
   if(scene==24){
    const int traps[][4]={{14,17,25088,52736},{43,144,79360,66048},{44,62,83456,67072},{45,80,82432,67072},{70,19,95744,67072}};
    for(unsigned n=0;n<sizeof traps/sizeof *traps;n++){
     CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,traps[n][0]);int ox=p->x,oy=p->y,oz=p->z;
     home.room=traps[n][1];home.x=traps[n][2];home.z=traps[n][3];home.y=tr3_home_floor(&home,home.x,level->rooms[home.room].top+256,home.z);home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
     int active=0,moved=0;for(int tick=0;tick<1200;tick++){tr3_home_test_input(0);active|=p->active;moved|=p->x!=ox || p->y!=oy || p->z!=oz;if(!(tick%60))tr3_title_draw(w,h);if(moved && p->status==2)break;}
     fprintf(stderr,"Jungle boulder %d activated %d moved %d status %d\n",traps[n][0],active,moved,p->status);CHECK_N(active && moved && p->status==2);
    }
    fprintf(stderr,"PASS five floor-triggered Jungle boulders through activation, movement and stopping (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==23){
    const int sites[][4]={{21,27136,32256,5},{29,25088,58880,0},{72,89600,54784,2},{99,82432,64000,4},{141,15872,56832,1},{143,94720,70144,3}};
    unsigned seen=0;for(unsigned n=0;n<sizeof sites/sizeof *sites;n++){
     home.room=sites[n][0];home.x=sites[n][1];home.z=sites[n][2];home.y=tr3_home_floor(&home,home.x,level->rooms[home.room].top+256,home.z);home.speed=home.fall=home.gravity=0;home.water=0;home.pitch=home.roll=0;home.hands_busy=0;
     home.animation=n?103:222;home.frame=tr3_i16(level->animations.data+32*home.animation+16);home.state=home.goal=n?2:71;
     tr3_home_test_input(0);tr3_home_test_input(0);Tr3Statistics stats;tr3_home_statistics(&home,&stats);seen|=1u<<sites[n][3];CHECK_N(stats.secrets==seen);
     tr3_home_test_input(0);tr3_home_test_input(0);tr3_home_statistics(&home,&stats);CHECK_N(stats.secrets==seen && home.switch_track!=122);
    }
    CHECK_N(seen==63);tr3_title_draw(w,h);CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS all six Jungle secret triggers and repeat suppression (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==22){
    int passed=0;for(int q=0;q<4 && !passed;q++){
     CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,91);int ox=p->x,oz=p->z;double a=q*PI/2;
     home.x=p->x-(int)lround(sin(a)*612);home.y=p->y;home.z=p->z-(int)lround(cos(a)*612);home.room=p->room;home.yaw=(int16_t)(q*16384);home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
     for(int tick=0;tick<80;tick++)tr3_home_test_input(TR3_ACTION);
     for(int tick=0;tick<240;tick++)tr3_home_test_input(TR3_ACTION|TR3_BACK);
     for(int tick=0;tick<240;tick++)tr3_home_test_input(0);
     if(p->x==ox && p->z==oz)continue;
     CHECK_N(abs(p->x-ox)+abs(p->z-oz)==1024 && !p->active && !home.hands_busy);
     CHECK_N(tr3_save_checkpoint_test(scene));p=tr3_home_item(&home,91);
     for(int tick=0;tick<80;tick++)tr3_home_test_input(TR3_ACTION);
     for(int tick=0;tick<240;tick++){tr3_home_test_input(TR3_ACTION|TR3_FORWARD);if(!(tick%40))tr3_title_draw(w,h);}
     for(int tick=0;tick<240;tick++)tr3_home_test_input(0);
     CHECK_N(p->x==ox && p->z==oz && !p->active && !home.hands_busy);passed=1;
    }
    CHECK_N(passed);CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle movable block: pull one square, settle, push back and release hands\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==21){
    const int indices[]={129,138};for(int n=0;n<2;n++){
     CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,indices[n]);double a=p->yaw*PI/32768;int ox=p->x,oz=p->z;
     home.x=p->x+(int)lround(sin(a)*371);home.y=p->y;home.z=p->z+(int)lround(cos(a)*371);home.room=p->room;home.yaw=p->yaw;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
     int riding=0;for(int tick=0;tick<1400;tick++){tr3_home_test_input(TR3_ACTION);riding|=home.state==70;if(!(tick%60))tr3_title_draw(w,h);if(riding && !p->active && home.state==2)break;}
     fprintf(stderr,"Jungle zipline %d riding %d displacement %d %d Lara state %d health %d\n",indices[n],riding,p->x-ox,p->z-oz,home.state,home.health);
     CHECK_N(riding && abs(p->x-ox)+abs(p->z-oz)>1024 && !p->active && home.health>0 && home.state==2);
    }
    CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS both Jungle ziplines: mount, traversal, automatic release and landing (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==20){
    const Tr3HomeItem *key=tr3_home_item(&home,115),*hole=tr3_home_item(&home,74);CHECK_N(key->object==227 && hole->object==235);
    home.room=key->room;home.x=key->x;home.y=key->y;home.z=key->z;home.yaw=0;home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
    for(int tick=0;tick<220;tick++)tr3_home_test_input(tick<8?TR3_ACTION:0);CHECK_N(tr3_home_inventory_count(&home,231)==1 && key->status>=2);
    home.room=hole->room;home.x=hole->x-362;home.y=hole->y;home.z=hole->z;home.yaw=hole->yaw;tr3_home_reset_camera(&home);
    tr3_home_test_input(TR3_ACTION);tr3_home_test_input(TR3_ACTION);CHECK_N(home_phase==HOME_KEYS);
    for(int tick=0;tick<32;tick++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_PLAY);
    for(int tick=0;tick<480;tick++){tr3_home_test_input(0);if(!(tick%30))tr3_title_draw(w,h);}
    CHECK_N(!tr3_home_inventory_count(&home,231) && !home.hands_busy && tr3_home_item(&home,73)->open);
    CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle Indra Key pickup, key-ring selection, use animation and exit-door trigger (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==16){
    play_audio=1;play_wad(34);music_loop=1;
    CHECK_N(music && !strcmp(SDL_GetCurrentAudioDriver(),"dummy"));int ambient_bytes=music_size;
    home.room=5;home.x=46592;home.z=59904;home.y=tr3_home_floor(&home,home.x,27000,home.z);home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;
    tr3_home_test_input(0);tr3_home_test_input(0);CHECK_N(home.switch_track==55 && music && !music_loop && music_size!=ambient_bytes);
    SDL_PauseAudioStreamDevice(music);SDL_ClearAudioStream(music);music_tick();CHECK_N(music_loop && music_size==ambient_bytes && SDL_GetAudioStreamQueued(music)>0);
    tr3_title_draw(w,h);fprintf(stderr,"PASS Jungle authored cue 55 decoded/queued and ambient 34 resumed through SDL audio backend\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==17){
    const int switches[]={1,32,37,71,75,84,87,100,105,110,127};
    for(unsigned n=0;n<sizeof switches/sizeof *switches;n++){
     CHECK_N(home_enter());const Tr3HomeItem *p=tr3_home_item(&home,switches[n]);int before=p->state;
     double angle=p->yaw*PI/32768;home.x=p->x+(int)lround(sin(angle)*362);home.y=p->y;home.z=p->z+(int)lround(cos(angle)*362);home.room=p->room;home.yaw=p->yaw;
     home.animation=103;home.frame=tr3_i16(level->animations.data+32*103+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
     for(int tick=0;tick<240;tick++){tr3_home_test_input(tick<8?TR3_ACTION:0);if(!(tick%40))tr3_title_draw(w,h);}
     fprintf(stderr,"Jungle lever %d: %d -> %d Lara state %d room %d hands %d\n",switches[n],before,p->state,home.state,home.room,home.hands_busy);
     CHECK_N(p->state!=before && !home.hands_busy && home.state==2);
     if(switches[n]==32 || switches[n]==127){int item=switches[n]==32?40:126;const Tr3HomeItem *trap=tr3_home_item(&home,item);const uint8_t *raw=level->items.data+24*item;CHECK_N(trap->x!=tr3_i32(raw+4) || trap->y!=tr3_i32(raw+8) || trap->z!=tr3_i32(raw+12));}
    }
    fprintf(stderr,"PASS all eleven authored Jungle levers through action/animation/trigger updates (independent approach fixtures)\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==13 || scene==14 || scene==15){
    home_finish();CHECK_N(home_phase==HOME_CINEMATIC && level->cinematic_frames.count==2720);
    if(scene==14){for(int tick=0;tick<1200;tick++)tr3_title_tick(0);tr3_title_draw(w,h);return glGetError()==GL_NO_ERROR;}
    for(int tick=0;tick<5500 && home_phase==HOME_CINEMATIC;tick++){tr3_title_tick(0);if(!(tick%120))tr3_title_draw(w,h);}
    CHECK_N(home_phase==HOME_STATISTICS && start_level==1);tr3_title_draw(w,h);
    if(scene==15)return glGetError()==GL_NO_ERROR;
    tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_STATISTICS);
    tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_N(home_phase==HOME_LOAD_FADE_IN && start_level==2);
    for(int tick=0;tick<180 && home_phase!=HOME_PLAY;tick++){tr3_title_tick(0);tr3_title_draw(w,h);tr3_title_presented(1);}
    CHECK_N(home_phase==HOME_PLAY && tr3_home_inventory_count(&home,185)==1 && tr3_home_inventory_count(&home,203)==2 && tr3_home_inventory_count(&home,201)==1);
    fprintf(stderr,"PASS Jungle CUT1 full playback, statistics input release, Temple Ruins loading and inventory carry-over\n");return glGetError()==GL_NO_ERROR;
   }
   if(scene==11 || scene==12 || scene==18){
    const Tr3HomeItem *pickup=tr3_home_item(&home,19);CHECK_N(pickup && pickup->object==161);
    home.x=pickup->x;home.y=pickup->y;home.z=pickup->z;home.room=pickup->room;home.yaw=16384;home.speed=home.fall=home.gravity=0;home.water=0;
    home.animation=222;home.frame=tr3_i16(level->animations.data+222*32+16);home.state=home.goal=71;tr3_home_reset_camera(&home);
    for(int tick=0;tick<180;tick++)tr3_home_test_input(TR3_ACTION|TR3_CROUCH);
    if(!tr3_home_inventory_count(&home,186))fprintf(stderr,"Shotgun pickup state %d anim %d frame %d xyz %d %d %d room %d hands %d pickup %d\n",home.state,home.animation,home.frame,home.x,home.y,home.z,home.room,home.hands_busy,pickup->status);
    CHECK_N(tr3_home_inventory_count(&home,186)==1);
    CHECK_N(tr3_home_inventory_select(&home,186));
    for(int tick=0;tick<8;tick++)tr3_home_test_input(TR3_CROUCH);
    int crouch_pose[9];CHECK_N(!tr3_home_gun_pose(&home,0,crouch_pose));
    home.room=20;home.x=30208;home.y=5375;home.z=39424;home.yaw=0;home.keep_crouched=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;tr3_home_reset_camera(&home);
    for(int tick=0;tick<180;tick++){tr3_home_test_input(0);tr3_title_draw(w,h);}
    int pose[9];CHECK_N(tr3_home_gun_type(&home)==4 && tr3_home_gun_pose(&home,1,pose)==4 && pose[7]);
    if(scene==18){
     const Tr3HomeItem *monkey=tr3_home_item(&home,17);home.room=21;home.x=28160;home.z=35328;home.y=tr3_home_floor(&home,home.x,home.y,home.z);tr3_home_test_input(0);tr3_home_test_input(0);CHECK_N(monkey->active);
     home.room=20;home.x=30208;home.y=5375;home.z=39424;home.yaw=0;tr3_home_reset_camera(&home);
     Tr3Statistics before,after;tr3_home_statistics(&home,&before);int ammo=tr3_home_weapon_ammo(&home);
     for(int tick=0;tick<600 && monkey->health>0 && tr3_home_weapon_ammo(&home)>0;tick++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}
     tr3_home_statistics(&home,&after);int spent=ammo-tr3_home_weapon_ammo(&home);
     CHECK_N(monkey->health<=0 && spent>0 && spent%6==0 && after.shots-before.shots==(unsigned)spent && after.hits>before.hits && after.kills==before.kills+1);
     for(int tick=0;tick<200;tick++)tr3_home_test_input(0);CHECK_N(monkey->status==2);
     CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle shotgun targeting, six-pellet ammo use, damage, kill statistics and corpse deactivation\n");return glGetError()==GL_NO_ERROR;
    }
    if(scene==12){for(int tick=0;tick<16;tick++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}return glGetError()==GL_NO_ERROR;}
    int shell_seen=0;
    for(int tick=0;tick<140;tick++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);const Tr3GunShell *shells;const uint8_t *alive;int n=tr3_home_gun_shells(&home,&shells,&alive);for(int j=0;j<n;j++)if(alive[j] && shells[j].object==367)shell_seen=1;}
    CHECK_N(shell_seen && glGetError()==GL_NO_ERROR);
    CHECK_N(tr3_home_inventory_select(&home,185));
    for(int tick=0;tick<220;tick++)tr3_home_test_input(0);
    CHECK_N(tr3_home_gun_type(&home)==1 && tr3_home_gun_pose(&home,0,pose)==4);
    int back[12];CHECK_N(tr3_home_back_gun(&home,back));tr3_title_draw(w,h);
    fprintf(stderr,"PASS Jungle shotgun real pickup, selection, draw/fire/shell rendering, holster and pistol switch\n");return 1;
   }
   if(scene==9 || scene==10){
    int fish=scene==10,index=fish?133:34;const Tr3HomeItem *enemy=tr3_home_item(&home,index);
    CHECK_N(enemy && !enemy->active);home.room=fish?146:5;home.x=fish?34304:46592;home.z=fish?58880:59904;home.y=tr3_home_floor(&home,home.x,home.y,home.z);
    for(int i=0;i<4;i++)tr3_home_test_input(0);CHECK_N(enemy->active);
    home.room=enemy->room;home.x=enemy->x;home.y=enemy->y;home.z=enemy->z-(fish?0:1400);home.yaw=0;home.speed=home.fall=home.gravity=0;
    home.animation=fish?108:103;home.frame=tr3_i16(level->animations.data+home.animation*32+16);home.state=home.goal=fish?13:2;home.water=fish?1:0;home.pitch=home.roll=0;tr3_home_reset_camera(&home);
    for(int frame=0;frame<900 && home.health==1000;frame++){tr3_home_test_input(0);tr3_title_draw(w,h);}
    CHECK_N(home.health<1000 && glGetError()==GL_NO_ERROR);
    if(fish){Tr3FishTriangle triangles[24];CHECK_N(tr3_home_fish(&home,index,triangles)==24);fprintf(stderr,"PASS Jungle piranha real trigger, shoal rendering, pursuit and live contact damage (%d health)\n",home.health);return 1;}
    home.health=1000;tr3_home_test_input(32);for(int frame=0;frame<80;frame++)tr3_home_test_input(0);
    for(int frame=0;frame<1500 && enemy->status!=2;frame++){home.health=1000;tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);}
    CHECK_N(enemy->health<=0 && enemy->status==2 && glGetError()==GL_NO_ERROR);
    CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle tiger real trigger, attack/contact damage, pistol hits, death and rendering\n");return 1;
   }
   if(scene==6 || scene==7 || scene==8){
    const Tr3HomeItem *monkey=tr3_home_item(&home,17);CHECK_N(monkey && monkey->object==71 && !monkey->active);
    home.room=21;home.x=28160;home.z=35328;home.y=tr3_home_floor(&home,home.x,home.y,home.z);
    tr3_home_test_input(0);CHECK_N(monkey->active && monkey->health==8);
    home.room=20;home.x=30208;home.y=5375;home.z=39424;home.yaw=0;home.speed=home.fall=home.gravity=0;home.animation=103;home.frame=tr3_i16(level->animations.data+103*32+16);home.state=home.goal=2;home.water=0;
    tr3_home_reset_camera(&home);tr3_home_test_input(32);
    for(int frame=0;frame<80;frame++){tr3_home_test_input(0);tr3_title_draw(w,h);}
    CHECK_N(glGetError()==GL_NO_ERROR);
    if(scene==7){fprintf(stderr,"PASS Jungle monkey activation, live animation and render\n");return 1;}
    if(scene==8){
     for(int frame=0;frame<120 && monkey->health==8;frame++)tr3_home_test_input(TR3_ACTION);
     CHECK_N(monkey->health>0 && monkey->health<8);
     for(int frame=0;frame<600 && home.health==1000;frame++){tr3_home_test_input(0);tr3_title_draw(w,h);}
     CHECK_N(home.health<1000 && glGetError()==GL_NO_ERROR);
     fprintf(stderr,"PASS Jungle monkey retaliates after pistol hit and damages Lara through live mesh contact (health %d)\n",home.health);return 1;
    }
    int lowest=8;
    for(int frame=0;frame<600 && monkey->status!=2;frame++){tr3_home_test_input(TR3_ACTION);tr3_title_draw(w,h);if(monkey->health<lowest)lowest=monkey->health;}
    CHECK_N(lowest<=0 && monkey->status==2 && !monkey->active && glGetError()==GL_NO_ERROR);
    CHECK_N(tr3_save_checkpoint_test(scene));fprintf(stderr,"PASS Jungle monkey real trigger activation, pistol targeting/hits, retaliation, death and deactivation\n");return 1;
   }
   if(scene==5){
    CHECK_N(tr3_home_inventory_select(&home,201) && tr3_home_inventory_count(&home,201)==1);
    home.health=300;CHECK_N(tr3_home_inventory_select(&home,201) && home.health==800 && !tr3_home_inventory_count(&home,201));
    CHECK_N(tr3_home_inventory_select(&home,202) && home.health==1000 && !tr3_home_inventory_count(&home,202));
    tr3_home_test_input(32);for(int frame=0;frame<80;frame++)tr3_home_test_input(0);
    int gun[9];CHECK_N(tr3_home_gun_pose(&home,0,gun)==4 && gun[8]);
    tr3_title_draw(w,h);CHECK_N(glGetError()==GL_NO_ERROR);
    fprintf(stderr,"PASS Jungle live start: pistols, flares, medipack inventory/use, draw animation and rendering\n");return 1;
   }
  }
  for(int frame=0;frame<8;frame++){tr3_home_test_input(0);tr3_title_draw(w,h);}
  CHECK_N(glGetError()==GL_NO_ERROR);
  fprintf(stderr,"PASS selected level %d: %s (%s)\n",index,campaign_levels[index].name,campaign_levels[index].file);
 }
 fprintf(stderr,"PASS TR3 New Game: gated campaigns/modes/gameplay, Jungle default, all 21 selectable entries, back navigation, selected-file loading and rendering\n");
 #undef CHECK_N
 return 1;
}
