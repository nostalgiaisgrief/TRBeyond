static LRESULT CALLBACK title_window(HWND w,UINT msg,WPARAM key,LPARAM info){
 if(msg==WM_INPUT){
  POINT delta;
  if(raw_mouse_delta(info,&delta) && tr2_shooter.mode && home_playing && !game_paused && !intro_active && GetActiveWindow()==w){
   if(tr2_tps_active(tr2_level_world()->level)){tps_device=0;tr2_tps_mouse(delta.x,delta.y);}
  }return DefWindowProcA(w,msg,key,info);
 }
 if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP || msg==WM_RBUTTONDOWN || msg==WM_RBUTTONUP || msg==WM_MBUTTONDOWN || msg==WM_MBUTTONUP){
  int k=msg==WM_LBUTTONDOWN || msg==WM_LBUTTONUP?VK_LBUTTON:msg==WM_RBUTTONDOWN || msg==WM_RBUTTONUP?VK_RBUTTON:VK_MBUTTON;
  int down=msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN || msg==WM_MBUTTONDOWN;home_keys[k]=(unsigned char)down;if(down)title_key(k);return 0;
 }
 if(msg==WM_CLOSE){running=0;return 0;}if(msg==WM_SETCURSOR && LOWORD(info)==HTCLIENT){SetCursor(NULL);return TRUE;}
 if(msg==WM_ERASEBKGND)return 1;
 if(msg==WM_PAINT){PAINTSTRUCT p;BeginPaint(w,&p);EndPaint(w,&p);return 0;}
 if(msg==WM_KILLFOCUS){memset(home_keys,0,sizeof home_keys);ring_held_key=0;pad_previous=~0u;control_pad_blocked|=control_pad_raw;control_pad_held=0;control_pad_silence();return 0;}
 if(msg==WM_SYSKEYDOWN && key==VK_F4){running=0;return 0;}
 if(msg==WM_SYSKEYDOWN && key==VK_RETURN && (info&(1L<<29))){if(!(info&(1L<<30)))host->fullscreen(w);return 0;}
 if(msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN){key=(WPARAM)tr2_message_key((int)key,(uint32_t)info);if(key<256){
   if(!(info&(1L<<30)))menu_blocked_keys[key]=0;
   home_keys[key]=1;
   if(!home_playing && menu_blocked_keys[key])return 0;
  }
  if(!(info&(1L<<30)) || (!home_playing && !intro_active && control_capture<0 && !ring_held_key &&
      (tr2_menu_action((int)key)&TOMB_MENU_DIRECTIONS)))title_key((int)key);
  return 0;
 }
 if(msg==WM_KEYUP || msg==WM_SYSKEYUP){key=(WPARAM)tr2_message_key((int)key,(uint32_t)info);if(key<256)home_keys[key]=0;if((int)key==ring_held_key)ring_held_key=0;return 0;}
 return DefWindowProcA(w,msg,key,info);
}
static int pump(void){
 MSG msg;while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)running=0;TranslateMessage(&msg);DispatchMessageA(&msg);}
 RECT r;GetClientRect(host->window,&r);width=r.right>0?r.right:1;height=r.bottom>0?r.bottom:1;
 int focused=GetActiveWindow()==host->window && !IsIconic(host->window);
 int context=!focused?-1:intro_active?4:game_paused?3:home_playing?1:2;
 uint64_t pressed=control_pad_poll(focused,context);
 tps_controller_frame(focused && home_playing && !game_paused && !intro_active && tr2_shooter.mode && tr2_tps_active(tr2_level_world()->level));
 if(focused && home_playing && !game_paused && !intro_active && tr2_shooter.mode){RECT clip=r;POINT p={0,0};ClientToScreen(host->window,&p);OffsetRect(&clip,p.x,p.y);ClipCursor(&clip);}else ClipCursor(NULL);
 if(!focused)return 0;
 if(control_capture>=0 && title_page==4){
  if(controls_mode?tps_layout:control_layout)for(int code=0;code<TR2_PAD_CODES;code++)if(pressed&(UINT64_C(1)<<code)){
   if(controls_mode)tps_bind(control_capture,code,1);else control_pad_bind(control_capture,code);control_capture=-1;settings_save();menu_sound(111);break;
  }
  return 1;
 }
 if(intro_active){if(pressed&((UINT64_C(1)<<SDL_GAMEPAD_BUTTON_EAST)|(UINT64_C(1)<<SDL_GAMEPAD_BUTTON_START)))intro_skip=1;return 1;}
 if(game_pad_action(pressed,TR2_PAD_PAUSE) && home_playing){control_pause();return 1;}
 if(game_paused)return 1;
 if(home_playing && campaign_screen==PLAY){
  if(game_pad_action(pressed,TR2_PAD_INVENTORY))title_key(VK_ESCAPE);
  if(tr2_home_dead() && pressed)tr2_home_death_input();return 1;
 }
 const int *b=home_session && tr2_shooter.mode?tps_pad_keys:control_pad_keys;
 MenuBindings map={menu_button(b[0]),menu_button(b[1]),menu_button(b[2]),menu_button(b[3]),
     menu_button(b[TR2_PAD_ACTION]),menu_button(b[TR2_PAD_INVENTORY])};
 unsigned held=menu_pad_poll(&control_menu_pad,control_pad,control_pad_held,map);
 unsigned nav=menu_repeat(&control_menu_pad,held,SDL_GetTicks());
 if(nav&(TOMB_MENU_PREV|TOMB_MENU_NEXT)){
  if(!item_busy() && campaign_screen==PLAY){
   if(new_game_page==ENHANCEMENTS){enhancement_row=-1;title_key(nav&TOMB_MENU_PREV?VK_LEFT:VK_RIGHT);}
   else if(!new_game_page && title_page==4){title_choice=-1;title_key(VK_RIGHT);}
   else if(title_page==CHEATS_PAGE){title_choice=-1;title_key(nav&TOMB_MENU_PREV?VK_LEFT:VK_RIGHT);}
  }
 }else if(nav){
  title_key(nav&TOMB_RING_BACK?VK_ESCAPE:nav&TOMB_RING_SELECT?VK_RETURN:
      nav&TOMB_MENU_UP?VK_UP:nav&TOMB_MENU_DOWN?VK_DOWN:nav&TOMB_RING_LEFT?VK_LEFT:VK_RIGHT);
  ring_held_key=0;
 }
 return 1;
}
static int capture_image(const char *path){
 unsigned char *p=malloc((size_t)width*height*3);if(!p)return 0;glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,p);
 FILE *f=fopen(path,"wb");if(!f){free(p);return 0;}fprintf(f,"P6\n%d %d\n255\n",width,height);
 for(int y=height-1;y>=0;y--)fwrite(p+(size_t)y*width*3,3,(size_t)width,f);int ok=!ferror(f);fclose(f);free(p);return ok;
}

static uint32_t home_input(void){
 if(game_paused)return 0;
 /* A tap is handled on keydown. While held, TR2 polls in number-row order
    and takes the first owned weapon. */
 if(home_playing && campaign_screen==PLAY && !intro_active){
  for(int n=0;n<7;n++)if(home_keys['1'+n] && tr2_quick_weapon(quick_weapon_items[n]))break;
 }
 if(home_session && tr2_shooter.mode)return tps_input();
 const uint32_t bits[]={TR2_FORWARD,TR2_BACK,TR2_LEFT,TR2_RIGHT,TR2_STEP_LEFT,TR2_STEP_RIGHT,TR2_WALK,TR2_JUMP,TR2_ACTION,32,0x80000,TR2_LOOK,TR2_ROLL,tr2_home_dead()?256u:0u};
 uint32_t input=0;for(int action=0;action<14;action++)for(int key=0;key<256;key++)if(home_keys[key] && control_matches(action,key)){input|=bits[action];break;}
 input|=control_pad_input();
 if(tr2_home_dead() && (home_keys[VK_ESCAPE] || home_keys[VK_RETURN]))input|=256;
 return input;
}
