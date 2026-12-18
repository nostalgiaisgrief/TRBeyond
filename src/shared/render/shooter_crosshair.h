#ifndef TOMB_SHOOTER_CROSSHAIR_H
#define TOMB_SHOOTER_CROSSHAIR_H
/* TR1B crosshair, in output pixels rather than the game's HUD coordinates.
   Call after resolution enlargement, inside the fitted game viewport. */
static void tomb_shooter_crosshair(int width,int height){
    GLint mode;glGetIntegerv(GL_MATRIX_MODE,&mode);
    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_LINE_BIT);
    glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);glDisable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(0,width,height,0,-1,1);
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    float x=width*.5f,y=height*.5f;
    glColor3f(0,0,0);glLineWidth(3);glBegin(GL_LINES);
    glVertex2f(x-7,y);glVertex2f(x+7,y);glVertex2f(x,y-7);glVertex2f(x,y+7);glEnd();
    glColor3f(1,1,1);glLineWidth(1);glBegin(GL_LINES);
    glVertex2f(x-6,y);glVertex2f(x+6,y);glVertex2f(x,y-6);glVertex2f(x,y+6);glEnd();
    glPopMatrix();glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(mode);glPopAttrib();
}
#endif
