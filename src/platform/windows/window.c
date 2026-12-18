#include "window.h"
#include "../input/menu_keys.h"
#include "../../shared/ui/menu_actions.h"
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

LauncherWindow launcher_window={.width=960,.height=720};
static WINDOWPLACEMENT windowed_placement;
static LONG_PTR windowed_style;
void toggle_fullscreen(HWND w) {
    if(!launcher_window.fullscreen) {
        MONITORINFO monitor={0};monitor.cbSize=sizeof monitor;
        windowed_placement.length=sizeof windowed_placement;
        if(!GetWindowPlacement(w,&windowed_placement) ||
           !GetMonitorInfoA(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&monitor))return;
        windowed_style=GetWindowLongPtrA(w,GWL_STYLE);
        launcher_window.fullscreen=1;
        SetWindowLongPtrA(w,GWL_STYLE,windowed_style & ~(LONG_PTR)WS_OVERLAPPEDWINDOW);
        SetWindowPos(w,NULL,monitor.rcMonitor.left,monitor.rcMonitor.top,
            monitor.rcMonitor.right-monitor.rcMonitor.left,monitor.rcMonitor.bottom-monitor.rcMonitor.top,
            SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_FRAMECHANGED);
    } else {
        launcher_window.fullscreen=0;
        SetWindowLongPtrA(w,GWL_STYLE,windowed_style);
        SetWindowPlacement(w,&windowed_placement);
        SetWindowPos(w,NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_FRAMECHANGED);
    }
}
static LRESULT CALLBACK launcher_window_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_CLOSE || (msg==WM_SYSKEYDOWN && wp==VK_F4)){launcher_window.quit=1;return 0;}
    if(msg==WM_SETCURSOR && LOWORD(lp)==HTCLIENT){SetCursor(NULL);return TRUE;}
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_PAINT){PAINTSTRUCT p;BeginPaint(w,&p);EndPaint(w,&p);return 0;}
    if(msg==WM_KILLFOCUS){launcher_window.input=0;return 0;}
    if(msg==WM_SYSKEYDOWN && wp==VK_RETURN && (lp&(1L<<29))){if(!(lp&(1L<<30)))toggle_fullscreen(w);return 0;}
    if(msg==WM_SYSCOMMAND && (wp&0xfff0)==SC_KEYMENU)return 0;
    if(launcher_window.game_key && (msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN || msg==WM_KEYUP || msg==WM_SYSKEYUP)){launcher_window.game_key((int)wp,(unsigned)lp,msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN);return 0;}
    if(msg==WM_KEYDOWN){
        unsigned action=menu_fixed_key(wp==VK_DELETE && !(lp&(1L<<24))?VK_DECIMAL:(int)wp);
        if(!(lp&(1L<<30)) || (action&TOMB_MENU_DIRECTIONS))launcher_window.input|=action;
        return 0;
    }
    return DefWindowProcA(w,msg,wp,lp);
}
static HWND create_surface(const char *name,WNDPROC procedure,HCURSOR cursor,int width,int height){
    HINSTANCE instance=GetModuleHandleA(NULL);
    WNDCLASSA wc={0};
    wc.style=CS_OWNDC;
    wc.lpfnWndProc=procedure;
    wc.hInstance=instance;
    wc.lpszClassName=name;
    wc.hCursor=cursor;
    if(!RegisterClassA(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return NULL;
    RECT bounds={0,0,width,height};
    if(!AdjustWindowRectEx(&bounds,WS_OVERLAPPEDWINDOW,FALSE,0))return NULL;
    return CreateWindowA(name,"Tomb Raider Beyond",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,
                         bounds.right-bounds.left,bounds.bottom-bounds.top,NULL,NULL,instance,NULL);
}

int launcher_window_open(void){
    launcher_window.window=create_surface("TombBeyondLauncher",launcher_window_proc,NULL,
                                          launcher_window.width,launcher_window.height);
    return launcher_window.window && window_bind_gl();
}

/* Direct-level tools create their own window. Normal launches reuse the selector
   surface, including the pixel format, GL context and fullscreen placement. */
HWND window_attach_game(WNDPROC procedure,int width,int height){
    if(launcher_window.window){
        SetLastError(0);
        if(!SetWindowLongPtrA(launcher_window.window,GWLP_WNDPROC,(LONG_PTR)procedure) && GetLastError())return NULL;
    }else{
        launcher_window.window=create_surface("TombReconstructionPreview",procedure,LoadCursor(NULL,IDC_ARROW),width,height);
    }
    return launcher_window.window;
}

int window_bind_gl(void){
    if(launcher_window.context)return wglMakeCurrent(launcher_window.dc,launcher_window.context);
    launcher_window.dc=GetDC(launcher_window.window);
    PIXELFORMATDESCRIPTOR pfd={0};pfd.nSize=sizeof pfd;pfd.nVersion=1;
    pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pfd.iPixelType=PFD_TYPE_RGBA;pfd.cColorBits=24;pfd.cDepthBits=24;
    int format=ChoosePixelFormat(launcher_window.dc,&pfd);
    if(!format || !SetPixelFormat(launcher_window.dc,format,&pfd))return 0;
    launcher_window.context=wglCreateContext(launcher_window.dc);
    return launcher_window.context && wglMakeCurrent(launcher_window.dc,launcher_window.context);
}
void launcher_window_close(void){
    if(launcher_window.context){wglMakeCurrent(NULL,NULL);wglDeleteContext(launcher_window.context);}
    if(launcher_window.dc)ReleaseDC(launcher_window.window,launcher_window.dc);
    if(launcher_window.window)DestroyWindow(launcher_window.window);
    launcher_window=(LauncherWindow){.width=960,.height=720};
}
int window_capture(const char *path,int width,int height) {
    size_t bytes=(size_t)width*height*3;
    unsigned char *pixels=malloc(bytes); if(!pixels) return 0;
    glPixelStorei(GL_PACK_ALIGNMENT,1); glReadBuffer(GL_BACK);
    glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels);
    FILE *f=fopen(path,"wb"); if(!f) { free(pixels); return 0; }
    /* PPM keeps deterministic captures independent of image libraries. */
    fprintf(f,"P6\n%d %d\n255\n",width,height);
    int ok=1;
    for(int y=height-1;y>=0;y--) if(fwrite(pixels+(size_t)y*width*3,1,(size_t)width*3,f)!=(size_t)width*3) ok=0;
    if(fclose(f)) ok=0;
    free(pixels); return ok;
}
