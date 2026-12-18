static void inventory_list_text(float x,float y,const char *text,int selected,int enabled){
 (void)enabled;menu_text(x,y,text,selected,1);
}
static const Tr4ListFont inventory_list_font={menu_text_width,inventory_list_text};
/* Inventory object definitions and projection: 43bd80/43cae0. */
#include "tr4_inventory_state.h"
#pragma pack(push,1)
typedef struct {int16_t object,y,z,pitch,yaw,roll,flags,label;uint32_t mask;} InventoryDefinition;
#pragma pack(pop)
static InventoryDefinition inventory_definitions[119];
static int inventory_ids[119],inventory_count,inventory_index,inventory_motion,inventory_dialog;
static uint16_t inventory_angles[119],inventory_brightness[119];
static double inventory_time;
static int inventory_compass_bounce;
static GLuint inventory_background;static int inventory_background_ready;
static int inventory_ready;
static int inventory_option,inventory_control,inventory_binding;
static int inventory_bind_key(unsigned scan){if(!inventory_binding)return 0;inventory_binding=0;if(scan!=1)tr4_options_bind(inventory_control,scan);return 1;}
static unsigned char inventory_down[256],inventory_held[256];
static void native_inventory_key(WPARAM key);
static void inventory_key(WPARAM key);
static void inventory_close(void);
static void legacy_inventory_key(WPARAM key);
static void load_inventory_models(void){
 FILE *f=fopen(level_asset_path("inventory.bv4"),"rb");if(!f)fail("Missing original inventory definitions");char magic[4];read_exact(f,magic,4);if(memcmp(magic,"T4I1",4))fail("Invalid inventory definitions");read_exact(f,inventory_definitions,sizeof inventory_definitions);fclose(f);inventory_ready=0;
}
static void inventory_rebuild(void){
 inventory_count=0;
 /* 43c822 adds small before large; ammunition is absent for young Lara. */
 if(world.inventory[369])inventory_ids[inventory_count++]=21;
 if(world.inventory[368])inventory_ids[inventory_count++]=20;
 for(int i=0;i<119;i++){
  int object=inventory_definitions[i].object;
  if(object<0||object>=465||i==20||i==21||i==24||i==25||i==26)continue;
  if(world.inventory[object]&&item_models[object].count)inventory_ids[inventory_count++]=i;
 }
 inventory_ids[inventory_count++]=25;inventory_ids[inventory_count++]=26;
 if(inventory_index>=inventory_count)inventory_index=0;
}
static void inventory_begin(int pause){
 inventory_active=1;inventory_page=0;inventory_selection=0;inventory_message[0]=0;
 inventory_background_ready=0;
 inventory_option=inventory_control=inventory_binding=0;
 inventory_ready=1;inventory_dialog=pause?3:0;inventory_index=0;inventory_motion=0;inventory_time=0;inventory_ticks=0;inventory_compass_bounce=4096;
 memset(inventory_angles,0,sizeof inventory_angles);for(int i=0;i<119;i++)inventory_brightness[i]=32;
 memset(inventory_down,0,sizeof inventory_down);memset(inventory_held,0,sizeof inventory_held);
 inventory_rebuild();sound_silence();memset(keys,0,sizeof keys);memset(game_keys,0,sizeof game_keys);
 if(speech_device)mciSendCommandA(speech_device,MCI_PAUSE,0,0);
}
static void inventory_tick(void){
 inventory_ticks++;if(inventory_compass_bounce>1024)inventory_compass_bounce-=32;
 for(int key=VK_LEFT;key<=VK_DOWN;key++)if(inventory_down[key]){if(inventory_held[key]<9)inventory_held[key]++;if(inventory_held[key]>8)native_inventory_key((WPARAM)key);}
 if(inventory_dialog)return;
 for(int i=0;i<inventory_count;i++){
  int id=inventory_ids[i];if(i==inventory_index&&!inventory_motion&&(inventory_definitions[id].flags&2))inventory_angles[id]+=1022;else inventory_angles[id]=tr4g_inventory_rest_angle(inventory_angles[id]);
  int selected=inventory_index;if(inventory_motion)selected=(selected+inventory_count+(inventory_motion<0?1:-1))%inventory_count;
  int target=(i==selected)?160:32;
  if(inventory_brightness[id]<target)inventory_brightness[id]+=16;else if(inventory_brightness[id]>target)inventory_brightness[id]-=16;
 }
 if(inventory_motion){inventory_motion+=inventory_motion<0?-8192:8192;if(inventory_motion>=65536){inventory_index=(inventory_index+inventory_count-1)%inventory_count;inventory_motion=0;}else if(inventory_motion<=-65536){inventory_index=(inventory_index+1)%inventory_count;inventory_motion=0;}}
}
static void inventory_model(int id,float x,float y,int angle,int brightness,int alpha){
 const InventoryDefinition *d=inventory_definitions+id;if(d->object<0||d->object>=465)return;
 const ItemModel *model=item_models+d->object;Tr4GPlayer item={0};Tr4GMatrix pose[32];
 item.animation=(int16_t)world.object_animation[d->object];if(item.animation<0||(unsigned)item.animation>=world.na||!model->count)return;item.frame=world.animations[item.animation].base;
 if(!tr4g_model_pose_joints(&world,&item,model->bones,(int)model->count,NULL,pose))return;
 glMatrixMode(GL_PROJECTION);glLoadIdentity();double focal=320./tan(0x38e0*PI/65536.);double near_plane=16;
 glFrustum(-x*near_plane/focal,(640-x)*near_plane/focal,-(480-y)*near_plane/focal,y*near_plane/focal,near_plane,20000);
 glMatrixMode(GL_MODELVIEW);glLoadIdentity();glScalef(1,-1,-1);glTranslatef(0,0,(float)d->z);
 glRotatef((d->yaw+angle)*(360.f/65536),0,1,0);glRotatef(d->pitch*(360.f/65536),1,0,0);glRotatef(d->roll*(360.f/65536),0,0,1);
 tr4_use_program(0);glEnable(GL_TEXTURE_2D);glEnable(GL_DEPTH_TEST);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.01f);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
 glColor4f(brightness/127.f,brightness/127.f,brightness/127.f,alpha/128.f);
 for(unsigned j=0;j<model->count;j++)if(d->mask&(1u<<j)){glPushMatrix();if(d->flags&8)glTranslatef(-pose[0].m[12],-pose[0].m[13],-pose[0].m[14]);glMultMatrixf(pose[j].m);if(id==24&&j==1)glRotatef((player.yaw-32768+((tr4g_cos(&world,(int)(inventory_ticks&63)*1024)*inventory_compass_bounce)>>14))*(360.f/65536),0,1,0);glCallList(model->mesh[j]);glPopMatrix();}
}
static void inventory_flat(void){tr4_use_program(0);glDisable(GL_DEPTH_TEST);glDisable(GL_ALPHA_TEST);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();}
static void inventory_menu_view(void){
 inventory_flat();
 float scale=fminf(width/640.f,height/480.f);
 glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,width,height,0,-1,1);glMatrixMode(GL_MODELVIEW);
 glTranslatef((width-640*scale)*.5f,(height-480*scale)*.5f,0);glScalef(scale,scale,1);
}
static void inventory_backdrop(void){
 /* 479c10 captures the scene; 479be0 replaces RGB with (red+blue)/2. */
 if(!inventory_background_ready){
  unsigned char *pixels=allocate((size_t)width*height*4);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  for(size_t i=0;i<(size_t)width*height*4;i+=4){unsigned char grey=(unsigned char)(((unsigned)pixels[i]+pixels[i+2])/2);pixels[i]=pixels[i+1]=pixels[i+2]=grey;pixels[i+3]=255;}
  if(!inventory_background)glGenTextures(1,&inventory_background);glBindTexture(GL_TEXTURE_2D,inventory_background);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);free(pixels);inventory_background_ready=1;
 }
 inventory_flat();glEnable(GL_TEXTURE_2D);glDisable(GL_BLEND);glBindTexture(GL_TEXTURE_2D,inventory_background);glColor3f(1,1,1);
 glBegin(GL_QUADS);glTexCoord2f(0,1);glVertex2i(0,0);glTexCoord2f(1,1);glVertex2i(640,0);glTexCoord2f(1,0);glVertex2i(640,480);glTexCoord2f(0,0);glVertex2i(0,480);glEnd();glDisable(GL_TEXTURE_2D);
}
static void draw_native_inventory(void){
 if(!inventory_ready)inventory_begin(0);
 glClear(GL_DEPTH_BUFFER_BIT);glViewport(0,0,width,height);
 inventory_backdrop();
 if(!inventory_dialog){
  Tr4GInventoryCell cells[8];int count=tr4g_inventory_layout(inventory_count,inventory_index,inventory_motion,cells);
  for(int i=0;i<count;i++){
   int id=inventory_ids[cells[i].index];inventory_model(id,(float)cells[i].x,84+inventory_definitions[id].y,inventory_angles[id],inventory_brightness[id],cells[i].alpha);
  }
  inventory_model(24,75,240+inventory_definitions[24].y,0,127,128);
  inventory_menu_view();int id=inventory_ids[inventory_index];const InventoryDefinition *d=inventory_definitions+id;char label[160];int quantity=d->object>=0&&d->object<465?world.inventory[d->object]:0;
  if(quantity&&id!=25&&id!=26)snprintf(label,sizeof label,"%d %s",quantity,menu_strings[d->label]);else snprintf(label,sizeof label,"%s",menu_strings[d->label]);
  menu_text(320,150,label,2,1);
 }else{
  inventory_menu_view();
  if(inventory_dialog==3){const int labels[]={303,304,180};menu_text(320,150,menu_strings[175],3,1);for(int i=0;i<3;i++)menu_text(320,220+i*32,menu_strings[labels[i]],inventory_selection==i,1);}
  else if(inventory_dialog==4){const int ids[]={337,306,307,308,312};menu_text(320,60,menu_strings[304],3,1);for(int i=0;i<5;i++){char line[256],number[16];const char *value="";if(i==1||i==2){snprintf(number,sizeof number,"%d",i==1?tr4_options.music:tr4_options.sfx);value=number;}if(i==3)value=menu_strings[309+tr4_options.quality];if(i==4)value=menu_strings[313+tr4_options.targeting];snprintf(line,sizeof line,"%s  %s",menu_strings[ids[i]],value);menu_text(320,150+i*40,line,inventory_option==i,1);}}
  else if(inventory_dialog==5)tr4_controls_draw(inventory_list_font,inventory_control,inventory_binding);
  else {
   static int first;
   MenuList list=tr4_list_begin(inventory_list_font,menu_strings[inventory_dialog==1?173:179],TOMB_MANUAL_SLOTS,inventory_slot,&first);
   for(int j=0;j<list.visible;j++){
    int slot=list.first+j,level=tr4g_saved_level(inventory_slot_path(slot));const char *name=NULL;
    for(unsigned k=0;k<menu_level_count;k++)if(level && menu_levels[k][0]==level)name=menu_strings[menu_levels[k][1]];
    tr4_slot_draw(inventory_list_font,menu_row(list,j),slot,name,slot==inventory_slot);
   }
  }
 }
 if(inventory_message[0])menu_text(320,455,inventory_message,0,1);
 glDisable(GL_BLEND);glDisable(GL_TEXTURE_2D);
}
static void native_inventory_key(WPARAM key){
 if(!inventory_ready)inventory_begin(0);
 if(inventory_binding)return;
 if(key==VK_ESCAPE||key=='P'){if(inventory_dialog>=4){inventory_dialog--;return;}if(inventory_dialog&&inventory_dialog!=3){inventory_dialog=0;return;}inventory_close();return;}
 if(inventory_dialog==4||inventory_dialog==5){int *row=inventory_dialog==4?&inventory_option:&inventory_control,count=inventory_dialog==4?5:19;if(key==VK_UP&&*row>0)(*row)--;if(key==VK_DOWN&&*row<count-1)(*row)++;
  if(inventory_dialog==4){if(key==VK_LEFT||key==VK_RIGHT){tr4_options_adjust(*row,key==VK_RIGHT?1:-1);sound_setting=tr4_options.sfx;tutorial_audio_volume();if(*row==3){sound_silence();sound_quality();}}if(!*row&&(key==VK_RETURN||key==VK_CONTROL))inventory_dialog=5;}
  else if(key==VK_RETURN||key==VK_CONTROL){if(*row==18)tr4_options_reset_keys();else inventory_binding=1;}return;
 }
 if(inventory_dialog==3){if(key==VK_UP&&inventory_selection>0)inventory_selection--;if(key==VK_DOWN&&inventory_selection<2)inventory_selection++;if(key==VK_RETURN||key==VK_CONTROL){if(!inventory_selection)inventory_close();else if(inventory_selection==1)inventory_dialog=4;else {inventory_selection=5;legacy_inventory_key(key);}}return;}
 if(inventory_dialog){
  if(key==VK_UP&&inventory_slot>0)inventory_slot--;if(key==VK_DOWN&&inventory_slot<TOMB_MANUAL_SLOTS-1)inventory_slot++;
  if(key==VK_RETURN||key==VK_CONTROL){if(inventory_dialog==1&&!tr4g_saved_level(save_slot_path()))return;inventory_selection=inventory_dialog==1?4:3;legacy_inventory_key(key);if(inventory_selection==3&&!strcmp(inventory_message,"Game saved"))inventory_close();}return;
 }
 if(inventory_motion)return;
 if(key==VK_LEFT&&inventory_count>1)inventory_motion=8192;
 else if(key==VK_RIGHT&&inventory_count>1)inventory_motion=-8192;
 else if(key==VK_RETURN||key==VK_CONTROL){
  int id=inventory_ids[inventory_index],object=inventory_definitions[id].object;
  if(id==25||id==26){inventory_dialog=id==25?1:2;return;}
  if(object==368||object==369){if(tr4g_use_medipack(&world,&player,object))inventory_close();return;}
  if(object>=187&&object<=202){int list[PUZZLE_ITEMS],count=puzzle_list(list);inventory_ready=0;inventory_page=1;inventory_combine=object;inventory_selection=0;for(int j=0;j<count;j++)if(list[j]==object)inventory_selection=j;snprintf(inventory_message,sizeof inventory_message,"Choose the matching piece");return;}
  player.chosen_item=(int16_t)object;inventory_close();
 }
}

