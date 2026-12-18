/* The hardware quad dispatcher (409336) draws opaque faces immediately.
   Keyed faces go into the polygon sort list (40a780). Keep the vertices in
   eye space so animated objects can finish drawing before the list is flushed. */
enum MaskedKind { MASKED_POLYGON, MASKED_SPRITE, ADDITIVE_GLOW, BLENDED_SHADOW, HALF_POLYGON, HALF_SPRITE, HALF_COLOURED, REFLECTION };
typedef struct {double xyz[3];float uv[2];uint32_t rgb;} MaskedVertex;
typedef struct {
    MaskedVertex v[8];
    double depth;
    size_t order;
    GLuint page;
    int count,room;
    enum MaskedKind kind;
} MaskedFace;
static MaskedFace *masked_faces;
static size_t masked_count,masked_capacity;
static int collecting_masks;
static unsigned char *mesh_has_mask, *compiling_mask;

static MaskedFace *queue_face(int count,int room,GLuint page,enum MaskedKind kind){
    if(masked_count==masked_capacity){
        size_t capacity=masked_capacity?masked_capacity*2:256;
        MaskedFace *faces=realloc(masked_faces,capacity*sizeof *faces);
        if(!faces)return NULL;
        masked_faces=faces;masked_capacity=capacity;
    }
    MaskedFace *f=masked_faces+masked_count;
    f->order=masked_count++;f->count=count;f->room=room;f->page=page;
    f->kind=kind;f->depth=room>=0?-INFINITY:0;
    return f;
}
static void queue_vertex(MaskedFace *f,int j,const double m[16],double x,double y,double z,
                         uint32_t rgb,const uint8_t *uv){
    MaskedVertex *v=f->v+j;
    for(int k=0;k<3;k++)v->xyz[k]=m[k]*x+m[4+k]*y+m[8+k]*z+m[12+k];
    v->rgb=rgb;
    v->uv[0]=v->uv[1]=0;
    if(uv){v->uv[0]=tr2_texture_coord(uv);v->uv[1]=tr2_texture_coord(uv+2);}
    /* 40a8a0: rooms sort by their farthest vertex, meshes by mean depth. */
    if(f->room>=0)f->depth=fmax(f->depth,-v->xyz[2]);
    else f->depth-=v->xyz[2]/f->count;
}
static int masked_order(const void *left,const void *right){
    const MaskedFace *a=left,*b=right;
    if(a->depth!=b->depth)return a->depth>b->depth?-1:1;
    return a->order<b->order?-1:a->order>b->order;
}
static void room_scissor(unsigned room);
static void bias_room_overlap(void);
/* 40a780 / 40a859: clipped keyed quads become triangles (0,1,2)
   and (0,2,3), each with its own sort depth. An unclipped quad remains
   one sort entry. Let GL clip the resulting triangles after sorting. */
