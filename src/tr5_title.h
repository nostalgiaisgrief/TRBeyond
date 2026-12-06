#ifndef TR5_TITLE_H
#define TR5_TITLE_H
#include "launcher.h"
int tr5_title_available(const char *root);
int tr5_title_style(TombLauncherStyle *style);
void tr5_title_close(TombLauncherStyle *style);
int tr5_title_begin(int audio);
void tr5_title_tick(unsigned buttons);
void tr5_title_draw(int width,int height);
int tr5_title_quit(void);
int tr5_title_failed(void);
int tr5_title_test(void);
void tr5_title_end(void);
#endif
