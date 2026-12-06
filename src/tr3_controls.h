/* TR3B has one editable binding per action/device, with no legacy fallback.
   PC defaults: tomb3.exe 4cdca0, action dispatch 4862c3.
   Pad defaults: original PlayStation manual; analog inputs deliberately unused. */
enum { C_FORWARD,C_BACK,C_LEFT,C_RIGHT,C_CROUCH,C_SPRINT,C_WALK,C_JUMP,C_ACTION,C_DRAW,C_FLARE,C_LOOK,C_ROLL,C_INVENTORY,C_STEP_LEFT,C_STEP_RIGHT,C_PAUSE,C_COUNT };
#define C_LT SDL_GAMEPAD_BUTTON_COUNT
#define C_RT (SDL_GAMEPAD_BUTTON_COUNT+1)
#define C_BIT(b) (UINT64_C(1)<<(b))
static const char *const c_names[]={"Forward","Back","Turn Left","Turn Right","Crouch / Crawl","Sprint","Walk","Jump","Action / Shoot","Draw / Holster","Flare","Look","Roll","Inventory","Step Left","Step Right","Pause"};
static const int c_defaults[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_OEM_PERIOD,VK_OEM_2,VK_SHIFT,VK_MENU,VK_CONTROL,VK_SPACE,VK_OEM_COMMA,VK_NUMPAD0,VK_END,VK_ESCAPE,-1,-1,-1};
static const unsigned c_bits[]={TR3_FORWARD,TR3_BACK,TR3_LEFT,TR3_RIGHT,TR3_CROUCH,TR3_SPRINT,TR3_WALK,TR3_JUMP,TR3_ACTION,32,TR3_FLARE,TR3_LOOK,TR3_ROLL,0,TR3_STEP_LEFT,TR3_STEP_RIGHT,0};
static const uint64_t c_pad_defaults[]={C_BIT(SDL_GAMEPAD_BUTTON_DPAD_UP),C_BIT(SDL_GAMEPAD_BUTTON_DPAD_DOWN),C_BIT(SDL_GAMEPAD_BUTTON_DPAD_LEFT),C_BIT(SDL_GAMEPAD_BUTTON_DPAD_RIGHT),C_BIT(C_LT),C_BIT(C_RT),C_BIT(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER),C_BIT(SDL_GAMEPAD_BUTTON_WEST),C_BIT(SDL_GAMEPAD_BUTTON_SOUTH),C_BIT(SDL_GAMEPAD_BUTTON_NORTH),C_BIT(SDL_GAMEPAD_BUTTON_BACK)|C_BIT(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER),C_BIT(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER),C_BIT(SDL_GAMEPAD_BUTTON_EAST),C_BIT(SDL_GAMEPAD_BUTTON_BACK),0,0,C_BIT(SDL_GAMEPAD_BUTTON_START)};
static int c_keys[C_COUNT],c_device,c_vibration=1,c_screen,c_row,c_wait,c_age,c_paused;
static unsigned char c_down[256],c_block[256],c_modifiers[6];
static uint64_t c_bind[C_COUNT],c_raw,c_block_pad,c_capture;
static unsigned c_previous,c_nav_previous;
static int c_context=-1,c_inventory_pending,c_inventory_used;
static SDL_Gamepad *c_pad;
static void home_menu_text(const char *,int,int);
static void home_menu_panel(int,int,int);
static void c_save(void){
 char dir[MAX_PATH];strcpy(dir,tr3_config_path);
 for(char *at=dir;*at;at++)if((*at=='/' || *at=='\\') && at>dir+2){char separator=*at;*at=0;CreateDirectoryA(dir,NULL);*at=separator;}
 char key[24],value[40];
 for(int i=0;i<C_COUNT;i++){
  snprintf(key,sizeof key,"Key%d",i);snprintf(value,sizeof value,"%d",c_keys[i]);WritePrivateProfileStringA("Original Controls",key,value,tr3_config_path);
  snprintf(key,sizeof key,"Pad%d",i);snprintf(value,sizeof value,"%llu",(unsigned long long)c_bind[i]);WritePrivateProfileStringA("Original Controls",key,value,tr3_config_path);
 }
 WritePrivateProfileStringA("Original Controls","Device",c_device?"1":"0",tr3_config_path);
 WritePrivateProfileStringA("Original Controls","Vibration",c_vibration?"1":"0",tr3_config_path);
}
static void c_load(void){
 c_device=GetPrivateProfileIntA("Original Controls","Device",0,tr3_config_path)==1;
 c_vibration=GetPrivateProfileIntA("Original Controls","Vibration",1,tr3_config_path)!=0;
 uint64_t allowed=(C_BIT(C_RT+1)-1)&~(C_BIT(SDL_GAMEPAD_BUTTON_LEFT_STICK)|C_BIT(SDL_GAMEPAD_BUTTON_RIGHT_STICK));
 for(int i=0;i<C_COUNT;i++){
  char key[24],value[40],fallback[40];snprintf(key,sizeof key,"Key%d",i);
  c_keys[i]=(int)GetPrivateProfileIntA("Original Controls",key,c_defaults[i],tr3_config_path);
  if(c_keys[i]<-1 || c_keys[i]>255)c_keys[i]=c_defaults[i];
  snprintf(key,sizeof key,"Pad%d",i);snprintf(fallback,sizeof fallback,"%llu",(unsigned long long)c_pad_defaults[i]);
  GetPrivateProfileStringA("Original Controls",key,fallback,value,sizeof value,tr3_config_path);
  char *end;uint64_t binding=strtoull(value,&end,10);c_bind[i]=*end || (binding&~allowed)?c_pad_defaults[i]:binding;
 }
 c_screen=c_wait=c_paused=c_age=0;
}
static void c_block_all(void){memcpy(c_block,c_down,sizeof c_block);c_block_pad|=c_raw;c_previous=c_nav_previous=0;c_inventory_pending=c_inventory_used=0;}
static void c_bind_key(int action,int key){
 for(int i=0;i<C_COUNT;i++)if(i!=action && key>=0 && c_keys[i]==key)c_keys[i]=c_keys[action];
 c_keys[action]=key;
}
static void c_bind_pad(int action,uint64_t binding){
 for(int i=0;i<C_COUNT;i++)if(i!=action && binding && c_bind[i]==binding)c_bind[i]=c_bind[action];
 c_bind[action]=binding;
}
void tr3_controls_key(int key,unsigned info,int down){
 unsigned scan=(info>>16)&255,ext=(info>>24)&1;
 if(!ext){switch(scan){case 0x52:key=VK_NUMPAD0;break;case 0x53:key=VK_DECIMAL;break;case 0x47:key=VK_NUMPAD7;break;case 0x48:key=VK_NUMPAD8;break;case 0x49:key=VK_NUMPAD9;break;case 0x4b:key=VK_NUMPAD4;break;case 0x4c:key=VK_NUMPAD5;break;case 0x4d:key=VK_NUMPAD6;break;case 0x4f:key=VK_NUMPAD1;break;case 0x50:key=VK_NUMPAD2;break;case 0x51:key=VK_NUMPAD3;break;}}
 if(key<0 || key>255)return;
 if(down && (info&(1u<<30)) && !c_down[key])return;
 if(scan && (key==VK_SHIFT || key==VK_CONTROL || key==VK_MENU)){int base=key==VK_SHIFT?0:key==VK_CONTROL?2:4;int side=key==VK_SHIFT?scan==0x36:ext!=0;c_modifiers[base+side]=(unsigned char)down;down=c_modifiers[base] || c_modifiers[base+1];}
 int edge=down && !c_down[key];c_down[key]=(unsigned char)down;if(!down)c_block[key]=0;
 if(edge && !c_wait && !c_screen && !sound_screen && !detail_screen && !c_paused && !save_screen && home_phase==HOME_PLAY && (key==VK_F5 || key==VK_F6)){save_open(key==VK_F5);return;}
 if(c_wait && edge){
  if(key==VK_ESCAPE)c_wait=0;
  else if(key==VK_BACK){if(c_device)c_bind_pad(c_row-1,0);else c_bind_key(c_row-1,-1);c_save();c_wait=0;}
  else if(!c_device){c_bind_key(c_row-1,key);c_save();c_wait=0;}
  c_block_all();
 }
}
static unsigned c_actions(uint64_t pad,int menu){
 unsigned actions=0;
 for(int i=0;i<C_COUNT;i++)if((!(menu && (i<4 || i==C_DRAW)) && c_keys[i]>=0 && c_down[c_keys[i]] && !c_block[c_keys[i]]) || (c_bind[i] && (pad&c_bind[i])==c_bind[i]))actions|=1u<<i;
 /* A chord consumes its component pad bindings; keyboard remains independent. */
 for(int i=0;i<C_COUNT;i++)if(c_bind[i] && (c_bind[i]&(c_bind[i]-1)) && (pad&c_bind[i])==c_bind[i])
  for(int j=0;j<C_COUNT;j++)if(j!=i && c_bind[j] && c_bind[j]!=c_bind[i] && (c_bind[i]&c_bind[j])==c_bind[j] && !(c_keys[j]>=0 && c_down[c_keys[j]] && !c_block[c_keys[j]]))actions&=~(1u<<j);
 return actions;
}
static uint64_t c_read(SDL_Gamepad *pad){
 uint64_t raw=0;for(int i=0;i<SDL_GAMEPAD_BUTTON_COUNT;i++)if(i!=SDL_GAMEPAD_BUTTON_LEFT_STICK && i!=SDL_GAMEPAD_BUTTON_RIGHT_STICK && SDL_GetGamepadButton(pad,(SDL_GamepadButton)i))raw|=C_BIT(i);
 if(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFT_TRIGGER)>8192)raw|=C_BIT(C_LT);
 if(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>8192)raw|=C_BIT(C_RT);
 return raw;
}
void tr3_controls_close(void){if(c_pad){SDL_RumbleGamepad(c_pad,0,0,0);SDL_CloseGamepad(c_pad);c_pad=NULL;}memset(c_modifiers,0,sizeof c_modifiers);memset(c_down,0,sizeof c_down);memset(c_block,0,sizeof c_block);c_raw=c_block_pad=0;c_context=-1;}
unsigned tr3_controls_poll(int focused,unsigned *held){
 SDL_Event event;while(SDL_PollEvent(&event)){} SDL_UpdateGamepads();
 if(c_pad && !SDL_GamepadConnected(c_pad)){SDL_CloseGamepad(c_pad);c_pad=NULL;c_raw=0;if(home_phase==HOME_PLAY)c_paused=1;}
 if(!c_pad){int count=0;SDL_JoystickID *ids=SDL_GetGamepads(&count);for(int i=0;i<count;i++){SDL_Gamepad *p=SDL_OpenGamepad(ids[i]);if(p && c_read(p)){c_pad=p;break;}if(p)SDL_CloseGamepad(p);}SDL_free(ids);}
 c_raw=c_pad?c_read(c_pad):0;c_block_pad&=c_raw;
 int context=home_phase*64+detail_screen*32+sound_screen*16+c_screen*8+c_paused*4+save_screen;
 if(!focused){memset(c_modifiers,0,sizeof c_modifiers);memset(c_down,0,sizeof c_down);c_block_all();if(c_pad)SDL_RumbleGamepad(c_pad,0,0,0);*held=0;return 0;}
 if(context!=c_context){c_block_all();c_context=context;if(c_pad)SDL_RumbleGamepad(c_pad,0,0,0);}
 if(c_wait){
  uint64_t raw=c_raw&~c_block_pad;
  if(c_device){c_capture|=raw;if(c_capture && !raw){c_bind_pad(c_row-1,c_capture);c_capture=0;c_wait=0;c_save();c_block_all();}}
  *held=0;return 0;
 }
 int playing=!save_screen && (home_phase==HOME_PLAY || home_phase==HOME_LOAD_FADE_OUT);
 int movie=home_phase==HOME_STARTUP || home_phase==HOME_END_MOVIE || home_phase==HOME_LEVEL_MOVIE;
 unsigned actions=c_actions(c_raw&~c_block_pad,!playing && !movie),edge=actions&~c_previous;c_previous=actions;
 if(movie){
  *held=0;unsigned input=actions?1u:0u;
  if((actions&(1u<<C_INVENTORY)) || (c_down[VK_ESCAPE] && !c_block[VK_ESCAPE]))input|=2;
  return input;
 }
 if(playing && (edge&(1u<<C_PAUSE))){c_paused=!c_paused;c_block_all();*held=0;return 0;}
 if(c_paused){if(edge&(1u<<C_INVENTORY)){c_paused=0;c_block_all();}*held=0;return 0;}
 unsigned nav=0;if(actions&(1u<<C_FORWARD))nav|=16;if(actions&(1u<<C_BACK))nav|=32;
 if(actions&(1u<<C_LEFT))nav|=TOMB_RING_LEFT;if(actions&(1u<<C_RIGHT))nav|=TOMB_RING_RIGHT;
 if(actions&(1u<<C_ACTION))nav|=TOMB_RING_SELECT;
 if(!playing && (actions&((1u<<C_DRAW)|(1u<<C_INVENTORY))))nav|=TOMB_RING_BACK;
 /* Enter/Escape are UI navigation only, never fallback gameplay actions. */
 if(!playing && c_down[VK_RETURN] && !c_block[VK_RETURN])nav|=TOMB_RING_SELECT;
 if(!playing && c_down[VK_ESCAPE] && !c_block[VK_ESCAPE])nav|=TOMB_RING_BACK;
 if(!playing){
  static const int keys[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_NUMPAD8,VK_NUMPAD2,VK_NUMPAD4,VK_NUMPAD6,VK_DECIMAL};
  static const unsigned bits[]={16,32,TOMB_RING_LEFT,TOMB_RING_RIGHT,16,32,TOMB_RING_LEFT,TOMB_RING_RIGHT,TOMB_RING_BACK};
  for(unsigned i=0;i<sizeof keys/sizeof *keys;i++)if(c_down[keys[i]] && !c_block[keys[i]])nav|=bits[i];
 }
 unsigned result=nav&~c_nav_previous;c_nav_previous=nav;
 if(playing){
  result=0;
  /* Defer pad inventory until release so Select+R1 can form a flare chord. */
  uint64_t inventory=c_bind[C_INVENTORY];int pad_inventory=inventory && ((c_raw&~c_block_pad)&inventory)==inventory;
  if(pad_inventory)c_inventory_pending=1;
  if(c_inventory_pending && (actions&(1u<<C_FLARE)))c_inventory_used=1;
  if(c_inventory_pending && !pad_inventory){if(!c_inventory_used)result|=TOMB_RING_BACK;c_inventory_pending=c_inventory_used=0;}
  if(c_keys[C_INVENTORY]>=0 && c_down[c_keys[C_INVENTORY]] && (edge&(1u<<C_INVENTORY)))result|=TOMB_RING_BACK;
 }
 *held=0;for(int i=0;i<C_COUNT;i++)if(actions&(1u<<i))*held|=c_bits[i];
 *held&=~(32u|TR3_FLARE);if(edge&(1u<<C_DRAW))*held|=32;if(edge&(1u<<C_FLARE))*held|=TR3_FLARE;
 return result;
}
static void c_open(void){c_screen=1;c_row=c_age=c_wait=0;c_block_all();}
static void c_tick(unsigned buttons){
 if(c_age<16){c_age++;if(home_phase>=HOME_PLAY)inventory_select_age=c_age;return;}
 if(c_wait)return;
 if(buttons&TOMB_RING_BACK){c_screen=0;menu_return(1,HOME_OPTIONS);c_block_all();return;}
 int last=C_COUNT+1+c_device;
 if(buttons&16)c_row=(c_row+last)%(last+1);
 if(buttons&32)c_row=(c_row+1)%(last+1);
 if(!(buttons&(TOMB_RING_SELECT|TOMB_RING_LEFT|TOMB_RING_RIGHT)))return;
 if(c_row==0){c_device=!c_device;c_save();}
 else if(c_device && c_row==C_COUNT+1){c_vibration=!c_vibration;c_save();if(c_pad)SDL_RumbleGamepad(c_pad,0,0,0);}
 else if(c_row==last){if(c_device)memcpy(c_bind,c_pad_defaults,sizeof c_bind);else memcpy(c_keys,c_defaults,sizeof c_keys);c_save();c_block_all();}
 else if(buttons&TOMB_RING_SELECT){c_wait=1;c_capture=0;c_block_all();}
}
static void c_pad_label(uint64_t binding,char out[128]){
 out[0]=0;int type=c_pad?SDL_GetGamepadType(c_pad):SDL_GAMEPAD_TYPE_UNKNOWN;
 int ps=type==SDL_GAMEPAD_TYPE_PS3 || type==SDL_GAMEPAD_TYPE_PS4 || type==SDL_GAMEPAD_TYPE_PS5;
 for(int i=0;i<=C_RT;i++)if(binding&C_BIT(i)){
  const char *name="Extra";switch(i){
  case SDL_GAMEPAD_BUTTON_SOUTH:name=ps?"Cross":"A";break;case SDL_GAMEPAD_BUTTON_EAST:name=ps?"Circle":"B";break;
  case SDL_GAMEPAD_BUTTON_WEST:name=ps?"Square":"X";break;case SDL_GAMEPAD_BUTTON_NORTH:name=ps?"Triangle":"Y";break;
  case SDL_GAMEPAD_BUTTON_BACK:name=ps?(type==SDL_GAMEPAD_TYPE_PS5?"Create":type==SDL_GAMEPAD_TYPE_PS4?"Share":"Select"):"View";break;
  case SDL_GAMEPAD_BUTTON_START:name=ps?"Options":"Menu";break;
  case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:name=ps?"L1":"LB";break;case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:name=ps?"R1":"RB";break;
  case C_LT:name=ps?"L2":"LT";break;case C_RT:name=ps?"R2":"RT";break;
  case SDL_GAMEPAD_BUTTON_DPAD_UP:name="D-pad Up";break;case SDL_GAMEPAD_BUTTON_DPAD_DOWN:name="D-pad Down";break;
  case SDL_GAMEPAD_BUTTON_DPAD_LEFT:name="D-pad Left";break;case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:name="D-pad Right";break;
  }
  size_t n=strlen(out);snprintf(out+n,128-n,"%s%s",n?" with ":"",name);
 }
 if(!out[0])strcpy(out,"Unassigned");
}
static void c_text_at(int x,int y,const char *text,int colour){
 glPushMatrix();glTranslated(x-320+tr3_menu_text_width(text)/2,0,0);home_menu_text(text,y,colour);glPopMatrix();
}
static void c_draw(void){
 /* Same two-column, eleven-row requester as TR1B/TR2B. */
 home_menu_panel(400,290,110);home_menu_text("Original",118,0);
 int first=c_row>10?c_row-10:0,last=C_COUNT+1+c_device;
 for(int j=0;j<11 && first+j<=last;j++){
  int row=first+j;char value[128];const char *name;
  if(row==0){name="Controller";snprintf(value,sizeof value,"%s",c_device?"Gamepad":"Keyboard");}
  else if(row==last){name="Restore Defaults";snprintf(value,sizeof value,"%s",c_device?"Gamepad":"Keyboard");}
  else if(c_device && row==C_COUNT+1){name="Vibration";snprintf(value,sizeof value,"%s",c_vibration?"On":"Off");}
  else{
   name=c_names[row-1];
   if(c_wait && row==c_row)strcpy(value,"?");
   else if(c_device)c_pad_label(c_bind[row-1],value);
   else if(c_keys[row-1]<0)strcpy(value,"Unassigned");
   else {int key=c_keys[row-1];unsigned scan=MapVirtualKeyA((UINT)key,MAPVK_VK_TO_VSC);if(key==VK_UP || key==VK_DOWN || key==VK_LEFT || key==VK_RIGHT || key==VK_END || key==VK_INSERT || key==VK_DELETE || key==VK_PRIOR || key==VK_NEXT || key==VK_HOME)scan|=0x100;if(!GetKeyNameTextA((LONG)(scan<<16),value,sizeof value))snprintf(value,sizeof value,"Key %d",key);}
  }
  c_text_at(145,146+j*19,name,0);c_text_at(365,146+j*19,value,row==c_row?1:0);
 }
 if(first>0)home_menu_text("[",132,0);
 if(first+11<=last)home_menu_text("]",356,0);
 if(c_wait)home_menu_text("Press a control - Escape cancels",377,0);
}
