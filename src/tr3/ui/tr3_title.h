#ifndef TR3_TITLE_H
#define TR3_TITLE_H
#include "../../app/launcher.h"
void tr3_controls_key(int key,unsigned info,int down);
unsigned tr3_controls_poll(int focused,unsigned *held);
void tr3_controls_close(void);
int tr3_title_available(const char *root);
int tr3_title_style(TombLauncherStyle *style);
void tr3_title_close(TombLauncherStyle *style);
int tr3_title_begin(int play_music);
int tr3_title_launch(int play_music);
int tr3_startup_begin(void);
void tr3_title_tick(unsigned buttons);
void tr3_title_draw(int width,int height);
void tr3_title_presented(int frame_ticks);
int tr3_title_clock_reset(void);
int tr3_title_framerate(void);
int tr3_title_quit_requested(void);
void tr3_title_end(void);
void tr3_home_update(double seconds,unsigned keys);
void tr3_home_clock_reset(void);
int tr3_home_failed(void);
#ifdef TOMB_BUILD_TESTS
int tr3_controls_test(int width,int height);
int tr3_startup_test(int width,int height);
int tr3_new_game_test(int width,int height,int scene);
int tr3_title_home_test(int width,int height);
int tr3_home_route_test(int width,int height);
int tr3_home_visual_test(int scene,int width,int height);
#endif
#endif
