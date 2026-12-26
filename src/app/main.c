#define WIN32_LEAN_AND_MEAN
#include "host.h"
#include "../tr2/ui/tr2_menu.h"
#include "../tr3/ui/tr3_title.h"
#include "../tr4/ui/tr4_title.h"
#include "../tr5/ui/tr5_title.h"
#include <stdio.h>

/* Re-enter with fresh game globals, without direct-level or test arguments. */
int launcher_restart(int return_in_vr){
    char executable[MAX_PATH],command[MAX_PATH+16];
    DWORD length=GetModuleFileNameA(NULL,executable,sizeof executable);
    STARTUPINFOA startup={0};PROCESS_INFORMATION process={0};startup.cb=sizeof startup;
    if(!length || length>=sizeof executable)return 1;
    snprintf(command,sizeof command,"\"%s\"%s",executable,return_in_vr?" --vr":"");
    if(!CreateProcessA(executable,command,NULL,NULL,FALSE,0,NULL,NULL,&startup,&process)){
        fprintf(stderr,"Could not return to game selection: Windows error %lu\n",(unsigned long)GetLastError());return 1;
    }
    CloseHandle(process.hThread);CloseHandle(process.hProcess);
    return 0;
}

static int tr3_available(void){return tr3_title_available(install_root);}
static int tr4_available(void){return tr4_title_available(install_root);}
static int tr5_available(void){return tr5_title_available(install_root);}
/* Register game entry points here. Disabled entries have no engine dependency. */
static const TombLauncherGame launcher_games[]={
 {"TR1","Tomb Raider",tr1_launcher_available,tr1_launcher_style_open,tr1_launcher_style_free,tr1_main},
 {"TR2","Tomb Raider II",tr2_menu_available,tr2_menu_style,tr2_menu_style_free,tr2_main},
 {"TR3","Tomb Raider III",tr3_available,tr3_title_style,tr3_title_close,tr3_main},
 {"TR4","Tomb Raider: The Last Revelation",tr4_available,tr4_title_style,tr4_title_close,tr4_main},
 {"TR5","Tomb Raider Chronicles",tr5_available,tr5_title_style,tr5_title_close,tr5_main}
};
enum { GAME_COUNT = sizeof launcher_games / sizeof launcher_games[0] };

#ifdef TOMB_BUILD_TESTS
static int test_game(int argc,char **argv){
    if(argc<2)return 0;
    const char *arg=argv[1];
    if(!strcmp(arg,"--tr4-title-test") || !strcmp(arg,"--tr4-angkor-test") ||
       !strcmp(arg,"--tr4-race-test") || !strcmp(arg,"--tr4-seth-test") ||
       !strcmp(arg,"--tr4-burial-test"))return 4;
    if(!strcmp(arg,"--tr5-title-test"))return 5;
    if(!strcmp(arg,"--tr3-startup-test") || !strcmp(arg,"--tr3-new-game-test") ||
       !strcmp(arg,"--tr3-controls-test") || !strcmp(arg,"--tr3-test") ||
       !strcmp(arg,"--tr3-home-test") || !strcmp(arg,"--tr3-title-home-test"))return 3;
    return 0;
}
#endif

static int start_selected(int selected,int argc,char **argv){
    if(selected<0)return selected==-2?0:1;
    int result=launcher_games[selected].start(argc,argv);
    if(launcher_window.window)launcher_close();
    return result;
}

int main(int argc,char **argv){
    source_root_init();
#ifndef TOMB_BUILD_TESTS
    for(int i=1;i<argc;i++){
        if(!strncmp(argv[i],"--",2) && (strstr(argv[i],"-test") || !strcmp(argv[i],"--tr2-source-smoke"))){
            fprintf(stderr,"Test switches require a build made with -RunTests.\n");
            return 2;
        }
    }
#else
    int test=test_game(argc,argv);
    if(test){
        if(test==3 && argc!=2 && !(argc==4 && !strcmp(argv[2],"--capture")) &&
           !(argc==6 && !strcmp(argv[2],"--capture") && !strcmp(argv[4],"--scene")))return 1;
        tr2_menu_root(install_root);
        int selected=launcher_run(launcher_games,GAME_COUNT,0,NULL,test-1);
        if(selected!=test-1){
            if(launcher_window.window)launcher_close();
            return 1;
        }
        return start_selected(selected,argc,argv);
    }

#endif
    if(argc>=2 && !strcmp(argv[1],"--tr5-level")){
        if(argc!=3 && !(argc==5 && !strcmp(argv[3],"--capture")))return 2;
        if(!layout_prepare() || !launcher_window_open()){launcher_close();return 1;}
        if(argc==3)ShowWindow(launcher_window.window,SW_SHOW);
        return start_selected(4,argc,argv);
    }
    int direct_tr2=0,hidden=0;
    for(int i=1;i<argc;i++){
        if(!strncmp(argv[i],"--tr2",5))direct_tr2=1;
        if(!strcmp(argv[i],"--tr2-test") || !strcmp(argv[i],"--capture"))hidden=1;
    }
    if(direct_tr2){
        if(!layout_prepare())return 1;
        tr2_menu_root(install_root);
        if(!launcher_window_open()){launcher_close();return 1;}
        if(!hidden)ShowWindow(launcher_window.window,SW_SHOW);
        return start_selected(1,argc,argv);
    }

    int use_launcher=1,vr_requested=0,selector_capture=0;
    const char *shot=NULL;
    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--vr"))vr_requested=1;
        else if(!strcmp(argv[i],"--title"))continue;
        else if(!strcmp(argv[i],"--frontend-capture") && i+1<argc && !strcmp(argv[i+1],"8")){
            selector_capture=1;i++;
        }else if(!strcmp(argv[i],"--capture") && i+1<argc)shot=argv[++i];
        else use_launcher=0;
    }
    /* Existing direct-level and regression tools enter TR1 explicitly. */
    if(!use_launcher || (shot && !selector_capture) || (selector_capture && !shot))return tr1_main(argc,argv);
    tr2_menu_root(install_root);
    if(!layout_prepare()){
        MessageBoxA(NULL,"Could not migrate the installation folders. Check for conflicting old and new folders or files in use. No existing destination was overwritten.","Tomb Raider Beyond",MB_OK|MB_ICONERROR);
        return 1;
    }
    int selected=launcher_run(launcher_games,GAME_COUNT,vr_requested,shot,0);
    return start_selected(selected,argc,argv);
}