static void split_clipped_masks(void){
    GLdouble projection[16];glGetDoublev(GL_PROJECTION_MATRIX,projection);
    size_t count=masked_count;
    for(size_t i=0;i<count;i++)masked_faces[i].order*=2;
    for(size_t i=0;i<count;i++){
        MaskedFace original=masked_faces[i];
        if(original.count!=4 || (original.kind!=MASKED_POLYGON && original.kind!=HALF_POLYGON))continue;
        const double full[4]={-1,-1,1,1};
        const double *bounds=original.room>=0?room_rectangles[original.room]:full;
        int clipped=0;
        for(int j=0;j<4;j++){
            const double *v=original.v[j].xyz;double z=-v[2];
            if(z<16){clipped=1;break;}
            double x=v[0]*projection[0]/z,y=v[1]*projection[5]/z;
            if(x<bounds[0] || x>bounds[2] || y<bounds[1] || y>bounds[3])clipped=1;
        }
        if(!clipped)continue;
        MaskedFace *second=queue_face(3,original.room,original.page,original.kind);
        if(!second)continue;
        *second=original;second->count=3;second->v[1]=original.v[2];second->v[2]=original.v[3];
        MaskedFace *first=masked_faces+i;first->count=3;
        for(int part=0;part<2;part++){
            MaskedFace *f=part?second:first;f->depth=f->room>=0?-INFINITY:0;
            for(int j=0;j<3;j++)if(f->room>=0)f->depth=fmax(f->depth,-f->v[j].xyz[2]);else f->depth-=f->v[j].xyz[2]/3;
            f->order=original.order+part;
        }
    }
}
static void draw_masked_faces(void){
    if(!masked_count)return;
    for(size_t i=0;i<masked_count;i++)if(masked_faces[i].kind==REFLECTION){reflection_capture();break;}
    split_clipped_masks();
    qsort(masked_faces,masked_count,sizeof *masked_faces,masked_order);
    glPushAttrib(GL_ENABLE_BIT|GL_DEPTH_BUFFER_BIT|GL_POLYGON_BIT|GL_COLOR_BUFFER_BIT|
                 GL_TEXTURE_BIT|GL_CURRENT_BIT|GL_SCISSOR_BIT);
    glPushMatrix();glLoadIdentity();
    glDisable(GL_LIGHTING);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CW);
    glEnable(GL_POLYGON_OFFSET_FILL);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    int last_room=-2,last_kind=-1;
    for(size_t i=0;i<masked_count;i++){
        const MaskedFace *f=masked_faces+i;
        int room_changed=f->room!=last_room;
        if(room_changed){
            if(f->room>=0){glEnable(GL_SCISSOR_TEST);room_scissor((unsigned)f->room);}
            else{glDisable(GL_SCISSOR_TEST);}
            last_room=f->room;
        }
        if(room_changed || (int)f->kind!=last_kind){
            if(f->room<0 || f->kind==MASKED_SPRITE || f->kind==HALF_SPRITE)glEnable(GL_CLIP_PLANE0);else glDisable(GL_CLIP_PLANE0);
        }
        if((int)f->kind!=last_kind){
            if(f->kind==MASKED_SPRITE || f->kind==HALF_SPRITE || f->kind==ADDITIVE_GLOW)glDisable(GL_CULL_FACE);else glEnable(GL_CULL_FACE);
            if(f->kind==ADDITIVE_GLOW){
                glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,0);
                glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
                glDisable(GL_POLYGON_OFFSET_FILL);glDepthMask(GL_FALSE);
            }else if(f->kind>=HALF_POLYGON){
                glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
                glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.25f);
                if(f->kind==HALF_COLOURED)glDisable(GL_TEXTURE_2D);else glEnable(GL_TEXTURE_2D);
                if(f->kind==HALF_SPRITE)glDisable(GL_POLYGON_OFFSET_FILL);else bias_room_overlap();
            }else if(f->kind==BLENDED_SHADOW){
                glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
                glDisable(GL_ALPHA_TEST);glDisable(GL_TEXTURE_2D);glEnable(GL_BLEND);
                glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1,-1);glDepthMask(GL_FALSE);glColor4ub(0,0,0,128);
            }else{
                glEnable(GL_ALPHA_TEST);glAlphaFunc(GL_GREATER,.5f);glEnable(GL_TEXTURE_2D);
                glDisable(GL_BLEND);
                if(f->kind==MASKED_SPRITE || f->kind==HALF_SPRITE)glDisable(GL_POLYGON_OFFSET_FILL);else bias_room_overlap();
                glDepthMask(GL_FALSE);
            }
            last_kind=f->kind;
        }
        if(f->kind!=BLENDED_SHADOW)glBindTexture(GL_TEXTURE_2D,f->kind==REFLECTION?reflection_screen:f->page);
        glBegin(f->kind==BLENDED_SHADOW?GL_POLYGON:f->count==4?GL_QUADS:GL_TRIANGLES);
        for(int j=0;j<f->count;j++){
            const MaskedVertex *v=f->v+j;
            if(f->kind!=BLENDED_SHADOW){glColor4f(((v->rgb>>16)&255)/255.f,((v->rgb>>8)&255)/255.f,(v->rgb&255)/255.f,f->kind>=HALF_POLYGON?.5f:1.f);glTexCoord2fv(v->uv);}
            glVertex3dv(v->xyz);
        }
        glEnd();
    }
    glPopMatrix();glPopAttrib();masked_count=0;
}