/* Direction presses act immediately and repeat after eight menu ticks.
   Confirm and cancel act on release (43bc30). */
static void inventory_input(WPARAM key,int down){
 if(key>=256)return;
 if(down){if(inventory_down[key])return;inventory_down[key]=1;inventory_held[key]=0;if(key>=VK_LEFT&&key<=VK_DOWN)inventory_key(key);}
 else {int was=inventory_down[key];inventory_down[key]=0;inventory_held[key]=0;if(was&&(key==VK_RETURN||key==VK_CONTROL||key==VK_ESCAPE||key=='P'))inventory_key(key);}
}
static void inventory_test_press(WPARAM key){inventory_input(key,1);inventory_input(key,0);}
static void inventory_scan_input(unsigned scan,int down){
 unsigned input=tr4_menu_scan(scan,tr4_options.scan);
 if(input&1)inventory_input(VK_UP,down);if(input&2)inventory_input(VK_DOWN,down);
 if(input&4)inventory_input(VK_LEFT,down);if(input&8)inventory_input(VK_RIGHT,down);
 if(input&0x100000)inventory_input(VK_RETURN,down);
 if(input&256)inventory_input(VK_ESCAPE,down);if(input&8192)inventory_input('P',down);
}
static void inventory_test_select(int id){
 for(int n=0;n<inventory_count&&inventory_ids[inventory_index]!=id;n++){inventory_test_press(VK_RIGHT);for(int tick=0;tick<8;tick++)inventory_tick();}
 if(inventory_ids[inventory_index]!=id)fail("Inventory test item missing");
}
