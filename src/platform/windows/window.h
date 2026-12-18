#ifndef BEYOND_WINDOW_H
#define BEYOND_WINDOW_H
#include <windows.h>
typedef struct LauncherWindow {
    HWND window;
    HDC dc;
    HGLRC context;
    int width, height;
    unsigned input;
    int quit, fullscreen;
    void (*game_key)(int,unsigned,int);
} LauncherWindow;

/* One desktop surface, borrowed by the selected game's event loop. */
extern LauncherWindow launcher_window;
void toggle_fullscreen(HWND window);
int launcher_window_open(void);
HWND window_attach_game(WNDPROC procedure,int width,int height);
int window_bind_gl(void);
void launcher_window_close(void);
int window_capture(const char *path,int width,int height);
#endif
