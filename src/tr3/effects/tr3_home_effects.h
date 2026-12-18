#include "tr3_home_effects_sim.h"
#include "tr3_particle_trig.h"
#include "../render/tr3_ps1_extra_draw.h"
static void home_water_quad(int sprite,const double p[4][3],const int shade[4],int red){
    if(sprite<0 || (unsigned)sprite>=level->sprites.count)return;
    const uint8_t *sp=level->sprites.data+sprite*16;glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
    double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
    glBegin(GL_QUADS);for(int i=0;i<4;i++){float c=shade[i]/31.f;glColor3f(c,red?0:c,red?0:c);glTexCoord2d(u+(i==1 || i==2)*du,v+(i>=2)*dv);glVertex3dv(p[i]);}glEnd();
}
/* DrawGunFlash's local-origin sprite (40cd20, flags 3608383f,
   scale 192/256). The PC path sign-extends the low colour word before
   converting it to RGB555; preserve that executable quirk. */
static void home_gun_flash_sprite(void){
    int sprite=-1;for(unsigned i=0;i<level->sequences.count;i++){const uint8_t *s=level->sequences.data+i*8;if(tr3_u32(s)==299)sprite=tr3_i16(s+6);}
    if(sprite<0 || (unsigned)sprite>=level->sprites.count)return;
    const uint8_t *s=level->sprites.data+sprite*16;double m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);
    double x[2]={tr3_i16(s+8)*.75,tr3_i16(s+12)*.75},y[2]={tr3_i16(s+10)*.75,tr3_i16(s+14)*.75};
    double u=(s[2]+.5)/256.,v=(s[3]+.5)/256.,du=(tr3_u16(s+4)+1)/65536.-1/256.,dv=(tr3_u16(s+6)+1)/65536.-1/256.;
    glPushMatrix();glLoadIdentity();glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(s)]);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glColor3f(7/31.f,7/31.f,0);
    glBegin(GL_QUADS);for(int i=0;i<4;i++){int a=i==1 || i==2,b=i>=2;glTexCoord2d(u+a*du,v+b*dv);glVertex3d(m[12]+x[a],m[13]-y[b],m[14]);}glEnd();glPopMatrix();glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
}
/* DrawKayakWake 47f4c0: untextured additive strips, bright inner edge and
   half-strength outer edge. The controller owns all saved wake positions. */
static void home_kayak_wakes_draw(void){
 Tr3CourseSnapshot course;if(!tr3_home_course(&home,&course) || course.vehicle<0)return;const Tr3HomeItem *boat=tr3_home_item(&home,course.vehicle);const Tr3KayakWakes *wake=tr3_home_kayak_wakes(&home);if(!boat || (boat->object!=14 && boat->object!=15) || !wake || !wake->shade)return;
 glDisable(GL_TEXTURE_2D);glBegin(GL_QUADS);
 for(int side=0;side<2;side++){
  double angle=boat->yaw*PI/32768.,offset=side?128:-128;double old[2][3]={{boat->x+cos(angle)*offset,boat->y+(boat->object==15?0:32),boat->z-sin(angle)*offset},{boat->x+cos(angle)*offset,boat->y+(boat->object==15?0:32),boat->z-sin(angle)*offset}};int previous=64;
  for(int i=0;i<32;i++){const Tr3KayakWake *p=&wake->points[(wake->cursor-1-i)&31][side];if(!p->life)break;int life=p->life*(wake->shade<16?(int)wake->shade:16)/16,prior=previous*(wake->shade<16?(int)wake->shade:16)/16;
   glColor3f((prior>>2)/31.f,(prior>>2)/31.f,(prior>>2)/31.f);glVertex3dv(old[1]);glColor3f((prior>>1)/31.f,(prior>>1)/31.f,(prior>>1)/31.f);glVertex3dv(old[0]);
   glColor3f((life>>1)/31.f,(life>>1)/31.f,(life>>1)/31.f);glVertex3i(p->x[0],p->y,p->z[0]);glColor3f((life>>2)/31.f,(life>>2)/31.f,(life>>2)/31.f);glVertex3i(p->x[1],p->y,p->z[1]);
   for(int j=0;j<2;j++){old[j][0]=p->x[j];old[j][1]=p->y;old[j][2]=p->z[j];}previous=p->life;
  }
 }
 glEnd();glEnable(GL_TEXTURE_2D);
}
/* Owned DrawSub 468bfe calls the kayak wake renderer (47f4c0), which
   reads the separate kayak pool. Lud has no kayak wakes; do not render the
   UPV pool as a replacement. Propeller mist and bubbles remain visible. */
