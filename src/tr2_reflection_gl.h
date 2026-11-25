#ifndef TR2_REFLECTION_GL_H
#define TR2_REFLECTION_GL_H
/* SLUS_004.37 6d4d0..6d500 selects a 16-bit screen page at x=64.
   63394/6358c rotate vertex normals to address the central 256x240 region
   of the 384x240 image. This is a screen reflection, not a cubemap asset.
   Capture once per pass to avoid reading a texture while writing into it. */
static GLuint reflection_screen;
static int reflection_ready,reflection_width,reflection_height;
static void reflection_capture(void){
    if(reflection_ready)return;
    GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);
    glPushAttrib(GL_TEXTURE_BIT);
    if(!reflection_screen)glGenTextures(1,&reflection_screen);
    glBindTexture(GL_TEXTURE_2D,reflection_screen);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP);
    if(reflection_width!=viewport[2] || reflection_height!=viewport[3]){
        glCopyTexImage2D(GL_TEXTURE_2D,0,GL_RGB,viewport[0],viewport[1],viewport[2],viewport[3],0);
        reflection_width=viewport[2];reflection_height=viewport[3];
    }else glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,viewport[0],viewport[1],viewport[2],viewport[3]);
    glPopAttrib();reflection_ready=1;
}
static void reflection_uv(float uv[2],const double matrix[16],const uint8_t *normal){
    double r[2]={0};
    for(int j=0;j<3;j++){
        double length=sqrt(matrix[j*4]*matrix[j*4]+matrix[j*4+1]*matrix[j*4+1]+matrix[j*4+2]*matrix[j*4+2]);
        if(length>0)for(int k=0;k<2;k++)r[k]+=matrix[j*4+k]*tr2_i16(normal+j*2)/length;
    }
    /* OpenGL eye Y is the opposite of the PS1 screen Y. */
    int u=((int)floor(r[0]/128)&255)^128;
    int y=(int)floor((-r[1]*15.0/8+30720)/256)&255;
    uv[0]=(64+u+.5f)/384.f;uv[1]=1-(y+.5f)/240.f;
}
static void reflection_close(void){
    if(reflection_screen)glDeleteTextures(1,&reflection_screen);
    reflection_screen=0;reflection_ready=reflection_width=reflection_height=0;
}
#endif
