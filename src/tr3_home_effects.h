#include "tr3_home_effects_sim.h"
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
    glBegin(GL_QUADS);for(int i=0;i<4;i++){int a=i==1 || i==2,b=i>=2;glTexCoord2d(u+a*du,v+b*dv);glVertex3d(m[12]+x[a],m[13]-y[b],m[14]);}glEnd();glPopMatrix();glDepthMask(GL_TRUE);glDisable(GL_BLEND);
}
static void home_effects_draw(void){
    if(home_water_sprite<0)return;
    glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);glDisable(GL_CULL_FACE);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);glDepthMask(GL_FALSE);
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
    double focal=visual_height/(2*tan(80*PI/360)*.75);
    for(int i=0;i<192;i++){
        Tr3Spark *s=home_sparks+i;if(!s->on || ((s->flags&8) && s->sprite>=level->sprites.count))continue;
        int x=s->x,y=s->y,z=s->z;if(s->flags&64){Tr3Bubble *b=home_bubbles+s->fx;x+=b->x;y+=b->y;z+=b->z;}
        double cx=m[0]*x+m[4]*y+m[8]*z+m[12],cy=m[1]*x+m[5]*y+m[9]*z+m[13],depth=-(m[2]*x+m[6]*y+m[10]*z+m[14]);if(depth<16)continue;
        int quad[8];if(!tr3_spark_quad(s,(int)(visual_width/2+cx*focal/depth),(int)(visual_height/2-cy*focal/depth),(int)depth,(int)focal,visual_width,visual_height,quad))continue;
        int colour=tr3_spark_colour(s,(int)depth);glColor3ub(tr3_gamma[(colour>>7)&248],tr3_gamma[(colour>>2)&248],tr3_gamma[(colour&31)*8]);
        if(!(s->flags&8)){
            if(s->blend!=2 && s->blend!=3)glDisable(GL_BLEND);
            glDisable(GL_TEXTURE_2D);glBegin(GL_QUADS);for(int j=0;j<4;j++)glVertex3d((quad[j*2]-visual_width/2)*depth/focal,(visual_height/2-quad[j*2+1])*depth/focal,-depth);glEnd();glEnable(GL_TEXTURE_2D);glEnable(GL_BLEND);continue;
        }
        const uint8_t *sp=level->sprites.data+s->sprite*16;glBindTexture(GL_TEXTURE_2D,textures[tr3_u16(sp)]);
        double u=(sp[2]+.5)/256.,v=(sp[3]+.5)/256.,du=(tr3_u16(sp+4)+1)/65536.-1/256.,dv=(tr3_u16(sp+6)+1)/65536.-1/256.;
        glBegin(GL_QUADS);for(int j=0;j<4;j++){glTexCoord2d(u+(j==1 || j==2)*du,v+(j>=2)*dv);glVertex3d((quad[j*2]-visual_width/2)*depth/focal,(visual_height/2-quad[j*2+1])*depth/focal,-depth);}glEnd();
    }
    glPopMatrix();
    glDepthMask(GL_TRUE);glDisable(GL_BLEND);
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
