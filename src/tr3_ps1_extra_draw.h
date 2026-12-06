/* PS1 extra-effect geometry. Assets come from the selected level's sprite bank. */
static void home_ps1_extra_draw(void){
 if(!detail_ps1_effects || home_water_sprite<0 || (unsigned)(home_water_sprite+17)>=level->sprites.count)return;
 const uint8_t *sp=level->sprites.data+(home_water_sprite+17)*16;
 double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT|GL_POLYGON_BIT|GL_TEXTURE_BIT);
 glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glDepthMask(GL_FALSE);
 /* Reverse subtraction implements PS1 B-F, rather than multiplicative shading. */
 typedef void (APIENTRY *BlendEquation)(GLenum);
 BlendEquation equation=(BlendEquation)SDL_GL_GetProcAddress("glBlendEquation");
 {
  GLint previous=0x8006;if(equation){glGetIntegerv(0x8009,&previous);equation(0x800b);}glBlendFunc(GL_ONE,GL_ONE);
  glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1,-1);
  for(int i=0;i<32;i++){
   const Tr3Footprint *p=home_footprints+i;if(!p->life)continue;
   /* GPU textured modulation uses 128 as neutral, not 255. */
   float c=tr3_ps1_footprint_colour(p)/128.f;
   glPushMatrix();glTranslated(p->x,p->y,p->z);glRotated(p->yaw*360./65536,0,1,0);
   /* OpenGL 1.1 software contexts have no blend equation extension.
      Invert/add/invert gives max(B-F,0), including saturation, exactly as
      reverse subtraction; multiplicative shadow blending would be wrong. */
   for(int pass=0;pass<(equation?1:3);pass++){
    if(!equation && pass!=1){glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glBlendFunc(GL_ONE_MINUS_DST_COLOR,GL_ZERO);glColor3f(1,1,1);}
    else{glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glBlendFunc(GL_ONE,GL_ONE);glColor3f(c,c,c);}
    glBegin(GL_TRIANGLES);glTexCoord2d(u,v);glVertex3i(0,0,-64);glTexCoord2d(u+du,v);glVertex3i(-128,0,64);glTexCoord2d(u,v+dv);glVertex3i(128,0,64);glEnd();
   }
   glPopMatrix();
  }
  glDisable(GL_POLYGON_OFFSET_FILL);if(equation)equation((GLenum)previous);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);
 }
 if(tr3_ps1_debris_level(start_level)){
  double m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);glPushMatrix();glLoadIdentity();glBlendFunc(GL_ONE,GL_ONE);
  double focal=visual_height/(2*tan(80*PI/360)*.75)/detail_particle_scale(visual_height);
  for(int i=0;i<256;i++){
   const Tr3RainDrop *p=home_water_debris+i;if(!p->x)continue;int y=p->y>>2;
   double x=m[0]*p->x+m[4]*y+m[8]*p->z+m[12],cy=m[1]*p->x+m[5]*y+m[9]*p->z+m[13],d=-(m[2]*p->x+m[6]*y+m[10]*p->z+m[14]);
   if(d<32 || d>16384)continue;
   int size=(int)((p->vy>>3)*focal)/(int)(d/4);if(size<3)size=3;if(size>6)size=6;
   double a=(size/3)*d/focal;float c=tr3_ps1_debris_colour(p)/128.f;glColor3f(c,c,c);
   glBegin(GL_TRIANGLES);glTexCoord2d(u+du,v);glVertex3d(x+a,cy+2*a,-d);glTexCoord2d(u+du,v+dv);glVertex3d(x+a,cy-a,-d);glTexCoord2d(u,v+dv);glVertex3d(x-2*a,cy-a,-d);glEnd();
  }
  glPopMatrix();
 }
 glPopAttrib();
}
