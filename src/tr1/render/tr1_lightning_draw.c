#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include "tr1_lightning_draw.h"
#include "../ai/enemies.h"
#include "../encounters/folly.h"
#include "lightning.h"
typedef struct LightningDrawState {
    TombLightning bolt;
    uint64_t tick;
    uint32_t pulse;
    int timer,ready;
    int32_t ends[3][3];
} LightningDrawState;
static LightningDrawState *lightning_states;
static size_t lightning_count;
void tr1_lightning_reset(void){
    free(lightning_states);lightning_states=NULL;lightning_count=0;
}
static void lightning_view_point(const GLdouble view[16],const int32_t world[3],int32_t point[3]){
    for(int axis=0;axis<3;axis++){
        double value=view[12+axis];
        for(int j=0;j<3;j++)value+=view[4*j+axis]*world[j];
        /* OpenGL looks down -Z with +Y up; DOS uses +Z forward and +Y down. */
        point[axis]=(int32_t)llround(value*(axis? -16384:16384));
    }
}
static void lightning_vertex(const int32_t p[3],double xoffset){
    glVertex3d(p[0]/16384.0+xoffset,-p[1]/16384.0,-p[2]/16384.0);
}
void tr1_lightning_draw(const TombObjects *objects,const TombObject *o,const TombVisual *visual,
                        const int16_t *sine_table,uint64_t render_tick,int settings_detail,int settings_full_colour){
    if(o<objects->items || o>=objects->items+objects->count)return;
    size_t index=(size_t)(o-objects->items);
    const TombCreature *c=objects->enemies->items+index;
    if(lightning_count!=objects->count){
        tr1_lightning_reset();lightning_states=calloc(objects->count,sizeof *lightning_states);
        if(!lightning_states)return;lightning_count=objects->count;
    }
    LightningDrawState *state=lightning_states+index;
    if(!(c->flags&1)){state->ready=0;return;}
    if(!state->ready || state->pulse!=c->touch || c->required>state->timer){
        memset(&state->bolt,0,sizeof state->bolt);
        state->pulse=c->touch;state->bolt.random=c->touch;
        state->ends[0][0]=c->target_x;state->ends[0][1]=c->target_y;state->ends[0][2]=c->target_z;
        uint32_t seed=c->touch;
        for(int branch=0;branch<2;branch++){
            state->bolt.branch[branch]=tomb_lightning_random(&seed)*7/32767;
            memcpy(state->ends[branch+1],state->ends[0],sizeof state->ends[0]);
            state->ends[branch+1][0]+=tomb_lightning_random(&seed)*1024/32767;
            state->ends[branch+1][2]+=tomb_lightning_random(&seed)*1024/32767;
        }
        state->ready=1;state->tick=UINT64_MAX;
    }
    /* Advance once per game tick so high refresh rates and stereo views
       cannot multiply the original 30 Hz lightning motion. */
    if(state->tick!=render_tick){
        tomb_lightning_step(&state->bolt);state->tick=render_tick;
    }
    state->timer=c->required;
    GLdouble view[16];glGetDoublev(GL_MODELVIEW_MATRIX,view);
    int32_t origin[3],start[3],ends[3][3];
    if(!tomb_folly_lightning_origin(visual,&o->actor,sine_table,origin))return;
    lightning_view_point(view,origin,start);
    for(int i=0;i<3;i++)lightning_view_point(view,state->ends[i],ends[i]);
    TombLightningSegment segments[24];
    int count=tomb_lightning_build(&state->bolt,start,(const int32_t (*)[3])ends,segments);
    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_LINE_BIT|GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT|GL_LIGHTING_BIT);
    glDisable(GL_TEXTURE_2D);glDisable(GL_BLEND);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);
    glDepthMask(GL_FALSE);glLineWidth(1);
    if(settings_full_colour){
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glShadeModel(GL_SMOOTH);
    }
    float colours[2][3]={{0,0,1},{1,1,1}};
    if(!settings_full_colour && !visual->rgba_tiles){
        for(int colour=0;colour<2;colour++){
            int best=0,distance=INT_MAX;
            for(int entry=0;entry<256;entry++){
                int sum=0;
                for(int channel=0;channel<3;channel++){
                    int delta=visual->palette[entry*3+channel]-(int)(colours[colour][channel]*63);
                    sum+=delta*delta;
                }
                if(sum<distance){distance=sum;best=entry;}
            }
            for(int channel=0;channel<3;channel++)colours[colour][channel]=visual->palette[best*3+channel]/63.f;
        }
    }
    glMatrixMode(GL_MODELVIEW);glPushMatrix();glLoadIdentity();
    for(int i=0;i<count;i++){
        TombLightningSegment *segment=segments+i;
        if(segment->a[2]<10*16384 || segment->b[2]<10*16384)continue;
        /* DOS InsertLightning 10b28 projects a blue strip and white centre.
           Full resolution enlarges the DOS High reference presentation. */
        int reference_width=settings_detail==0?320:settings_detail==3?384:640;
        double thickness=(double)(reference_width/(segment->branch?16:6));
        if(settings_full_colour){
            /* 3dfx TOMB.EXE 587d8: two Gouraud strips meet at a white
               centre, with blue outer edges and source-alpha blending.
               Renderer setup 5621f supplies constant alpha 127/255. */
            const float alpha=127.f/255.f;
            glBegin(GL_QUADS);
            glColor4f(0,0,1,alpha);lightning_vertex(segment->a,0);
            glColor4f(1,1,1,alpha);lightning_vertex(segment->a,thickness*.5);
            lightning_vertex(segment->b,thickness*.5);
            glColor4f(0,0,1,alpha);lightning_vertex(segment->b,0);
            glColor4f(1,1,1,alpha);lightning_vertex(segment->a,thickness*.5);
            glColor4f(0,0,1,alpha);lightning_vertex(segment->a,thickness);
            lightning_vertex(segment->b,thickness);
            glColor4f(1,1,1,alpha);lightning_vertex(segment->b,thickness*.5);
            glEnd();continue;
        }
        glColor3fv(colours[0]);glBegin(GL_QUADS);
        lightning_vertex(segment->a,0);lightning_vertex(segment->a,thickness);
        lightning_vertex(segment->b,thickness);lightning_vertex(segment->b,0);glEnd();
        glColor3fv(colours[1]);glBegin(GL_LINES);
        lightning_vertex(segment->a,thickness*.5);lightning_vertex(segment->b,thickness*.5);glEnd();
    }
    glPopMatrix();glPopAttrib();
}
