#ifndef BEYOND_HOST_H
#define BEYOND_HOST_H
#include "launcher.h"
#include "layout.h"
#include "../platform/windows/window.h"

int launcher_run(const TombLauncherGame *,int,int,const char *,int);
void launcher_close(void);
int launcher_restart(int vr);
int tr1_main(int,char **);
int tr2_main(int,char **);
int tr3_main(int,char **);
int tr4_main(int,char **);
int tr5_main(int,char **);
int tr1_launcher_available(void);
int tr1_launcher_style_open(TombLauncherStyle *);
void tr1_launcher_style_free(TombLauncherStyle *);
void tr1_selector_draw(const TombLauncherGame *,int,const TombLauncherSelection *,const TombLauncherStyle *,int,int);
#ifdef TOMB_BUILD_TESTS
int tr1_launcher_idle(void);
#endif

/* The selector borrows the same XR session as TR1. Keep tracking data private. */
const char *launcher_xr_open(void);
void launcher_xr_close(void);
unsigned launcher_xr_input(double threshold,int *focused);
int launcher_xr_target(int *width,int *height);
void launcher_xr_submit(int panel);
#endif
