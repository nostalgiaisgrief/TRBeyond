#define WIN32_LEAN_AND_MEAN
#include "host.h"
#include "../shared/ui/menu_actions.h"
#include "../platform/input/gamepad.h"
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "../tr5/ui/tr5_title.h"
#include "../tr5/runtime/tr5_level.h"
int tr5_main(int argc,char **argv){
 if(argc>=3 && !strcmp(argv[1],"--tr5-level")){
  char *end;long number=strtol(argv[2],&end,10);
  if(*end || number<1 || number>13)return 2;
  return tr5_level_preview(install_root,(int)number,argc==5?argv[4]:NULL);
 }
#ifdef TOMB_BUILD_TESTS
    const int width=launcher_window.width,height=launcher_window.height;
#endif
 int hidden=argc>=2 && !strcmp(argv[1],"--tr5-title-test");
 int audio=!hidden;for(int i=2;i<argc;i++)if(!strcmp(argv[i],"--audio"))audio=1;
 launcher_xr_close();
 if(!tr5_title_begin(audio)){
  if(!hidden)MessageBoxA(launcher_window.window,"Could not load Chronicles title assets.","Tomb Raider Beyond",MB_OK|MB_ICONERROR);
  return 1;
 }
#ifdef TOMB_BUILD_TESTS
#include "../../tests/tr5/tr5_session_test.inc"
#endif
 pad_init();launcher_window.input=0;MenuPad repeat={.previous=launcher_pad(),.repeat_at=SDL_GetTicks()+350};unsigned pending=0;
 LARGE_INTEGER frequency,start,now;QueryPerformanceFrequency(&frequency);QueryPerformanceCounter(&start);double accumulator=0;
 while(!launcher_window.quit && !tr5_title_quit()){
  MSG msg;while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
  unsigned action=launcher_window.input|menu_repeat(&repeat,launcher_pad(),SDL_GetTicks());launcher_window.input=0;
  QueryPerformanceCounter(&now);double elapsed=fmin(.25,(double)(now.QuadPart-start.QuadPart)/frequency.QuadPart);start=now;
  if(GetActiveWindow()!=launcher_window.window){accumulator=0;pending=0;MsgWaitForMultipleObjectsEx(0,NULL,50,QS_ALLINPUT,MWMO_INPUTAVAILABLE);continue;}
  accumulator+=elapsed;
  pending|=action;
  while(accumulator>=1./30){tr5_title_tick(pending);pending=0;accumulator-=1./30;}
  RECT client;GetClientRect(launcher_window.window,&client);tr5_title_draw(client.right,client.bottom);SwapBuffers(launcher_window.dc);
  MsgWaitForMultipleObjectsEx(0,NULL,8,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
 }
 int failed=tr5_title_failed();pad_close();tr5_title_end();return failed?1:0;
}
