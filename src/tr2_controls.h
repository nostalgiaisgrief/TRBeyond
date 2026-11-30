/* Original-mode controller profile. One binding set per device; selecting
   a device in the menu changes the editor, not which device can be used. */
#include <SDL3/SDL.h>
enum { TR2_PAD_FORWARD,TR2_PAD_BACK,TR2_PAD_LEFT,TR2_PAD_RIGHT,TR2_PAD_STEP,
 TR2_PAD_WALK,TR2_PAD_JUMP,TR2_PAD_ACTION,TR2_PAD_DRAW,TR2_PAD_FLARE,
 TR2_PAD_LOOK,TR2_PAD_ROLL,TR2_PAD_INVENTORY,TR2_PAD_PAUSE,TR2_PAD_ACTIONS,
 TR2_PAD_LT=SDL_GAMEPAD_BUTTON_COUNT,TR2_PAD_RT,TR2_PAD_CODES };
static const char *const control_pad_names[]={"Run","Back","Left","Right","Sidestep","Walk","Jump","Action","Draw Weapon","Flare","Look","Roll","Inventory","Pause"};
static const int control_pad_defaults[]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,
 SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,TR2_PAD_RT,
 SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,SDL_GAMEPAD_BUTTON_WEST,SDL_GAMEPAD_BUTTON_SOUTH,
 SDL_GAMEPAD_BUTTON_NORTH,TR2_PAD_LT,SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
 SDL_GAMEPAD_BUTTON_EAST,SDL_GAMEPAD_BUTTON_BACK,SDL_GAMEPAD_BUTTON_START};
