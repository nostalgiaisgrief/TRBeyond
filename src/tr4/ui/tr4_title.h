#ifndef TR4_TITLE_H
#define TR4_TITLE_H
#include "../../app/launcher.h"
int tr4_title_available(const char *root);
int tr4_title_style(TombLauncherStyle *style);
void tr4_title_close(TombLauncherStyle *style);
int tr4_title_begin(int audio);
void tr4_title_tick(unsigned buttons);
void tr4_title_draw(int width,int height);
int tr4_title_quit(void);
int tr4_title_failed(void);
int tr4_title_new_game(void);
int tr4_title_level_row(int script_level);
int tr4_title_load_slot(void);
int tr4_title_control_key(unsigned scan);
void tr4_title_key(unsigned scan,int down);
#ifdef TOMB_BUILD_TESTS
int tr4_title_test(void);
#endif
void tr4_title_end(void);
#endif