/* S_DrawBats 476420: the five original vertices and three textured faces. */
static void home_bats_draw(void){
 const Tr3Bat *bats=tr3_home_bats(&home);if(!bats || (unsigned)home_water_sprite>=level->sprites.count)return;
 static const int vertices[5][3]={{-192,0,-48},{-192,0,48},{96,0,0},{-144,0,-192},{-144,0,192}};
 static const int triangles[3][3]={{0,1,2},{3,0,2},{1,4,2}};
 const uint8_t *sp=level->sprites.data+home_water_sprite*16;double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT|GL_TEXTURE_BIT);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDepthMask(GL_TRUE);glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);glColor3f(1,20/31.f,12/31.f);
 for(int i=0;i<32;i++){const Tr3Bat *b=bats+i;if(!(b->flags&1))continue;glPushMatrix();glTranslated(b->x,b->y,b->z);glRotated(b->angle*360./4096,0,1,0);
  glBegin(GL_TRIANGLES);for(int t=0;t<3;t++){for(int j=0;j<3;j++){int n=triangles[t][j],phase=n<3?(b->phase-32)&63:b->phase;int flap=tr3_particle_trig[phase*128]>>(n<3?8:4);
   int right=t==0?j==1:t==1?j==0:j!=0,down=t==0?j!=0:j==2;glTexCoord2d(u+right*du,v+down*dv);glVertex3i(vertices[n][0],flap-512,vertices[n][2]);}}glEnd();glPopMatrix();
 }glPopAttrib();
}
/* DoSnow's three-vertex sprite, size clamp and RGB555 fade. */
static void home_snow_draw(void){
 if((start_level!=16 && start_level!=19) || home_water_sprite<0)return;
 const uint8_t *sp=level->sprites.data+home_water_sprite*16;double m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);
 double focal=visual_height/(2*tan(80*PI/360)*.75),u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);glPushMatrix();glLoadIdentity();glEnable(GL_TEXTURE_2D);glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
 for(int i=0;i<256;i++){
  const Tr3RainDrop *p=home_snow+i;if(!p->x)continue;int y=p->y>>2;
  double x=m[0]*p->x+m[4]*y+m[8]*p->z+m[12],cy=m[1]*p->x+m[5]*y+m[9]*p->z+m[13],d=-(m[2]*p->x+m[6]*y+m[10]*p->z+m[14]);if(d<128)continue;
  double particle_focal=focal/detail_particle_scale(visual_height);
  int size=(int)((p->vy>>3)*particle_focal)/(int)(d/4);if(size<4)size=4;if(size>16)size=16;int k=(size*21846)>>16;
  int c=(p->vy&7)<7?(p->vy&7):p->life>18?15:p->life;glColor3ub(tr3_gamma[c*8],tr3_gamma[c*8],tr3_gamma[c*8]);double a=k*d/particle_focal;
  glBegin(GL_TRIANGLES);glTexCoord2d(u+du,v);glVertex3d(x+a,cy+2*a,-d);glTexCoord2d(u+du,v+dv);glVertex3d(x+a,cy-a,-d);glTexCoord2d(u,v+dv);glVertex3d(x-2*a,cy-a,-d);glEnd();
 }glPopMatrix();glPopAttrib();
}
static void home_effects_draw(void){
    home_ps1_extra_draw();
    if(start_level==1 || start_level==9 || (detail_ps1_effects && tr3_ps1_extra_rain_level(start_level))){
        int unpacked_y=tr3_ps1_extra_rain_level(start_level);
        int wx=(tr3_visual_trig[home_hair.wind_angle]*home_hair.wind)>>12,wz=(tr3_visual_trig[home_hair.wind_angle+1]*home_hair.wind)>>12;
        glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT|GL_LINE_BIT);
        glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glEnable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glLineWidth((GLfloat)detail_particle_scale(visual_height));
        glBegin(GL_LINES);
        for(int i=0;i<256;i++){const Tr3RainDrop *p=home_rain+i;if(!p->x)continue;
            int y=unpacked_y?p->y:p->y>>2;
            glColor3ub(0,0,detail_ps1_effects?0:32);glVertex3i(p->x-4*wx,y-8*p->vy,p->z-4*wz);
            glColor3ub(48,64,detail_ps1_effects?64:96);glVertex3i(p->x,y,p->z);
        }
        glEnd();glPopAttrib();
    }
    if(home_water_sprite<0)return;
    home_snow_draw();
    home_bats_draw();
    glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
    home_kayak_wakes_draw();
    for(int i=0;i<16;i++){
        Tr3Ripple *r=home_ripples+i;if(!(r->flags&1))continue;int size=r->size*4,c=(r->init?r->init:r->life)>>(r->flags&16?2:1),shade[4]={c,c,c,c};
        double p[4][3]={{r->x-size,r->y,r->z-size},{r->x+size,r->y,r->z-size},{r->x+size,r->y,r->z+size},{r->x-size,r->y,r->z+size}};
        if(r->flags&32)for(int j=0;j<4;j++)shade[j]=((r->init?r->init:r->life)>>1)&31;
        home_water_quad(home_water_sprite+((r->flags&32)?0:9),p,shade,(r->flags&32)!=0);
    }
    for(int i=0;i<4;i++){
        Tr3Splash *s=home_splashes+i;if(!(s->flags&1))continue;
        for(int ring=0;ring<3;ring++){
            int sprite=ring==2 || (s->flags&(ring?8:4))?4+((visual_tick>>2)&3):8;
            for(int side=0;side<8;side++){
                int next=(side+1)&7,index[4]={side+8,next+8,next,side},a=s->life>>2,b=a-(s->life>>4),shade[4]={a,a,b,b};double p[4][3];
                for(int j=0;j<4;j++){Tr3SplashVertex *v=s->v+ring*16+index[j];p[j][0]=s->x+(v->x>>4);p[j][1]=s->y+v->y;p[j][2]=s->z+(v->z>>4);}
                home_water_quad(home_water_sprite+sprite,p,shade,0);
            }
        }
    }
    double m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);glPushMatrix();glLoadIdentity();
    double particle_scale=detail_particle_scale(visual_height);
    int particle_height=(int)lround(visual_height/particle_scale);
    double focal=particle_height/(2*tan(80*PI/360)*.75);
    int projection_width=(int)lround(visual_width/(visual_pixel_scale*particle_scale));
    for(int i=0;i<192;i++){
        Tr3Spark *s=home_sparks+i;if(!s->on || ((s->flags&8) && s->sprite>=level->sprites.count))continue;
        int x=s->x,y=s->y,z=s->z;if((s->flags&128) && s->fx<tr3_home_item_count(&home)){const Tr3HomeItem *p=tr3_home_item(&home,s->fx);if((p->object==44 || p->object==45) && (s->flags&4096)){int joint[3];tr3_home_tinnos_point(&home,s->fx,joint);x+=joint[0];y+=joint[1];z+=joint[2];}else if(p->object==50 && (s->flags&4096)){int joint[3];tr3_home_mines_point(&home,s->fx,joint);x+=joint[0];y+=joint[1];z+=joint[2];}else if(p->object==53 && (s->flags&4096)){int joint[3];tr3_home_thug_point(&home,s->fx,joint);x+=joint[0];y+=joint[1];z+=joint[2];}else if(p->object==58 && (s->flags&4096)){int joint[3];tr3_home_cleaner_point(&home,s->fx,s->pad[0],joint);x+=joint[0];y+=joint[1];z+=joint[2];}else if(p->object==49 && (s->flags&4096)){int joint[3];tr3_home_tony_point(&home,s->fx,s->pad[0]==7?20:23,joint);x+=joint[0];y+=joint[1];z+=joint[2];}else if(p->object==73 && (s->flags&4096)){int joint[3];tr3_home_tony_point(&home,s->fx,s->pad[0]==4?13:10,joint);x+=joint[0];y+=joint[1];z+=joint[2];}else{x+=p->x;y+=p->y;z+=p->z;}}if(s->flags&64){Tr3Bubble *b=home_bubbles+s->fx;x+=b->x;y+=b->y;z+=b->z;}
        double cx=m[0]*x+m[4]*y+m[8]*z+m[12],cy=m[1]*x+m[5]*y+m[9]*z+m[13],depth=-(m[2]*x+m[6]*y+m[10]*z+m[14]);if(depth<16)continue;
        int quad[8];if(!tr3_spark_quad(s,(int)(projection_width/2+cx*focal/depth),(int)(particle_height/2-cy*focal/depth),(int)depth,(int)focal,projection_width,particle_height,quad))continue;
        int colour=tr3_spark_colour(s,(int)depth);glColor3ub(tr3_gamma[(colour>>7)&248],tr3_gamma[(colour>>2)&248],tr3_gamma[(colour&31)*8]);
        if(s->blend==2 || s->blend==3){glEnable(GL_BLEND);glDisable(GL_ALPHA_TEST);}else{glDisable(GL_BLEND);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);}
        if(!(s->flags&8)){
            glDisable(GL_TEXTURE_2D);glBegin(GL_QUADS);for(int j=0;j<4;j++)glVertex3d((quad[j*2]-projection_width/2)*depth/focal,(particle_height/2-quad[j*2+1])*depth/focal,-depth);glEnd();glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);continue;
        }
        const uint8_t *sp=level->sprites.data+s->sprite*16;glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
        double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
        glBegin(GL_QUADS);for(int j=0;j<4;j++){glTexCoord2d(u+(j==1 || j==2)*du,v+(j>=2)*dv);glVertex3d((quad[j*2]-projection_width/2)*depth/focal,(particle_height/2-quad[j*2+1])*depth/focal,-depth);}glEnd();
    }
    glPopMatrix();
    glDepthMask(GL_TRUE);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
}