static int control_pad_keys[TR2_PAD_ACTIONS],control_vibration=1;
static SDL_Gamepad *control_pad;
static uint64_t control_pad_held,control_pad_raw,control_pad_blocked;
static int control_pad_context=-1;
static unsigned control_pad_repeat;
static Uint64 control_pad_repeat_at;
static int control_rows(void){return 15+(control_layout!=0);}
static int control_pad_action(uint64_t buttons,int action){return (buttons&(UINT64_C(1)<<control_pad_keys[action]))!=0;}
static void control_pad_silence(void){if(control_pad)SDL_RumbleGamepad(control_pad,0,0,0);}
static void control_pad_close(void){control_pad_silence();if(control_pad)SDL_CloseGamepad(control_pad);control_pad=NULL;control_pad_held=control_pad_raw=control_pad_blocked=0;control_pad_context=-1;}
static void control_pad_bind(int action,int code){
 for(int i=0;i<TR2_PAD_ACTIONS;i++)if(i!=action && control_pad_keys[i]==code)control_pad_keys[i]=control_pad_keys[action];
 control_pad_keys[action]=code;control_pad_blocked|=control_pad_raw;control_pad_held=0;
}
static void control_settings(int write){
 /* A new section deliberately ignores the old simultaneous Default/User sets. */
 const char *section="Original Controls";char key[32],value[32];
 if(write){
  snprintf(value,sizeof value,"%d",control_layout);WritePrivateProfileStringA(section,"Device",value,config_path);
  snprintf(value,sizeof value,"%d",control_vibration);WritePrivateProfileStringA(section,"Vibration",value,config_path);
 }else{
  control_layout=GetPrivateProfileIntA(section,"Device",0,config_path)==1;
  control_vibration=GetPrivateProfileIntA(section,"Vibration",1,config_path)!=0;
 }
 int valid=1,pad_valid=1;
 for(int i=0;i<14;i++){
  snprintf(key,sizeof key,"Key%d",i);
  if(write){snprintf(value,sizeof value,"%d",control_keys[i]);WritePrivateProfileStringA(section,key,value,config_path);}
  else{control_keys[i]=GetPrivateProfileIntA(section,key,control_defaults[i],config_path);if(!control_valid(control_keys[i]))valid=0;for(int j=0;j<i;j++)if(control_keys[j]==control_keys[i])valid=0;}
  snprintf(key,sizeof key,"Pad%d",i);
  if(write){snprintf(value,sizeof value,"%d",control_pad_keys[i]);WritePrivateProfileStringA(section,key,value,config_path);}
  else{control_pad_keys[i]=GetPrivateProfileIntA(section,key,control_pad_defaults[i],config_path);if(control_pad_keys[i]<0 || control_pad_keys[i]>=TR2_PAD_CODES)pad_valid=0;for(int j=0;j<i;j++)if(control_pad_keys[j]==control_pad_keys[i])pad_valid=0;}
 }
 if(!valid)memcpy(control_keys,control_defaults,sizeof control_keys);
 if(!pad_valid)memcpy(control_pad_keys,control_pad_defaults,sizeof control_pad_keys);
}
static void control_pad_label(int code,char text[48]){
 SDL_GamepadType type=control_pad?SDL_GetGamepadType(control_pad):SDL_GAMEPAD_TYPE_UNKNOWN;
 int ps=type==SDL_GAMEPAD_TYPE_PS3 || type==SDL_GAMEPAD_TYPE_PS4 || type==SDL_GAMEPAD_TYPE_PS5;
 const char *name=NULL;
 if(code>=0 && code<4){static const char *const xbox[]={"A","B","X","Y"},*const sony[]={"Cross","Circle","Square","Triangle"};name=ps?sony[code]:xbox[code];}
 else switch(code){
 case SDL_GAMEPAD_BUTTON_DPAD_UP:name="D-pad Up";break;case SDL_GAMEPAD_BUTTON_DPAD_DOWN:name="D-pad Down";break;
 case SDL_GAMEPAD_BUTTON_DPAD_LEFT:name="D-pad Left";break;case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:name="D-pad Right";break;
 case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:name=ps?"L1":"LB";break;case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:name=ps?"R1":"RB";break;
 case TR2_PAD_LT:name=ps?"L2":"LT";break;case TR2_PAD_RT:name=ps?"R2":"RT";break;
 case SDL_GAMEPAD_BUTTON_BACK:name=ps?(type==SDL_GAMEPAD_TYPE_PS3?"Select":type==SDL_GAMEPAD_TYPE_PS5?"Create":"Share"):"View / Back";break;
 case SDL_GAMEPAD_BUTTON_START:name=ps?(type==SDL_GAMEPAD_TYPE_PS3?"Start":"Options"):"Menu / Start";break;
 case SDL_GAMEPAD_BUTTON_LEFT_STICK:name=ps?"L3":"Left Stick Press";break;case SDL_GAMEPAD_BUTTON_RIGHT_STICK:name=ps?"R3":"Right Stick Press";break;
 default:break;
 }
 if(name)snprintf(text,48,"%s",name);else snprintf(text,48,"Button %d",code);
}
static uint64_t control_pad_read(SDL_Gamepad *pad){
 uint64_t raw=0;for(int i=0;i<SDL_GAMEPAD_BUTTON_COUNT;i++)if(SDL_GetGamepadButton(pad,(SDL_GamepadButton)i))raw|=UINT64_C(1)<<i;
 if(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFT_TRIGGER)>8192)raw|=UINT64_C(1)<<TR2_PAD_LT;
 if(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)>8192)raw|=UINT64_C(1)<<TR2_PAD_RT;
 return raw;
}
static uint64_t control_pad_poll(int focused,int context){
 SDL_Event event;while(SDL_PollEvent(&event)){} /* Pump hotplug and drain device events. */
 SDL_UpdateGamepads();
 if(control_pad && !SDL_GamepadConnected(control_pad)){
  control_pad_close();if(home_playing)game_paused=1;
 }
 if(!control_pad){
  int count=0;SDL_JoystickID *ids=SDL_GetGamepads(&count);
  for(int i=0;i<count;i++){
   SDL_Gamepad *candidate=SDL_OpenGamepad(ids[i]);if(!candidate)continue;
   if(control_pad_read(candidate) || (tr2_shooter.mode && (abs(SDL_GetGamepadAxis(candidate,SDL_GAMEPAD_AXIS_LEFTX))>8192 || abs(SDL_GetGamepadAxis(candidate,SDL_GAMEPAD_AXIS_LEFTY))>8192 || abs(SDL_GetGamepadAxis(candidate,SDL_GAMEPAD_AXIS_RIGHTX))>8192 || abs(SDL_GetGamepadAxis(candidate,SDL_GAMEPAD_AXIS_RIGHTY))>8192))){control_pad=candidate;break;}SDL_CloseGamepad(candidate);
  }SDL_free(ids);
 }
 uint64_t raw=control_pad?control_pad_read(control_pad):0,pressed=raw&~control_pad_raw;control_pad_raw=raw;
 if(!focused || context!=control_pad_context){control_pad_blocked|=raw;control_pad_repeat=0;control_pad_context=context;control_pad_silence();}
 control_pad_blocked&=raw;control_pad_held=focused?raw&~control_pad_blocked:0;
 return focused?pressed&~control_pad_blocked:0;
}
static uint32_t control_pad_input(void){
 static const uint32_t bits[]={TR2_FORWARD,TR2_BACK,TR2_LEFT,TR2_RIGHT,0,TR2_WALK,TR2_JUMP,TR2_ACTION,32,0x80000,TR2_LOOK,TR2_ROLL,0,0};
 uint32_t input=0;for(int i=0;i<TR2_PAD_ACTIONS;i++)if(control_pad_action(control_pad_held,i))input|=bits[i];
 if(control_pad_action(control_pad_held,TR2_PAD_STEP)){
  if(input&TR2_LEFT)input=(input&~TR2_LEFT)|TR2_STEP_LEFT;
  if(input&TR2_RIGHT)input=(input&~TR2_RIGHT)|TR2_STEP_RIGHT;
 }
 return input;
}
