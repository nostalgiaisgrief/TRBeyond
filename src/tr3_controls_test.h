/* Runs through the production input/editor paths in a hidden GL window. */
int tr3_controls_test(int w,int h){
 char saved_path[MAX_PATH],temp[MAX_PATH];strcpy(saved_path,tr3_config_path);
 if(!GetTempPathA(sizeof temp,temp) || !GetTempFileNameA(temp,"trc",0,tr3_config_path))return 0;
 int ok=1;unsigned held=0,nav=0;
 #define CHECK_C(condition) do{if(!(condition)){fprintf(stderr,"TR3 controls failed line %d: %s\n",__LINE__,#condition);ok=0;goto done;}}while(0)
 c_load();tr3_controls_close();
 CHECK_C(SDL_InitSubSystem(SDL_INIT_GAMEPAD));
 SDL_VirtualJoystickDesc desc;SDL_INIT_INTERFACE(&desc);desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=SDL_GAMEPAD_AXIS_COUNT;desc.nbuttons=SDL_GAMEPAD_BUTTON_COUNT;desc.axis_mask=(1u<<SDL_GAMEPAD_AXIS_COUNT)-1;desc.button_mask=(1u<<SDL_GAMEPAD_BUTTON_COUNT)-1;desc.name="TR3 controls test";
 SDL_JoystickID id=SDL_AttachVirtualJoystick(&desc);SDL_Joystick *joystick=id?SDL_OpenJoystick(id):NULL;
 CHECK_C(joystick!=NULL);c_pad=SDL_OpenGamepad(id);CHECK_C(c_pad!=NULL);
 /* Fixed UI keys survive gameplay rebinding, without adding gameplay aliases. */
 home_phase=HOME_TITLE;tr3_controls_poll(1,&held);c_bind_key(C_FORWARD,'W');
 {const int keys[]={VK_UP,VK_DOWN,VK_LEFT,VK_RIGHT,VK_NUMPAD8,VK_NUMPAD2,VK_NUMPAD4,VK_NUMPAD6,VK_RETURN,VK_ESCAPE,VK_DECIMAL,VK_CONTROL,'W',VK_SPACE};
  const unsigned bits[]={16,32,TOMB_RING_LEFT,TOMB_RING_RIGHT,16,32,TOMB_RING_LEFT,TOMB_RING_RIGHT,TOMB_RING_SELECT,TOMB_RING_BACK,TOMB_RING_BACK,TOMB_RING_SELECT,0,0};
  for(unsigned i=0;i<sizeof keys/sizeof *keys;i++){tr3_controls_key(keys[i],0,1);nav=tr3_controls_poll(1,&held);CHECK_C(nav==bits[i]);CHECK_C(!tr3_controls_poll(1,&held));tr3_controls_key(keys[i],0,0);tr3_controls_poll(1,&held);}
 }
 {const int phases[]={HOME_STARTUP,HOME_LEVEL_MOVIE,HOME_END_MOVIE};
  for(unsigned i=0;i<sizeof phases/sizeof *phases;i++){home_phase=phases[i];tr3_controls_poll(1,&held);tr3_controls_key(VK_ESCAPE,0,1);CHECK_C((tr3_controls_poll(1,&held)&2)&&!held);tr3_controls_key(VK_ESCAPE,0,0);tr3_controls_poll(1,&held);}
 }
 c_bind_key(C_FORWARD,VK_UP);
 home_phase=HOME_LEVEL_MOVIE;CHECK_C(startup_open_movie(START_SAIL));tr3_controls_poll(1,&held);
 tr3_controls_key(VK_ESCAPE,0,1);tr3_title_tick(tr3_controls_poll(1,&held));
 CHECK_C(home_phase==HOME_LOAD_FADE_IN && !startup_movie && !startup_audio);
 tr3_controls_key(VK_ESCAPE,0,0);tr3_controls_poll(1,&held);
 home_phase=HOME_PLAY;tr3_controls_poll(1,&held);
 tr3_controls_key(VK_UP,0,1);SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,true);
 tr3_controls_poll(1,&held);CHECK_C((held&(TR3_FORWARD|TR3_ACTION))==(TR3_FORWARD|TR3_ACTION));
 tr3_controls_key(VK_UP,0,0);SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_SOUTH,false);tr3_controls_poll(1,&held);
 c_bind_key(C_FORWARD,'W');tr3_controls_key(VK_UP,0,1);tr3_controls_poll(1,&held);CHECK_C(!(held&TR3_FORWARD));tr3_controls_key(VK_UP,0,0);
 tr3_controls_key('W',0,1);tr3_controls_poll(1,&held);CHECK_C(held&TR3_FORWARD);tr3_controls_key('W',0,0);
 tr3_controls_key(VK_INSERT,0x520000,1);tr3_controls_poll(1,&held);CHECK_C(held&TR3_LOOK);tr3_controls_key(VK_INSERT,0x520000,0);
 tr3_controls_key(VK_INSERT,0x1520000,1);tr3_controls_poll(1,&held);CHECK_C(!(held&TR3_LOOK));tr3_controls_key(VK_INSERT,0x1520000,0);
 tr3_controls_key(VK_SHIFT,0x2a0000,1);tr3_controls_key(VK_SHIFT,0x360000,1);tr3_controls_key(VK_SHIFT,0x2a0000,0);tr3_controls_poll(1,&held);CHECK_C(held&TR3_WALK);tr3_controls_key(VK_SHIFT,0x360000,0);
 SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFTX,32767);SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_RIGHTY,-32768);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_LEFT_STICK,true);SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_STICK,true);
 tr3_controls_poll(1,&held);CHECK_C(!held);
 SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFT_TRIGGER,32767);tr3_controls_poll(1,&held);CHECK_C(held&TR3_CROUCH);
 SDL_SetJoystickVirtualAxis(joystick,SDL_GAMEPAD_AXIS_LEFT_TRIGGER,-32768);tr3_controls_poll(1,&held);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_BACK,true);nav=tr3_controls_poll(1,&held);CHECK_C(!nav);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,true);nav=tr3_controls_poll(1,&held);CHECK_C(!nav && (held&TR3_FLARE) && !(held&TR3_WALK));
 nav=tr3_controls_poll(1,&held);CHECK_C(!nav && !(held&TR3_FLARE));
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,false);tr3_controls_poll(1,&held);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_BACK,false);nav=tr3_controls_poll(1,&held);CHECK_C(!nav);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_BACK,true);tr3_controls_poll(1,&held);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_BACK,false);nav=tr3_controls_poll(1,&held);CHECK_C(nav==TOMB_RING_BACK);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_START,true);tr3_controls_poll(1,&held);CHECK_C(c_paused);
 tr3_controls_poll(1,&held);SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_START,false);tr3_controls_poll(1,&held);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_START,true);tr3_controls_poll(1,&held);CHECK_C(!c_paused);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_START,false);tr3_controls_poll(1,&held);
 tr3_controls_key('W',0,1);tr3_controls_poll(0,&held);CHECK_C(!held);tr3_controls_poll(1,&held);CHECK_C(!held);
 home_phase=HOME_TITLE;c_open();for(int i=0;i<16;i++)c_tick(0);
 c_device=0;c_row=C_JUMP+1;c_tick(TOMB_RING_SELECT);CHECK_C(c_wait);
 tr3_controls_key('J',0,1);CHECK_C(!c_wait && c_keys[C_JUMP]=='J');tr3_controls_key('J',0,0);
 c_save();c_keys[C_JUMP]=0;c_load();CHECK_C(c_keys[C_JUMP]=='J' && c_keys[C_FORWARD]=='W');
 c_open();c_age=16;c_device=1;c_row=C_JUMP+1;c_tick(TOMB_RING_SELECT);tr3_controls_poll(1,&held);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_EAST,true);tr3_controls_poll(1,&held);CHECK_C(c_wait);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_EAST,false);tr3_controls_poll(1,&held);CHECK_C(!c_wait && c_bind[C_JUMP]==C_BIT(SDL_GAMEPAD_BUTTON_EAST) && c_bind[C_ROLL]==C_BIT(SDL_GAMEPAD_BUTTON_WEST));
 c_save();c_load();CHECK_C(c_bind[C_JUMP]==C_BIT(SDL_GAMEPAD_BUTTON_EAST));
 /* Reach and render the page through the title ring, then its in-game entry. */
 c_screen=0;tr3_title_ring_init(&title_ring,1);for(int i=0;i<32;i++)tr3_title_tick(0);tr3_title_tick(TOMB_RING_SELECT);CHECK_C(c_screen);
 for(int i=0;i<16;i++)tr3_title_tick(0);c_device=0;c_row=0;tr3_title_draw(w,h);CHECK_C(glGetError()==GL_NO_ERROR);
 c_device=1;c_row=C_COUNT+2;tr3_title_draw(w,h);CHECK_C(glGetError()==GL_NO_ERROR);
 c_tick(TOMB_RING_SELECT);CHECK_C(c_bind[C_JUMP]==c_pad_defaults[C_JUMP] && c_keys[C_JUMP]=='J');
 c_device=0;c_row=C_COUNT+1;c_tick(TOMB_RING_SELECT);CHECK_C(c_keys[C_JUMP]==VK_MENU);
 c_tick(TOMB_RING_BACK);for(int i=0;i<16;i++)tr3_title_tick(0);home_phase=HOME_OPTIONS;inventory_age=32;option_index=1;tr3_title_tick(TOMB_RING_SELECT);CHECK_C(c_screen);
 c_load();c_screen=0;home_phase=HOME_TITLE;tr3_title_ring_init(&title_ring,0);
 CHECK_C(home_test_enter());tr3_controls_poll(1,&held);
 int x=home.x,z=home.z;
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_DPAD_UP,true);
 for(int i=0;i<60;i++){tr3_controls_poll(1,&held);tr3_home_test_input(held);}
 CHECK_C(home.x!=x || home.z!=z);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_DPAD_UP,false);
 SDL_SetJoystickVirtualButton(joystick,SDL_GAMEPAD_BUTTON_START,true);tr3_controls_poll(1,&held);CHECK_C(c_paused);
 x=home.x;z=home.z;unsigned tick=visual_tick;for(int i=0;i<20;i++)tr3_home_test_input(TR3_FORWARD);
 CHECK_C(home.x==x && home.z==z && visual_tick==tick);
 c_paused=0;c_device=1;c_open();c_age=16;c_row=C_FLARE+1;home_phase=HOME_OPTIONS;inventory_age=32;option_index=1;
 tr3_title_draw(w,h);CHECK_C(glGetError()==GL_NO_ERROR);
 fprintf(stderr,"PASS TR3 controls: simultaneous devices, no fallback, keypad, inert sticks, triggers, flare chord, inventory, pause, focus, editor, persistence, defaults, title/in-game entry rendering, live Home movement and frozen pause\n");
 SDL_CloseJoystick(joystick);SDL_DetachVirtualJoystick(id);
 done:
 tr3_controls_close();SDL_QuitSubSystem(SDL_INIT_GAMEPAD);DeleteFileA(tr3_config_path);strcpy(tr3_config_path,saved_path);c_load();home_phase=HOME_TITLE;
 c_open();c_age=16;c_device=1;c_row=C_FLARE+1;home_phase=HOME_OPTIONS;inventory_age=32;option_index=1;tr3_title_draw(w,h);
 #undef CHECK_C
 return ok;
}
