#ifndef TOMB_MENU_PAUSE_H
#define TOMB_MENU_PAUSE_H
#include <math.h>
#include <GL/gl.h>

/* TR1 inventory shade advances one unit at each 30 Hz simulation tick. */
typedef struct MenuPause { double shade; int resuming; } MenuPause;
static inline void menu_pause_toggle(MenuPause *p,int *paused){
    if(!*paused){*p=(MenuPause){0};*paused=1;}
    else p->resuming=1;
}
static inline void menu_pause_advance(MenuPause *p,double seconds){
    p->shade=p->resuming?fmax(0,p->shade-30*seconds):fmin(16,p->shade+30*seconds);
}
static inline void menu_pause_presented(MenuPause *p,int *paused){
    if(*paused && p->resuming && p->shade==0){*paused=0;p->resuming=0;}
}
/* Draw across the gameplay viewport before switching to the menu viewport. */
static inline void menu_pause_dim(const MenuPause *p){
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_CURRENT_BIT);
    glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    glColor4f(0,0,0,(float)(p->shade/32));glRectf(-1,-1,1,1);
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);
    glPopAttrib();
}
#endif
