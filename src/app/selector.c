#define WIN32_LEAN_AND_MEAN
#include "host.h"
#include "../shared/ui/menu_actions.h"
#include "../platform/input/gamepad.h"
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

void launcher_close(void){
    launcher_xr_close();
    launcher_window_close();
}

static void launcher_draw(const TombLauncherGame *games,int count,const TombLauncherSelection *selection,
                          const TombLauncherStyle *style,int w,int h){
    if(style->draw_selector)style->draw_selector(selection->current,selection->available,w,h);
    else tr1_selector_draw(games,count,selection,style,w,h);
}

/* The selected game receives the existing window and GL/XR context. */
int launcher_run(const TombLauncherGame *games,int count,int vr_requested,const char *shot,int test_game){
    char path[MAX_PATH],last[16];snprintf(path,sizeof path,"%s/launcher.ini",install_root);
    GetPrivateProfileStringA("Launcher","last_game","",last,sizeof last,path);
    TombLauncherSelection selection=tomb_launcher_select(games,count,last);
    if(test_game && !(selection.available&(1u<<test_game)))return -1;
    if(selection.current<0){MessageBoxA(NULL,"No supported game data was found. Run the installer to import an owned copy of Tomb Raider.","Tomb Raider Beyond",MB_OK|MB_ICONINFORMATION);return -1;}
    if(!launcher_window_open()){launcher_close();return -1;}
    TombLauncherStyle style={0};
    if(!games[selection.style].open_style(&style)){launcher_close();return -1;}
    if(!shot && !test_game){toggle_fullscreen(launcher_window.window);ShowWindow(launcher_window.window,SW_SHOW);pad_init();}
    SetTimer(launcher_window.window,1,500,NULL);
    if(vr_requested){
        const char *error=launcher_xr_open();
        if(error)MessageBoxA(launcher_window.window,error,"Virtual Reality unavailable",MB_OK|MB_ICONWARNING);
    }
    MenuPad repeat={0};unsigned previous=0;int first=1,capture_ok=0;launcher_window.input=0;launcher_window.quit=0;
    while(!launcher_window.quit && !selection.confirmed){
        MSG message;while(PeekMessageA(&message,NULL,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageA(&message);}
        int focused=GetActiveWindow()==launcher_window.window;
        double threshold=style.vr_menu_threshold>0?style.vr_menu_threshold:.672;
        unsigned buttons=launcher_xr_input(threshold,&focused);
        unsigned pad=menu_repeat(&repeat,launcher_pad(),SDL_GetTicks());
        unsigned action=focused?launcher_window.input|(first?0:pad|(buttons&~previous)):0;launcher_window.input=0;previous=buttons;first=0;
        if(test_game)action=selection.current==test_game?TOMB_RING_SELECT:32;
        if(action&16)tomb_launcher_move(&selection,count,-1);if(action&32)tomb_launcher_move(&selection,count,1);
        if(action&TOMB_RING_BACK)launcher_window.quit=1;
        if(action&TOMB_RING_SELECT){
            if(selection.current==count)launcher_window.quit=1;
            else selection.confirmed=1;
        }
#ifdef TOMB_BUILD_TESTS
        if(getenv("TRB_LAUNCHER_HANDOFF_TEST")){
            if(!tr1_launcher_idle()){launcher_close();return -1;}
            selection.confirmed=1;
        }
#endif
        RECT client;
        GetClientRect(launcher_window.window,&client);
        int width=launcher_window.width=client.right>0?client.right:1;
        int height=launcher_window.height=client.bottom>0?client.bottom:1;
        int pw,ph;
        int panel=launcher_xr_target(&pw,&ph);
        if(panel)launcher_draw(games,count,&selection,&style,pw,ph);
        launcher_xr_submit(panel);
        launcher_draw(games,count,&selection,&style,width,height);
        if(shot){capture_ok=window_capture(shot,width,height);break;}
        SwapBuffers(launcher_window.dc);
        MsgWaitForMultipleObjectsEx(0,NULL,focused?8:16,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    pad_close();KillTimer(launcher_window.window,1);games[selection.style].close_style(&style);
    if(shot || launcher_window.quit){launcher_close();return shot?(capture_ok?-2:-1):-2;}
    /* Do not reveal a title background while the selected game initializes. */
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);SwapBuffers(launcher_window.dc);
    if(!test_game)WritePrivateProfileStringA("Launcher","last_game",games[selection.current].id,path);
    return selection.current;
}
