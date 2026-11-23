/* Deferred additive faces, sorted back-to-front in camera space. */
typedef struct {double p[4][3];float uv[4][2],colour[4][4];double depth;unsigned texture;int count,double_sided,clipped,clip[4];} Tr3BlendFace;
static Tr3BlendFace *blend_faces;static size_t blend_count,blend_capacity;
static Tr3BlendFace *blend_current;static double blend_matrix[16];
static void visual_face_begin(int count,unsigned texture,int double_sided){
    blend_current=NULL;
    if(visual_mesh || home_phase==HOME_PLAY || home_phase==HOME_INVENTORY){
        const uint8_t *p=level->textures.data+mapped_texture(texture)*20;
        if(tr3_u16(p)>=2){
            if(blend_count==blend_capacity){size_t n=blend_capacity?blend_capacity*2:1024;void *next=realloc(blend_faces,n*sizeof *blend_faces);if(next){blend_faces=next;blend_capacity=n;}}
            if(blend_count<blend_capacity){blend_current=blend_faces+blend_count++;memset(blend_current,0,sizeof *blend_current);blend_current->count=count;blend_current->texture=texture;blend_current->double_sided=double_sided;blend_current->clipped=glIsEnabled(GL_SCISSOR_TEST);glGetIntegerv(GL_SCISSOR_BOX,blend_current->clip);glGetDoublev(GL_MODELVIEW_MATRIX,blend_matrix);return;}
        }
    }
    glBegin(count==4?GL_QUADS:GL_TRIANGLES);
}
static void visual_face_vertex(int j,double x,double y,double z){
    if(!blend_current){glVertex3d(x,y,z);return;}
    for(int i=0;i<3;i++)blend_current->p[j][i]=blend_matrix[i]*x+blend_matrix[4+i]*y+blend_matrix[8+i]*z+blend_matrix[12+i];
    blend_current->depth-=blend_current->p[j][2]/blend_current->count;
    GLfloat uv[4];glGetFloatv(GL_CURRENT_TEXTURE_COORDS,uv);blend_current->uv[j][0]=uv[0];blend_current->uv[j][1]=uv[1];glGetFloatv(GL_CURRENT_COLOR,blend_current->colour[j]);
}
static void visual_face_end(void){if(!blend_current)glEnd();blend_current=NULL;}
static int visual_blend_compare(const void *a,const void *b){double delta=((const Tr3BlendFace *)b)->depth-((const Tr3BlendFace *)a)->depth;return delta>0?1:delta<0?-1:0;}
static void visual_blend_draw(void){
    qsort(blend_faces,blend_count,sizeof *blend_faces,visual_blend_compare);
    glPushMatrix();glLoadIdentity();glDisable(GL_SCISSOR_TEST);
    for(size_t i=0;i<blend_count;i++){
        const Tr3BlendFace *f=blend_faces+i;set_texture((uint16_t)f->texture);face_sides(f->double_sided);
        if(f->clipped){glEnable(GL_SCISSOR_TEST);glScissor(f->clip[0],f->clip[1],f->clip[2],f->clip[3]);}else glDisable(GL_SCISSOR_TEST);
        glBegin(f->count==4?GL_QUADS:GL_TRIANGLES);for(int j=0;j<f->count;j++){glColor4fv(f->colour[j]);glTexCoord2fv(f->uv[j]);glVertex3dv(f->p[j]);}glEnd();
    }
    glPopMatrix();glDisable(GL_SCISSOR_TEST);glDepthMask(GL_TRUE);glDisable(GL_BLEND);blend_count=0;
}