static void home_fish_draw(unsigned index){
    Tr3FishTriangle triangles[24];int count=tr3_home_fish(&home,index,triangles);if(!count)return;
    double view[16];glGetDoublev(GL_MODELVIEW_MATRIX,view);
    glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT|GL_TEXTURE_BIT);
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);
    for(int i=0;i<count;i++){
        Tr3FishTriangle *t=triangles+i;if((unsigned)t->sprite>=level->sprites.count)continue;
        /* S_DrawFish rejects a triangle with any vertex before Z=32. */
        int clipped=0;for(int j=0;j<3;j++){double z=-(view[2]*t->xyz[j][0]+view[6]*t->xyz[j][1]+view[10]*t->xyz[j][2]+view[14]);if(z<32 || (!j && z>20480))clipped=1;}if(clipped)continue;
        const uint8_t *sp=level->sprites.data+t->sprite*16;glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
        double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
        float colour=(t->colour>>3)/31.f;glColor3f(colour,colour,colour);
        glBegin(GL_TRIANGLES);for(int j=0;j<3;j++){int right=t->flip?j==1:j!=1,down=t->flip?j==2:j!=2;glTexCoord2d(u+right*du,v+down*dv);glVertex3iv(t->xyz[j]);}glEnd();
    }
    glPopAttrib();
}
static void home_tony_quad(int sprite,const int xyz[4][3],const uint32_t colours[4]){
 if((unsigned)sprite>=level->sprites.count)return;const uint8_t *sp=level->sprites.data+16*sprite;glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
 double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
 glBegin(GL_QUADS);for(int j=0;j<4;j++){uint32_t c=colours[j];glColor3ub(tr3_gamma[c&248],tr3_gamma[(c>>8)&248],tr3_gamma[(c>>16)&248]);glTexCoord2d(u+(j==1 || j==2)*du,v+(j>=2)*dv);glVertex3iv(xyz[j]);}glEnd();
}
static void home_tony_draw(const Tr3HomeItem *p){
 Tr3Tony *b=tr3_home_tony(&home);if(!b || (!b->explode && p->object!=36))return;
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glDisable(GL_LIGHTING);glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
 if(p->health<=0){tr3_home_tony_rings(&home);for(int i=0;i<6;i++){Tr3TonyRing *r=b->ring+i;if(!r->on)continue;
  glPushMatrix();glTranslated(r->x,r->y,r->z);glRotated(r->zrot*360./4096,0,0,1);glRotated(r->xrot*360./4096,1,0,0);
  for(int j=0;j<8;j++){int indices[]={j,(j+1)&7,8+((j+1)&7),8+j},xyz[4][3];uint32_t colours[4];for(int k=0;k<4;k++){const uint8_t *v=r->vertices+8*indices[k];xyz[k][0]=tr3_i16(v);xyz[k][1]=0;xyz[k][2]=tr3_i16(v+2);colours[k]=tr3_u32(v+4);}home_tony_quad(home_water_sprite+4+((b->phase>>4)&3),xyz,colours);}glPopMatrix();
 }}
 if(b->explode<=64)for(int row=0;row<4;row++)for(int j=0;j<8;j++){
  int indices[]={8*row+j,8*row+((j+1)&7),8*(row+1)+((j+1)&7),8*(row+1)+j},xyz[4][3];uint32_t colours[4];
  for(int k=0;k<4;k++){Tr3TonyShield *v=b->shield+indices[k];xyz[k][0]=p->x+v->x;xyz[k][1]=p->y+v->y;xyz[k][2]=p->z+v->z;colours[k]=v->colour;}home_tony_quad(home_water_sprite+18+((row+(b->phase>>3))&7),xyz,colours);
 }
 glPopAttrib();
}

