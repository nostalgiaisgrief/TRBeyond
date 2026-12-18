#ifndef TR4_STARTUP_H
#define TR4_STARTUP_H
/* 0=completed/skipped, 1=failed, 2=window closed. */
int tr4_startup(HWND window,HDC dc,const char *root,int hidden,int test_skip,int movie);
#endif
