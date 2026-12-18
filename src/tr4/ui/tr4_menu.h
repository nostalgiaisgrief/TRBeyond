/* Native title frontend. Labels/glyphs/logo/camera come from the supplied game.
   Static title scenery is a checkpoint; original flyby/effects are not emulated. */
#include "tr4_menu_state.h"
typedef struct {float u,v;int16_t w,h,y;uint8_t top,bottom;} MenuGlyph;
static Tr4GMenu menu={MENU_TITLE,0,0,40,80};
static GLuint menu_logo,menu_font,menu_scene,*menu_textures;
static uint32_t menu_np,menu_title_track,menu_default_volume;
static MenuGlyph menu_glyphs[94];
static char *menu_strings[358];
static float menu_camera[8];
static int menu_audio_open;
static int movie_playing,credits_active;
static ULONGLONG credits_start;
static Tr4GCutClip credit_clip;
static ItemModel credit_models[465];
static unsigned credit_tick;
static struct {uint16_t heading;char name[22];} credits[71];
static uint32_t menu_level_count;
static char inventory_message[128];
static int load_slot(void);
#include "tr4_list.h"
static int inventory_slot;
static unsigned inventory_ticks;
static const char *inventory_slot_path(int slot){static char path[4096];if(capture)snprintf(path,sizeof path,"%s/snapshot-ui-test-%d.sav",save_root,slot);else snprintf(path,sizeof path,"%s/savegame.%d",save_root,slot);return path;}
static const char *save_slot_path(void){return inventory_slot_path(inventory_slot);}
static uint16_t menu_levels[64][3];
static uint8_t menu_hub_reset[64];
enum { PUZZLE_ITEMS=214-175+1 };
static uint16_t menu_puzzle_labels[64][PUZZLE_ITEMS];
static int inventory_page,inventory_combine=-1;
static int puzzle_list(int out[PUZZLE_ITEMS]){int count=0;for(int j=175;j<=214;j++)if(world.inventory[j])out[count++]=j;return count;}
/* Inventory definitions 4ae070, in the original display order. */
typedef struct {int object,label,quantity;} EquipmentEntry;
static const EquipmentEntry equipment_entries[]={
 {351,53,0},{349,54,0},{353,55,0},{366,56,0},{356,58,0},{361,60,0},
 {354,61,6},{355,62,6},{362,63,1},{363,64,1},{364,65,1},{357,66,1},
 {358,67,1},{359,68,1},{367,69,1},{352,70,1},{350,71,1},{370,72,0},{371,75,0},{373,76,1},
 {296,80,0},{300,84,0},{246,90,0},
 {252,91,0},{253,92,0},{254,93,0},{255,94,0},{256,95,0},{257,96,0}
};
static int equipment_list(const EquipmentEntry **list){
 int count=0;
 for(unsigned j=0;j<sizeof equipment_entries/sizeof equipment_entries[0];j++){
  const EquipmentEntry *entry=&equipment_entries[j];
  if(world.inventory[entry->object])list[count++]=entry;
 }
 return count;
}
static const char *equipment_name(const EquipmentEntry *entry){
 int object=entry->object,value=world.inventory[object],label=entry->label;
 if((object==356||object==366)&&(value&4))label++;
 if((object==296||object==300)&&value>=1&&value<=(object==296?4:6))label+=value-1;
 return menu_strings[label];
}
static const char *puzzle_name(int object){for(uint32_t j=0;j<menu_level_count;j++)if(menu_levels[j][0]==current_level_script){unsigned label=menu_puzzle_labels[j][object-175];if(label<358)return menu_strings[label];}return "Puzzle item";}
static GLuint menu_texture(unsigned char *pixels,int w,int h,int bgra){
 if(bgra)for(int j=0;j<w*h*4;j+=4){unsigned char t=pixels[j];pixels[j]=pixels[j+2];pixels[j+2]=t;}
 GLuint texture;glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
 glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
 glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);return texture;
}
static void menu_audio_close(void){if(menu_audio_open)mciSendStringA("close tr4title",NULL,0,NULL);menu_audio_open=0;}
static void menu_volume(void){char command[80];snprintf(command,sizeof command,"setaudio tr4title volume to %d",menu.music_volume*10);if(menu_audio_open)mciSendStringA(command,NULL,0,NULL);}
static void menu_audio_start(void){
 if(capture||menu_audio_open)return;
 sound_silence();
 char relative[128],command[33000];snprintf(relative,sizeof relative,"../assets/AUDIO/%s",world.audio_files[credits_active?98:menu_title_track]);
 snprintf(command,sizeof command,"open \"%s\" type mpegvideo alias tr4title",asset_path(relative));
 MCIERROR error=mciSendStringA(command,NULL,0,NULL);
 if(!error){menu_audio_open=1;menu_volume();error=mciSendStringA("play tr4title repeat",NULL,0,NULL);}
 if(error){char message[256];mciGetErrorStringA(error,message,sizeof message);fprintf(stderr,"Title music: %s\n",message);menu_audio_close();}
}
static void menu_save_settings(void){
 char value[8];snprintf(value,sizeof value,"%d",menu.music_volume);
 if(!capture&&!WritePrivateProfileStringA("Audio","MusicVolume",value,asset_path("TR4Beyond.ini")))fprintf(stderr,"Could not save music volume.\n");
 snprintf(value,sizeof value,"%d",menu.sound_volume);if(!capture&&!WritePrivateProfileStringA("Audio","SoundVolume",value,asset_path("TR4Beyond.ini")))fprintf(stderr,"Could not save sound volume.\n");
}
static void load_menu(void){
 FILE *f=fopen(asset_path("menu.bv4"),"rb");if(!f)fail("Missing menu assets. Run build.ps1.");char magic[4];read_exact(f,magic,4);if(memcmp(magic,"MN44",4))fail("Invalid menu assets");
 read_exact(f,menu_camera,sizeof menu_camera);read_exact(f,&menu_title_track,4);read_exact(f,&menu_default_volume,4);if(menu_title_track>=112||menu_default_volume>100)fail("Invalid title audio settings");unsigned char *pixels=allocate(512*256*4);read_exact(f,pixels,512*256*4);menu_logo=menu_texture(pixels,512,256,0);
 read_exact(f,pixels,262144);menu_font=menu_texture(pixels,256,256,1);read_exact(f,menu_glyphs,sizeof menu_glyphs);
 for(int j=0;j<358;j++){uint16_t size;read_exact(f,&size,2);if(size>4096)fail("Invalid menu string");menu_strings[j]=allocate(size+1);read_exact(f,menu_strings[j],size);}
 read_exact(f,&menu_level_count,4);if(!menu_level_count||menu_level_count>64)fail("Invalid level menu");read_exact(f,menu_levels,menu_level_count*6);for(uint32_t j=0;j<menu_level_count;j++)if(menu_levels[j][1]>=358)fail("Invalid level label");
 if(menu_levels[0][2]!=1)fail("Invalid first playable level");
 read_exact(f,menu_puzzle_labels,menu_level_count*sizeof menu_puzzle_labels[0]);for(uint32_t j=0;j<menu_level_count;j++)for(int k=0;k<PUZZLE_ITEMS;k++)if(menu_puzzle_labels[j][k]>=358)fail("Invalid puzzle label");
 read_exact(f,menu_hub_reset,menu_level_count);
 if(fgetc(f)!=EOF)fail("Unexpected menu data");fclose(f);
 free(pixels);
}