static void home_puna_draw(unsigned index,const Tr3HomeItem *p){
 Tr3Puna *b=tr3_home_puna_draw(&home,index);if(!b)return;
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glDisable(GL_LIGHTING);glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
 for(int layer=0;layer<b->beam_count;layer++)if(b->beam_segments[layer]<0){glDisable(GL_TEXTURE_2D);glBegin(GL_LINE_STRIP);for(int n=0;n<=-b->beam_segments[layer];n++){uint32_t c=b->beam_colour[layer][n][0];glColor3ub(c&255,(c>>8)&255,(c>>16)&255);glVertex3iv(b->beam[layer][n][0]);}glEnd();glEnable(GL_TEXTURE_2D);}
 for(int layer=0;layer<b->beam_count;layer++)for(int n=0;n<b->beam_segments[layer];n++){int xyz[4][3];uint32_t colour[4];int vertices[4][2]={{n,0},{n,1},{n+1,1},{n+1,0}};for(int k=0;k<4;k++){memcpy(xyz[k],b->beam[layer][vertices[k][0]][vertices[k][1]],12);colour[k]=b->beam_colour[layer][vertices[k][0]][vertices[k][1]];}glDisable(GL_TEXTURE_2D);glBegin(GL_QUADS);for(int k=0;k<4;k++){uint32_t c=colour[k];glColor3ub(c&255,(c>>8)&255,(c>>16)&255);glVertex3iv(xyz[k]);}glEnd();}
 glPopAttrib();home_tony_draw(p);
}
static void home_sophia_draw(unsigned index,const Tr3HomeItem *p){
 (void)index;Tr3Tony *boss=tr3_home_tony(&home);if(!boss)return;if(boss->explode){home_tony_draw(p);return;}
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glDisable(GL_LIGHTING);glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
 for(int charge=1;charge>=0;charge--){const Tr3TonyRing *rings=tr3_home_sophia_rings(&home,charge);for(int i=0;i<(charge?6:3);i++){const Tr3TonyRing *r=rings+i;if(!r->on)continue;
  glPushMatrix();glTranslated(r->x,r->y,r->z);glRotated(r->zrot*360./4096,0,0,1);glRotated(r->xrot*360./4096,1,0,0);
  for(int j=0;j<8;j++){int ids[]={j,(j+1)&7,8+((j+1)&7),8+j},xyz[4][3];uint32_t colours[4];for(int k=0;k<4;k++){const uint8_t *v=r->vertices+8*ids[k];xyz[k][0]=tr3_i16(v);xyz[k][1]=0;xyz[k][2]=tr3_i16(v+2);colours[k]=tr3_u32(v+4);}home_tony_quad(home_water_sprite+4+((boss->phase>>4)&3),xyz,colours);}glPopMatrix();
 }}
 if(p->health<=0){glDisable(GL_TEXTURE_2D);for(int layer=0;layer<2;layer++){int points[62][3],colour[62];tr3_home_sophia_electric(&home,layer,points,colour);const int lengths[]={12,12,4,12,12,4};int at=0;for(int i=0;i<6;i++){glBegin(GL_LINE_STRIP);for(int j=0;j<=lengths[i];j++,at++){int c=colour[at];glColor3ub(0,c,c);glVertex3iv(points[at]);}glEnd();}}}
 glPopAttrib();
}
static void home_sophia_bolt_draw(const Tr3HomeItem *p){
 static const uint8_t normal[]={0,0,1,2,0,0,2,3,0,0,3,4,0,0,4,1,1,2,5,6,2,3,6,7,3,4,7,8,4,1,8,5,5,6,9,10,6,7,10,11,7,8,11,12,8,5,12,9,9,10,13,14,10,11,14,15,11,12,15,16,12,9,16,13,13,14,17,17,14,15,17,17,15,16,17,17,16,13,17,17};
 static const uint8_t charge[]={0,0,1,2,0,0,2,3,0,0,3,4,0,0,4,1,1,2,5,5,2,3,5,5,3,4,5,5,4,1,5,5};
 int points[18][3],shades[6],groups=tr3_home_sophia_bolt_mesh(p,points,shades);const uint8_t *indices=p->item_flags[2]?charge:normal;
 glPushAttrib(GL_ENABLE_BIT|GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT|GL_CURRENT_BIT);glDisable(GL_CULL_FACE);glDisable(GL_ALPHA_TEST);glDisable(GL_LIGHTING);glDisable(GL_TEXTURE_2D);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
 glBegin(GL_QUADS);for(int g=0;g<groups;g++)for(int face=0;face<4;face++)for(int k=0;k<4;k++){int corner=k<2?k:5-k,value=shades[g+(corner>=2)],at=indices[g*16+face*4+corner];glColor3ub(tr3_gamma[(value>>2)&248],tr3_gamma[value&248],tr3_gamma[(value>>1)&248]);glVertex3iv(points[at]);}glEnd();glPopAttrib();
}
