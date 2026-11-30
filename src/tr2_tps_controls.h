/* TPS bindings remain independent of Original bindings and gameplay mode. */
static int controls_mode,selected_mode,launch_mode;
static const int tps_key_defaults[14]={'W','S','A','D',0,0,VK_SHIFT,VK_SPACE,VK_LBUTTON,VK_RBUTTON,'F',0,0,'Q'};
static const int tps_key_rows[]={0,1,2,3,6,7,8,9,10,13};
static const int tps_pad_defaults[14]={SDL_GAMEPAD_BUTTON_DPAD_UP,SDL_GAMEPAD_BUTTON_DPAD_DOWN,SDL_GAMEPAD_BUTTON_DPAD_LEFT,SDL_GAMEPAD_BUTTON_DPAD_RIGHT,-1,SDL_GAMEPAD_BUTTON_WEST,SDL_GAMEPAD_BUTTON_SOUTH,TR2_PAD_RT,TR2_PAD_LT,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,-1,SDL_GAMEPAD_BUTTON_NORTH,SDL_GAMEPAD_BUTTON_BACK,SDL_GAMEPAD_BUTTON_START};
static const int tps_pad_rows[]={0,1,2,3,5,6,7,11,8,9,12,13};
static int tps_keys[14],tps_pad_keys[14],tps_layout,tps_aim[2]={0,1},tps_vibration=1,tps_sensitivity=50,tps_invert,tps_move_deadzone=18,tps_look_deadzone=15,tps_device;
static double tps_move_x,tps_move_z;
static int tps_stick_blocked;
static Uint64 tps_pad_time;
static int tps_match(int action,int key){return tps_keys[action]>0 && tps_keys[action]==key;}
static int game_match(int action,int key){return home_session && tr2_shooter.mode?tps_match(action,key):control_matches(action,key);}
static int tps_pad_action(uint64_t buttons,int action){return tps_pad_keys[action]>=0 && (buttons&(UINT64_C(1)<<tps_pad_keys[action]))!=0;}
static int game_pad_action(uint64_t buttons,int action){return home_session && tr2_shooter.mode?tps_pad_action(buttons,action):control_pad_action(buttons,action);}
static int tps_rows(void){return tps_layout?19:12;}
static void tps_bind(int action,int code,int pad){
 int *keys=pad?tps_pad_keys:tps_keys;for(int i=0;i<14;i++)if(i!=action && keys[i]==code)keys[i]=keys[action];keys[action]=code;
}
static void tps_settings(int write){
 const char *section="TPS Controls";char key[32],value[32];
 int *settings[]={&tps_layout,&tps_aim[0],&tps_aim[1],&tps_vibration,&tps_sensitivity,&tps_invert,&tps_move_deadzone,&tps_look_deadzone};
 const char *names[]={"Device","KeyboardAim","GamepadAim","Vibration","Sensitivity","Invert","MoveDeadzone","LookDeadzone"};
 const int defaults[]={0,0,1,1,50,0,18,15};
 for(int i=0;i<8;i++){
  if(write){snprintf(value,sizeof value,"%d",*settings[i]);WritePrivateProfileStringA(section,names[i],value,config_path);}
  else{int n=GetPrivateProfileIntA(section,names[i],defaults[i],config_path);*settings[i]=clamp(n,0,(i==4 || i>=6)?100:1);}
 }
 for(int pad=0;pad<2;pad++)for(int i=0;i<14;i++){
  int *keys=pad?tps_pad_keys:tps_keys;const int *defaults_keys=pad?tps_pad_defaults:tps_key_defaults;
  snprintf(key,sizeof key,"%s%d",pad?"Pad":"Key",i);
  if(write){snprintf(value,sizeof value,"%d",keys[i]);WritePrivateProfileStringA(section,key,value,config_path);}
  else{int n=GetPrivateProfileIntA(section,key,defaults_keys[i],config_path);keys[i]=pad?(n>=-1 && n<TR2_PAD_CODES?n:defaults_keys[i]):(n==0 || control_valid(n)?n:defaults_keys[i]);}
 }
}
static double tps_axis(int axis,int deadzone){
 if(!control_pad)return 0;double x=SDL_GetGamepadAxis(control_pad,(SDL_GamepadAxis)axis)/32767.0,d=deadzone/100.0;
 return fabs(x)<=d || d>=1?0:(x>0?1:-1)*fmin(1,(fabs(x)-d)/(1-d));
}
static void tps_controller_frame(int active){
 Uint64 now=SDL_GetTicks();double dt=tps_pad_time?fmin(.1,(now-tps_pad_time)/1000.0):0;tps_pad_time=now;
 double x=tps_axis(SDL_GAMEPAD_AXIS_LEFTX,tps_move_deadzone),z=-tps_axis(SDL_GAMEPAD_AXIS_LEFTY,tps_move_deadzone),rx=tps_axis(SDL_GAMEPAD_AXIS_RIGHTX,tps_look_deadzone),ry=tps_axis(SDL_GAMEPAD_AXIS_RIGHTY,tps_look_deadzone);
 if(!active){tps_stick_blocked=1;tps_move_x=tps_move_z=0;tr2_tps_stick(0,0,tps_aim[tps_device]);return;}
 if(tps_stick_blocked){if(x || z || rx || ry)return;tps_stick_blocked=0;}
 tps_move_x=x;tps_move_z=z;
 if(rx || ry){tps_device=1;tr2_tps_mouse(rx*dt*(150.0*65536/360/24)*tps_sensitivity/50,ry*dt*(150.0*65536/360/24)*tps_sensitivity/50*(tps_invert?-1:1));}
 if(tps_pad_action(control_pad_held,TR2_PAD_DRAW))tps_device=1;
 tr2_tps_stick(x,z,tps_aim[tps_device]);
}
static uint32_t tps_input(void){
 const uint32_t keybits[]={TR2_FORWARD,TR2_BACK,TR2_LEFT,TR2_RIGHT,0,0,TR2_WALK,TR2_JUMP,TR2_ACTION,TR2_TPS_AIM,0x80000,0,0,0};
 const uint32_t padbits[]={TR2_FORWARD,TR2_BACK,TR2_LEFT,TR2_RIGHT,0,TR2_WALK,TR2_JUMP,TR2_ACTION,TR2_TPS_AIM,0x80000,0,TR2_ACTION,0,0};
 uint32_t in=0;for(int i=0;i<14;i++){
  if(tps_keys[i]>0 && home_keys[tps_keys[i]])in|=keybits[i];
  if(tps_pad_action(control_pad_held,i))in|=padbits[i];
 }
 if(home_keys[tps_keys[9]])tps_device=0;
 tr2_tps_stick(tps_move_x,tps_move_z,tps_aim[tps_device]);
 if(tr2_level_world()->vehicle>=0){
  /* Physical triggers drive; X/Square boosts/fires. Keyboard keeps WASD. */
  in=0;for(int i=0;i<14;i++)if(tps_keys[i]>0 && home_keys[tps_keys[i]])in|=keybits[i];
  in&=~(TR2_TPS_AIM|TR2_WALK);
  if(control_pad_held&(UINT64_C(1)<<TR2_PAD_RT))in|=TR2_FORWARD;
  if(control_pad_held&(UINT64_C(1)<<TR2_PAD_LT))in|=TR2_BACK;
  if(control_pad_held&(UINT64_C(1)<<SDL_GAMEPAD_BUTTON_WEST))in|=TR2_ACTION;
  if(tps_pad_action(control_pad_held,TR2_PAD_JUMP))in|=TR2_JUMP;
  if(tps_move_x<-.1 || tps_pad_action(control_pad_held,TR2_PAD_LEFT))in|=TR2_LEFT;
  if(tps_move_x>.1 || tps_pad_action(control_pad_held,TR2_PAD_RIGHT))in|=TR2_RIGHT;
 }
 return in;
}
