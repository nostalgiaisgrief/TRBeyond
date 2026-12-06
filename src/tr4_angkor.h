#ifndef TR4_ANGKOR_H
#define TR4_ANGKOR_H
#include <windows.h>
int tr4_angkor_available(const char *base);
void tr4_angkor_test_start(int level,int secrets);
void tr4_angkor_start_level(int level);
void tr4_angkor_test_options(const char *route,int inventory);
void tr4_angkor_start_from_slot(int slot);
int tr4_angkor_run(HWND window,HDC dc,const char *base,int hidden,int ticks,unsigned input,const char *capture);
#endif