static float menu_text_width(const char *s){float w=0;for(;*s;s++){unsigned c=(unsigned char)*s;w+=c>=33&&c<=126?(int)(menu_glyphs[c-33].w*639.f/512):8;}return w;}
static void menu_heading_color(unsigned step){
 /* Palette 6 at 4aff78, interpolated by 463650 before diffuse/specular split. */
 int r=((192*(16-step))>>4)+((64*step)>>4),g=((128*(16-step))>>4)+((16*step)>>4),b=(64*(16-step))>>4;
 glColor3f(r*2.f/255,g*2.f/255,b*2.f/255);
}
static void menu_text(float x,float y,const char *s,int selected,int centered){
 if(centered)x-=menu_text_width(s)*.5f;
 glBindTexture(GL_TEXTURE_2D,menu_font);glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 for(;*s;s++){
  unsigned c=(unsigned char)*s;if(c<33||c>126){x+=8;continue;}MenuGlyph g=menu_glyphs[c-33];float y0=y+(int)(g.y*479.f/240),gw=(float)(int)(g.w*639.f/512),gh=(float)(int)(g.h*479.f/240),u=g.u,v=g.v,u1=u+g.w/256.f,v1=v+g.h/256.f;
  /* Original font palette 1/2 is neutral; 463930 pulses palette 1. */
  unsigned phase=(inventory_ticks+1)&31;float shade=selected==1?(phase<16?phase:32-phase)/16.f:1.f;
  glBegin(GL_QUADS);if(selected==3)menu_heading_color(g.top);else glColor3f(shade,shade,shade);glTexCoord2f(u,v);glVertex2f(x,y0);glTexCoord2f(u1,v);glVertex2f(x+gw,y0);
  if(selected==3)menu_heading_color(g.bottom);glTexCoord2f(u1,v1);glVertex2f(x+gw,y0+gh);glTexCoord2f(u,v1);glVertex2f(x,y0+gh);glEnd();x+=gw;
 }glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
}
static void draw_menu(void){
 float view[8];memcpy(view,menu_camera,sizeof view);
 if(credits_active){
  unsigned tick=(unsigned)((GetTickCount64()-credits_start)*30/1000);
  while(credit_tick<tick){
   if(!tr4g_cut_advance(&credit_clip)){
    int next=credit_clip.id==30?28:credit_clip.id+1;
    if(!tr4g_cut_open(&credit_clip,cut_archive,cut_archive_bytes,next))fail("Invalid credit camera sequence");
   }
   credit_tick++;
  }
  for(int k=0;k<3;k++){
   float units=k==1?-1024.f:1024.f;
   view[k]=(credit_clip.origin[k]+2*credit_clip.camera.nodes[1].value[k])/units;
   view[3+k]=(credit_clip.origin[k]+2*credit_clip.camera.nodes[0].value[k])/units;
  }
  view[6]=atanf(tanf((float)(0x2ce0*PI/65536))*.75f)*360.f/(float)PI;view[7]=0;
 }
 glViewport(0,0,width,height);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();double top=.03*tan(view[6]*PI/360);glFrustum(-top*width/height,top*width/height,-top,top,.03,300);
 float dx=view[3]-view[0],dy=view[4]-view[1],dz=view[5]-view[2];
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glRotatef(view[7],0,0,1);glScalef(-1,1,1);glRotatef(-atan2f(dy,sqrtf(dx*dx+dz*dz))*180/(float)PI,1,0,0);glRotatef(180-atan2f(dx,dz)*180/(float)PI,0,1,0);glTranslatef(-view[0],-view[1],-view[2]);
 glEnable(GL_DEPTH_TEST);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.5f);glDisable(GL_CULL_FACE);glCallList(menu_scene);if(credits_active)draw_clip_actors(&credit_clip,credit_models);glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_DEPTH_TEST);
 float scale=fminf(width/640.f,height/480.f),ox=(width-640*scale)*.5f,oy=(height-480*scale)*.5f;
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width,height,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(0,0,0,.36f);glBegin(GL_QUADS);glVertex2i(0,0);glVertex2i(width,0);glVertex2i(width,height);glVertex2i(0,height);glEnd();glDisable(GL_BLEND);
 glTranslatef(ox,oy,0);glScalef(scale,scale,1);
 if(credits_active){
  float y=500.f-(GetTickCount64()-credits_start)*.030f;
  for(unsigned j=0;j<sizeof credits/sizeof credits[0];j++,y+=20){
   if(y>=-20&&y<=500)menu_text(320,y,credits[j].heading?menu_strings[credits[j].heading]:credits[j].name,credits[j].heading!=0,1);
  }
  if(y<0){credits_active=0;menu_audio_close();menu_audio_start();}
  return;
 }
 if(menu.page==MENU_TITLE){
  glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,menu_logo);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(1,1,1,1);glBegin(GL_QUADS);
  glTexCoord2f(0,0);glVertex2f(64,24);glTexCoord2f(1,0);glVertex2f(576,24);glTexCoord2f(1,1);glVertex2f(576,280);glTexCoord2f(0,1);glVertex2f(64,280);glEnd();glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);
  const int ids[]={174,173,304,336};for(int j=0;j<4;j++)menu_text(320,330+j*24,menu_strings[ids[j]],menu.selection==j,1);
 }else if(menu.page==MENU_GAME_MODE){
  menu_text(320,120,"Game Mode",1,1);
  const char *modes[]={"Original","Third Person Shooter","First Person Shooter","Virtual Reality"};
  for(int j=0;j<4;j++){char line[96];snprintf(line,sizeof line,"%s%s",modes[j],j?" (Unavailable)":"");menu_text(320,200+j*32,line,menu.selection==j&&!j,1);if(menu.selection==j&&j)menu_text(320-menu_text_width(line)*.5f-22,200+j*32,">",1,0);}
  menu_text(320,370,menu.selection?"Unavailable":"Original gameplay",0,1);
 }else if(menu.page==MENU_LEVEL_SELECT){
  menu_text(320,80,"Level Select",1,1);
  int first=menu.selection>=10?menu.selection-9:0;
  for(int row=0;row<10&&first+row<(int)menu_level_count;row++){
   int index=first+row;char line[160];snprintf(line,sizeof line,"%02d  %s",index+1,menu_strings[menu_levels[index][1]]);
   menu_text(320,135+row*24,line,menu.selection==index,1);
  }
  if(first>0)menu_text(320,110,"Up",0,1);
  if(first+10<(int)menu_level_count)menu_text(320,380,"Down",0,1);
  menu_text(320,415,"Original",0,1);
 }else if(menu.page==MENU_LOAD){
  menu_text(320,140,menu_strings[176],1,1);menu_text(320,220,tr4g_saved_level(save_slot_path())?"Slot 1 - Enter to load":"No saved games available",1,1);menu_text(320,270,inventory_message,0,1);
 }else if(menu.page==MENU_OPTIONS){
  menu_text(320,110,menu_strings[304],1,1);const int ids[]={337,306,307,308,312};
  for(int j=0;j<5;j++)menu_text(110,180+j*32,menu_strings[ids[j]],menu.selection==j,0);
  char v[16];snprintf(v,sizeof v,"%d",menu.music_volume);menu_text(490,212,v,menu.selection==1,0);
  snprintf(v,sizeof v,"%d",menu.sound_volume);menu_text(490,244,v,menu.selection==2,0);
  for(int j=3;j<5;j++)menu_text(440,180+j*32,"Unavailable",0,0);
  menu_text(320,380,menu.selection==0?"View original default controls":menu.selection==1?"Left / Right adjusts title music volume":menu.selection==2?"Left / Right adjusts sound effects volume":"This gameplay/audio system is unfinished.",0,1);
 }else{
  menu_text(320,60,menu_strings[337],1,1);
  const char *names[]={"Forward / Back","Turn Left / Right","Walk","Jump","Action","Step Left / Right","Roll","Duck","Dash","Draw Weapon","Use Flare","Look","Inventory","Pause"};
  const char *binds[]={"Up / Down","Left / Right","Shift","Alt","Ctrl","Delete / Page Down","End",".","/","Space",",","NumPad 0","Esc","P"};
  for(int j=0;j<14;j++){menu_text(110,105+j*21,names[j],0,0);menu_text(370,105+j*21,binds[j],0,0);}
  menu_text(320,420,"Default bindings; remapping is not yet available.",0,1);
 }
 menu_text(320,455,menu.page==MENU_TITLE?"Up / Down   Enter or Ctrl to select":"Esc to return",0,1);glFlush();
}
static int launch_script_level(int script){
 int index=-1;for(uint32_t j=0;j<menu_level_count;j++)if(menu_levels[j][0]==script){index=(int)j;break;}
 if(index<0)return 0;
 menu_audio_close();tutorial_audio_stop();current_level_name=menu_strings[menu_levels[index][1]];
 if(script!=current_level_script){unload_game();current_level_script=script;load();load_lara();load_items();}
 world.tutorial.enabled=script==1||script==2;sound_reset();tr4g_scene_start(&world,&player);camera_reset=1;free_camera=0;current=start_room;memcpy(camera,initial,12);yaw=initial_yaw;pitch=0;simulation_time=0;menu_active=0;memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);return 1;
}
static void horus_movie(int number){
 if(capture)return;
 char command[128];snprintf(command,sizeof command,"TR4Movie.exe %d %lu",number,(unsigned long)(uintptr_t)window);
 STARTUPINFOA startup={0};startup.cb=sizeof startup;PROCESS_INFORMATION process={0};
 if(!CreateProcessA(asset_path("TR4Movie.exe"),command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,NULL,&startup,&process))fail("Could not launch the original movie decoder");
 CloseHandle(process.hThread);movie_playing=1;tutorial_audio_stop();sound_silence();
 glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(dc);
 while(MsgWaitForMultipleObjects(1,&process.hProcess,FALSE,INFINITE,QS_ALLINPUT)==WAIT_OBJECT_0+1){
  MSG msg;while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)alive=0;else{TranslateMessage(&msg);DispatchMessageA(&msg);}}
  if(!alive)SetPropA(window,"TR4MovieStop",(HANDLE)(uintptr_t)1);
 }
 DWORD result=1;GetExitCodeProcess(process.hProcess,&result);CloseHandle(process.hProcess);
 movie_playing=0;RemovePropA(window,"TR4MovieStop");memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);
 if(result)fprintf(stderr,"FMV%02d decoder returned %lu\n",number,(unsigned long)result);
}
static int follow_level_exit(void){
 int next=world.next_level,arrival=world.next_level_timer,inventory[465],reset=0;
 /* SCRIPT level 2 queues FMV01 (451ae0); successful completion plays it
    at 452ad0 before the ResetHUB / next-level load. */
 if(current_level_script==2&&next==3){
  tutorial_audio_stop();sound_silence();
  int result=tr4_startup(window,dc,project_root,capture,0,1);
  if(result==1)fail("Race ending movie failed");
  if(result==2){alive=0;world.next_level=0;return 1;}
  memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);
 }
 if(current_level_script==37&&next==38)horus_movie(10);
 if(current_level_script==38&&next==39){
  horus_movie(11);tutorial_audio_stop();sound_silence();world.next_level=0;inventory_active=0;
  credits_active=menu_active=1;menu.page=MENU_TITLE;menu.selection=0;credits_start=GetTickCount64();
  if(!credit_models[449].count)load_model_bank(asset_path("credit-actors.bv4"),credit_models,menu_textures,menu_np);
  credit_tick=0;if(!load_cut_archive()||!tr4g_cut_open(&credit_clip,cut_archive,cut_archive_bytes,28))fail("Missing credit sequence");
  menu_audio_close();menu_audio_start();return 1;
 }
 uint32_t cut_played=world.cut_played;
 uint8_t secrets=world.secrets,progress=world.tutorial.progress,furthest=world.tutorial.furthest,speech=world.tutorial.speech_progress;
 for(unsigned j=0;j<menu_level_count;j++)if(menu_levels[j][0]==current_level_script){reset=menu_hub_reset[j];break;}
 tr4g_exit_inventory(&world,next,reset,inventory);
 Tr4GHub *hub=NULL;
 if(!((world.level_flags&0x400)&&next==reset)){
  if(!tr4g_hub_store(&world))fail("Cannot preserve hub state");
  hub=world.hub;world.hub=NULL;
 }else progress=furthest=0xff; /* ResetHUB 45a191. */
 if(!launch_script_level(next)){if(hub)world.hub=hub;world.next_level=0;return 0;}
 free(world.hub);world.hub=hub;tr4g_hub_restore(&world);
 world.cut_played=cut_played; /* 45a2c5 / 45b20a: saved with Lara across level exits. */
 world.secrets=secrets; /* The campaign count at 7f7864 survives the level stats reset at 45272f. */
 world.tutorial.progress=progress;world.tutorial.furthest=furthest;world.tutorial.speech_progress=speech;
 memcpy(world.inventory,inventory,sizeof inventory);tr4g_level_arrival(&world,&player,(unsigned)arrival);return 1;
}
static void menu_key(WPARAM key){
 if(credits_active)return;
 if(menu.page==MENU_LOAD&&(key==VK_RETURN||key==VK_CONTROL)){load_slot();return;}
 unsigned input=key==VK_UP?1:key==VK_DOWN?2:key==VK_LEFT?4:key==VK_RIGHT?8:key==VK_ESCAPE?0x200000:(key==VK_RETURN||key==VK_CONTROL)?0x100000:0;
 int old_volume=menu.music_volume,old_sound=menu.sound_volume,action=tr4g_menu_step(&menu,input,(int)menu_level_count);
 if(menu.music_volume!=old_volume||menu.sound_volume!=old_sound){sound_setting=menu.sound_volume;menu_volume();menu_save_settings();}
 if(action==MENU_EXIT)alive=0;
 if(action==MENU_NEW_GAME){free(world.hub);world.hub=NULL;launch_script_level(menu_levels[menu.selection][0]);}
}
#include "tr4_inventory_view.h"
static void draw_legacy_inventory(void){
 glViewport(0,0,width,height);glDisable(GL_DEPTH_TEST);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
 glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glColor4f(0,0,0,.8f);glBegin(GL_QUADS);glVertex2f(60,70);glVertex2f(580,70);glVertex2f(580,440);glVertex2f(60,440);glEnd();glDisable(GL_BLEND);
 menu_text(320,100,"Inventory",1,1);char line[96];
 if(current_level_script==1)snprintf(line,sizeof line,"Health %d   Golden skulls %d/8",player.health,world.secrets);
 else snprintf(line,sizeof line,"Health %d",player.health);
 menu_text(320,135,line,0,1);
 if(inventory_page==2){
  const EquipmentEntry *list[sizeof equipment_entries/sizeof equipment_entries[0]];
  int count=equipment_list(list),first=inventory_selection>6?inventory_selection-6:0;
  menu_text(320,160,"Equipment",1,1);
  for(int j=first;j<count&&j<first+7;j++){
   const EquipmentEntry *entry=list[j];int amount=world.inventory[entry->object];
   if(entry->quantity&&amount!=-1)snprintf(line,sizeof line,"%s (%d)",equipment_name(entry),amount/entry->quantity);
   else if(entry->quantity)snprintf(line,sizeof line,"%s (unlimited)",equipment_name(entry));
   else snprintf(line,sizeof line,"%s",equipment_name(entry));
   menu_text(320,195+(j-first)*25,line,j==inventory_selection,1);
  }
  menu_text(320,385,inventory_message,0,1);
  int object=count?list[inventory_selection]->object:-1;
  const char *hint="Up / Down   Esc to go back";
  if(inventory_combine>=0)hint="Enter / Ctrl to combine   Esc to cancel";
  else if(object==296||object==300)hint="Enter / Ctrl to use waterskin   C to pour into another skin";
  else if(object==356||object==366||object==370)hint="Enter / Ctrl to combine or separate   Esc to go back";
  menu_text(320,415,hint,0,1);return;
 }
 if(inventory_page){int list[PUZZLE_ITEMS],count=puzzle_list(list),first=inventory_selection>6?inventory_selection-6:0;menu_text(320,160,inventory_combine>=0?menu_strings[45]:"Puzzle items",1,1);if(!count)menu_text(320,220,"No puzzle items",0,1);for(int j=first;j<count&&j<first+7;j++){int object=list[j];snprintf(line,sizeof line,"%s%s",puzzle_name(object),world.inventory[object]>1?" (multiple)":"");menu_text(320,195+(j-first)*25,line,j==inventory_selection,1);}menu_text(320,385,inventory_message,0,1);menu_text(320,415,"Enter / Ctrl to use or combine   Esc to go back",0,1);return;}
 const char *labels[]={"Resume","Small medipack","Large medipack","Save Game - Slot 1","Load Game - Slot 1","Return to title","Puzzle items","Equipment"};
 for(int j=0;j<8;j++){if(j==1||j==2)snprintf(line,sizeof line,"%s (%d)",labels[j],world.inventory[j==1?369:368]);else snprintf(line,sizeof line,"%s",labels[j]);menu_text(320,175+j*25,line,j==inventory_selection,1);}
 menu_text(320,385,inventory_message,0,1);menu_text(320,415,"Up / Down   Enter or Ctrl   Esc to resume",0,1);
}
static void inventory_close(void){inventory_page=0;inventory_combine=-1;inventory_active=0;simulation_time=0;memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);if(speech_device)mciSendCommandA(speech_device,MCI_RESUME,0,0);}
static int inventory_request(void){
 int requested=player.requested_item;if(requested<175||requested>214)return 0;player.requested_item=-1;
 int list[PUZZLE_ITEMS],count=puzzle_list(list);if(!count)return 0;
 inventory_active=inventory_page=1;inventory_ready=0;inventory_combine=-1;inventory_selection=0;
 for(int j=0;j<count;j++)if(list[j]==requested)inventory_selection=j;
 snprintf(inventory_message,sizeof inventory_message,"Select %s",puzzle_name(requested));sound_silence();memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);if(speech_device)mciSendCommandA(speech_device,MCI_PAUSE,0,0);simulation_time=0;return 1;
}
static int load_slot(void){
 char path[32768],cache[32768],relative[80];snprintf(path,sizeof path,"%s",save_slot_path());int level=tr4g_saved_level(path);
 if(!level){snprintf(inventory_message,sizeof inventory_message,"No compatible saved game");return 0;}
 if(level==1)snprintf(relative,sizeof relative,"runtime.bv4");else snprintf(relative,sizeof relative,"levels/%d/runtime.bv4",level);snprintf(cache,sizeof cache,"%s",asset_path(relative));
 Tr4GWorld restored={0};Tr4GPlayer pose;
 if(!tr4g_load_game(&restored,&pose,path,cache,level)){snprintf(inventory_message,sizeof inventory_message,"Save is damaged or belongs to a different build");return 0;}
 if(!launch_script_level(level)){tr4g_free(&restored);return 0;}tr4g_free(&world);world=restored;player=pose;bind_level_cutscenes();
 if(world.tutorial.play_track<0){world.tutorial.play_track=world.tutorial.active_track>=0?world.tutorial.active_track:world.tutorial.ambient_track;world.tutorial.play_loop=world.tutorial.play_track==world.tutorial.ambient_track;}world.tutorial.active_track=-1;
 inventory_active=0;camera_reset=1;current=player.room;snprintf(inventory_message,sizeof inventory_message,"Game loaded");return 1;
}
static void legacy_inventory_key(WPARAM key){
 if(inventory_page==2){
  const EquipmentEntry *list[sizeof equipment_entries/sizeof equipment_entries[0]];
  int count=equipment_list(list);
  if(key==VK_ESCAPE||key=='P'){
   if(inventory_combine>=0){inventory_combine=-1;inventory_message[0]=0;}
   else{inventory_page=0;inventory_selection=7;}
  }
  else if(key==VK_UP&&inventory_selection>0)inventory_selection--;
  else if(key==VK_DOWN&&inventory_selection<count-1)inventory_selection++;
  else if((key==VK_RETURN||key==VK_CONTROL||key=='C')&&count){
   int object=list[inventory_selection]->object,result=0;
   if(inventory_combine>=0){
    result=tr4g_combine_equipment(&world,inventory_combine,object);
    if(!result)snprintf(inventory_message,sizeof inventory_message,"Cannot combine these items");
   }else if((object==296||object==300)&&key!='C'){
    player.chosen_item=(int16_t)(object+world.inventory[object]-1);inventory_close();return;
   }else if(tr4g_remove_sight(&world,object))result=object;
   else if(object==370||object==356||object==366||object==296||object==300){
    inventory_combine=object;snprintf(inventory_message,sizeof inventory_message,"Choose the item to combine with");
   }
   if(result){
    count=equipment_list(list);inventory_combine=-1;
    for(int j=0;j<count;j++)if(list[j]->object==result){inventory_selection=j;snprintf(inventory_message,sizeof inventory_message,"%s",equipment_name(list[j]));break;}
   }
  }
  return;
 }
 if(inventory_page){int list[PUZZLE_ITEMS],count=puzzle_list(list);if(key==VK_ESCAPE||key=='P'){if(inventory_combine>=0){inventory_combine=-1;inventory_message[0]=0;}else{inventory_page=0;inventory_selection=6;}return;}if(key==VK_UP&&inventory_selection>0)inventory_selection--;if(key==VK_DOWN&&inventory_selection<count-1)inventory_selection++;if((key==VK_RETURN||key==VK_CONTROL)&&count){int object=list[inventory_selection];if(inventory_combine>=0){int combined=tr4g_combine_puzzle(&world,inventory_combine,object);if(combined){snprintf(inventory_message,sizeof inventory_message,"%s",puzzle_name(combined));inventory_combine=-1;inventory_selection=0;}else snprintf(inventory_message,sizeof inventory_message,"These items cannot be combined");}else if(object>=187&&object<=202){inventory_combine=object;snprintf(inventory_message,sizeof inventory_message,"Choose the matching piece");}else {player.chosen_item=(int16_t)object;inventory_close();}}return;}
 if(key==VK_ESCAPE||key=='P'){inventory_close();return;}
 if(key==VK_UP&&inventory_selection>0)inventory_selection--;if(key==VK_DOWN&&inventory_selection<7)inventory_selection++;
 if(key!=VK_RETURN&&key!=VK_CONTROL)return;
 if(!inventory_selection){inventory_close();return;}
 if(inventory_selection==1||inventory_selection==2){int used=tr4g_use_medipack(&world,&player,inventory_selection==1?369:368);snprintf(inventory_message,sizeof inventory_message,used?"Medipack used":"Medipack cannot be used");}
 else if(inventory_selection==3){
  char path[4096],temp[4100],cache[32768];snprintf(path,sizeof path,"%s",save_slot_path());snprintf(temp,sizeof temp,"%s.tmp",path);snprintf(cache,sizeof cache,"%s",level_asset_path("runtime.bv4"));
  uint32_t number=0;for(int slot=0;slot<TOMB_MANUAL_SLOTS;slot++){char existing[4096];if(capture)snprintf(existing,sizeof existing,"%s/snapshot-ui-test-%d.sav",save_root,slot);else snprintf(existing,sizeof existing,"%s/savegame.%d",save_root,slot);uint32_t n=tr4g_saved_number(existing);if(n>number)number=n;}
  if(number<UINT32_MAX)number++;int ok=tr4g_save_game_numbered(&world,&player,temp,cache,current_level_script,number);if(ok)ok=MoveFileExA(temp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
  snprintf(inventory_message,sizeof inventory_message,ok?"Game saved":"Could not save game");
 }else if(inventory_selection==4)load_slot();
 else if(inventory_selection==6){inventory_page=1;inventory_combine=-1;inventory_selection=0;inventory_message[0]=0;}
 else if(inventory_selection==7){inventory_page=2;inventory_combine=-1;inventory_selection=0;inventory_message[0]=0;}
 else {inventory_active=0;tutorial_audio_stop();menu_active=1;menu.page=MENU_TITLE;menu.selection=0;menu_audio_start();memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);}
}
static void free_menu(void){for(unsigned j=0;j<465;j++)for(unsigned k=0;k<credit_models[j].count;k++)glDeleteLists(credit_models[j].mesh[k],1);menu_audio_close();glDeleteLists(menu_scene,1);glDeleteTextures(1,&menu_logo);glDeleteTextures(1,&menu_font);glDeleteTextures((GLsizei)menu_np,menu_textures);free(menu_textures);for(int j=0;j<358;j++)free(menu_strings[j]);}
static void inventory_key(WPARAM key){if(inventory_ready)native_inventory_key(key);else legacy_inventory_key(key);}
static void draw_inventory(void){if(inventory_ready)draw_native_inventory();else draw_legacy_inventory();}
