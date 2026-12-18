#define WIN32_LEAN_AND_MEAN
#include "host.h"
#include "../shared/ui/menu_actions.h"
#include "../platform/input/gamepad.h"
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <mmsystem.h>
#include "../platform/windows/frame_limit.h"
#include "../platform/windows/presentation_sync.h"
#include "../tr3/ui/tr3_title.h"
#include "../tr3/runtime/tr3_level_runtime.h"
int tr3_main(int argc,char **argv){
    launcher_xr_close();
#ifdef TOMB_BUILD_TESTS
#include "../../tests/tr3/tr3_session_test.inc"
#else
    (void)argc;(void)argv;
#endif
    if(!tr3_title_launch(1)){
        MessageBoxA(launcher_window.window,"Could not load the Tomb Raider III PC title assets.","Tomb Raider Beyond",MB_OK|MB_ICONERROR);
        return 1;
    }
    pad_init();launcher_window.game_key=tr3_controls_key;
    unsigned pending=0;
    LARGE_INTEGER freq,start,now,last_present={0};QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&start);
    double menu_accumulator=0;int timer_resolution=0;launcher_window.input=0;
    while(!launcher_window.quit){
        MSG msg;while(PeekMessageA(&msg,NULL,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageA(&msg);}
        unsigned held=0;
        int tr3_focused=GetActiveWindow()==launcher_window.window;
        pending|=tr3_controls_poll(tr3_focused,&held);launcher_window.input=0;
        QueryPerformanceCounter(&now);
        double elapsed=fmin(.25,(double)(now.QuadPart-start.QuadPart)/freq.QuadPart);start=now;
        int limit=tr3_title_framerate();
        if(tr3_focused && limit && !timer_resolution)timer_resolution=timeBeginPeriod(1)==TIMERR_NOERROR;
        else if((!tr3_focused || !limit) && timer_resolution){timeEndPeriod(1);timer_resolution=0;}
        if(!tr3_focused){
            pending=0;menu_accumulator=0;tr3_home_clock_reset();last_present.QuadPart=0;
            MsgWaitForMultipleObjectsEx(0,NULL,50,QS_ALLINPUT,MWMO_INPUTAVAILABLE);QueryPerformanceCounter(&start);continue;
        }
        menu_accumulator+=elapsed;
        int frame_ticks=0;
        while(menu_accumulator>=1./60){
            tr3_title_tick(pending);pending=0;
            if(tr3_title_quit_requested())launcher_window.quit=1;
            if(tr3_title_clock_reset()){
                /* Synchronous resource loading is neither menu nor gameplay time. */
                QueryPerformanceCounter(&start);menu_accumulator=elapsed=0;held=0;
                tr3_home_clock_reset();frame_ticks=0;last_present.QuadPart=0;break;
            }
            menu_accumulator-=1./60;frame_ticks++;
        }
        tr3_home_update(elapsed,held);
        if(tr3_home_failed()){
            MessageBoxA(launcher_window.window,"Could not load the selected Tomb Raider III level or title assets.","Tomb Raider Beyond",MB_OK|MB_ICONERROR);
            if(timer_resolution)timeEndPeriod(1);
            launcher_window.game_key=NULL;tr3_controls_close();pad_close();tr3_title_end();return 1;
        }
        RECT client;GetClientRect(launcher_window.window,&client);tr3_title_draw(client.right,client.bottom);
        /* Match TR2B: render pacing and VSync are independent of simulation. */
        limit=tr3_title_framerate();
        tomb_frame_limit_wait(last_present,limit==60?1:limit==30?2:0,tomb_presentation_sync(1));
        SwapBuffers(launcher_window.dc);QueryPerformanceCounter(&last_present);
        tr3_title_presented(frame_ticks);
    }
    if(timer_resolution)timeEndPeriod(1);
    launcher_window.game_key=NULL;tr3_controls_close();pad_close();tr3_title_end();return 0;
}
