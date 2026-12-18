/* Desktop presentation limits never throttle the headset compositor. */
static void display_size(HWND window){
    RECT client;GetClientRect(window,&client);width=client.right>0?client.right:1;height=client.bottom>0?client.bottom:1;
    if(settings_force43 && !xr.instance){
        tomb_render_fit43(&width,&height);
    }
}
static void display_borders(HDC dc){
    if(!settings_force43 || xr.instance)return;
    RECT client;GetClientRect(WindowFromDC(dc),&client);
    if(client.right==width && client.bottom==height)return;
    glPushAttrib(GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT);
    static GLuint image;static int tw,th;
    if(!image)glGenTextures(1,&image);
    light_UseProgram(0);glBindTexture(GL_TEXTURE_2D,image);
    if(tw!=width || th!=height){tw=width;th=height;glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,tw,th,0,GL_RGB,GL_UNSIGNED_BYTE,NULL);}
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,0,0,width,height);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);glDisable(GL_ALPHA_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
    glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);
    glViewport((client.right-width)/2,(client.bottom-height)/2,width,height);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    glEnable(GL_TEXTURE_2D);glColor3f(1,1,1);glBegin(GL_QUADS);
    glTexCoord2f(0,0);glVertex2f(-1,-1);glTexCoord2f(1,0);glVertex2f(1,-1);
    glTexCoord2f(1,1);glVertex2f(1,1);glTexCoord2f(0,1);glVertex2f(-1,1);glEnd();glDisable(GL_TEXTURE_2D);
    glPopAttrib();
}
#include "../../platform/windows/frame_limit.h"
#include "../../platform/windows/presentation_sync.h"
static void display_present(HDC dc){
    static LARGE_INTEGER previous;
    int synced=tomb_presentation_sync(xr.instance?0:settings_vsync);
    if(!xr.instance)tomb_frame_limit_wait(previous,settings_framerate,synced);
    display_borders(dc);SwapBuffers(dc);QueryPerformanceCounter(&previous);
}
