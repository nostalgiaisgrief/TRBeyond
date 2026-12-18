#define WIN32_LEAN_AND_MEAN
#include "host.h"
#include "../shared/ui/menu_actions.h"
#include "../platform/input/gamepad.h"
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../tr4/ui/tr4_title.h"
#include "../tr4/runtime/tr4_angkor.h"
#include "../tr4/startup/tr4_startup.h"
static int tr4_startup_seen;
static void tr4_launcher_key(int key,unsigned bits,int down){
 (void)key;if(down&&(bits&(1u<<30)))return;
 tr4_title_key(((bits>>16)&127)|((bits&(1u<<24))?128:0),down);
}
int tr4_main(int argc,char **argv){
#ifdef TOMB_BUILD_TESTS
    const int width=launcher_window.width,height=launcher_window.height;
 if(argc>=2&&(!strcmp(argv[1],"--tr4-angkor-test")||!strcmp(argv[1],"--tr4-race-test")||!strcmp(argv[1],"--tr4-seth-test")||!strcmp(argv[1],"--tr4-burial-test"))){
  int ticks=0,inventory=0,secrets=!strcmp(argv[1],"--tr4-race-test")?8:0;unsigned input=0;const char *shot=NULL,*route=NULL;
  for(int i=2;i<argc;i++){if(!strcmp(argv[i],"--ticks")&&i+1<argc)ticks=atoi(argv[++i]);else if(!strcmp(argv[i],"--input")&&i+1<argc)input=(unsigned)strtoul(argv[++i],NULL,0);else if(!strcmp(argv[i],"--capture")&&i+1<argc)shot=argv[++i];else if(!strcmp(argv[i],"--route")&&i+1<argc)route=argv[++i];else if(!strcmp(argv[i],"--inventory-test"))inventory|=1;else if(!strcmp(argv[i],"--exit-test"))inventory|=2;else if(!strcmp(argv[i],"--opening-test"))inventory|=4;else if(!strcmp(argv[i],"--inventory-view"))inventory|=8;else if(!strcmp(argv[i],"--without-fog"))inventory|=16;else if(!strcmp(argv[i],"--without-shadow"))inventory|=32;else if(!strcmp(argv[i],"--fog-view"))inventory|=64;else if(!strcmp(argv[i],"--without-texture-animation"))inventory|=128;else if(!strcmp(argv[i],"--without-water"))inventory|=256;else if(!strcmp(argv[i],"--secrets")&&i+1<argc)secrets=atoi(argv[++i]);else if(!strcmp(argv[i],"--pause-view"))inventory|=512;else if(!strcmp(argv[i],"--options-view"))inventory|=1024;}
  if(secrets<0||secrets>8)return 1;tr4_angkor_test_start(!strcmp(argv[1],"--tr4-burial-test")?4:!strcmp(argv[1],"--tr4-seth-test")?3:!strcmp(argv[1],"--tr4-race-test")?2:1,secrets);
  tr4_angkor_test_options(route,inventory);
  if(IsWindowVisible(launcher_window.window))return 1;
  return tr4_angkor_run(launcher_window.window,launcher_window.dc,install_root,1,ticks,input,shot);
 }
#endif
restart_tr4_title:;
 int hidden=argc>=2 && !strcmp(argv[1],"--tr4-title-test");
 launcher_xr_close();
 int startup_test=0;for(int i=2;i<argc;i++)if(!strcmp(argv[i],"--startup-test"))startup_test=1;
 if((!hidden&&!tr4_startup_seen)||(hidden&&startup_test)){
  int result=tr4_startup(launcher_window.window,launcher_window.dc,install_root,hidden,0,0);
  if(!result&&hidden)result=tr4_startup(launcher_window.window,launcher_window.dc,install_root,1,1,0);
  if(result){if(result==2)launcher_window.quit=1;else if(!hidden)MessageBoxA(launcher_window.window,"Could not play The Last Revelation startup. Import the original startup assets and rebuild the player.","Tomb Raider Beyond",MB_OK|MB_ICONERROR);return result==2?0:1;}
  if(!hidden)tr4_startup_seen=1;
 }

 if(!tr4_title_begin(!hidden)){
  if(!hidden)MessageBoxA(launcher_window.window,"Could not load The Last Revelation title assets.","Tomb Raider Beyond",MB_OK|MB_ICONERROR);
  return 1;
 }
#ifdef TOMB_BUILD_TESTS
#include "../../tests/tr4/tr4_session_test.inc"
#endif
 pad_init();launcher_window.game_key=tr4_launcher_key;launcher_window.input=0;MenuPad repeat={.previous=launcher_pad(),.repeat_at=SDL_GetTicks()+350};unsigned pending=0;
 LARGE_INTEGER frequency,start,now;QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&start);double accumulator=0;
 while(!launcher_window.quit && !tr4_title_quit()){
  MSG msg;while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
  unsigned action=launcher_window.input|menu_repeat(&repeat,launcher_pad(),SDL_GetTicks());launcher_window.input=0;
  QueryPerformanceCounter(&now);double elapsed=fmin(.25,(double)(now.QuadPart-start.QuadPart)/frequency.QuadPart);start=now;
  if(GetActiveWindow()!=launcher_window.window){tr4_title_key(256,0);accumulator=0;pending=0;MsgWaitForMultipleObjectsEx(0,NULL,50,QS_ALLINPUT,MWMO_INPUTAVAILABLE);continue;}
  accumulator+=elapsed;
  pending|=action;
  while(accumulator>=1./30){tr4_title_tick(pending);pending=0;accumulator-=1./30;}
  RECT client;GetClientRect(launcher_window.window,&client);tr4_title_draw(client.right,client.bottom);SwapBuffers(launcher_window.dc);
  MsgWaitForMultipleObjectsEx(0,NULL,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 }
 int failed=tr4_title_failed(),new_game=tr4_title_new_game(),load_slot=tr4_title_load_slot();launcher_window.game_key=NULL;pad_close();tr4_title_end();
 if(!failed&&new_game==1){int result=tr4_startup(launcher_window.window,launcher_window.dc,install_root,0,0,12);if(result==2){launcher_window.quit=1;return 0;}if(result)return 1;}
 if(!failed&&(new_game||load_slot>=0)){tr4_angkor_start_level(new_game);tr4_angkor_start_from_slot(load_slot);failed=tr4_angkor_run(launcher_window.window,launcher_window.dc,install_root,0,0,0,NULL);if(failed==2){launcher_window.quit=1;return 0;}if(!failed&&!launcher_window.quit)goto restart_tr4_title;}
 return failed?1:0;
}
