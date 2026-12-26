/* Shadow sizes written by the PC object setup routine at 43a530. */
static int shadow_size(int id){
    if(level && level->golden_mask && id==53)return 0;
    if(id==0)return 160;
    if(id==214 || id==260)return 64;
    if((id>=15 && id<=21) || id==25 || (id>=28 && id<=34) ||
       (id>=36 && id<=39) || id==41 || id==43 || id==45 ||
       (id>=47 && id<=51) || id==53 || id==54)return 128;
    return 0;
}
/* DrawDummyItem (42a120) assignments for placed helpers in Tomb2.exe:
   43bb3c/43bb5b, 43bc87, 43c6f1 and 43c72d..43c793.
   Lara (object 0) has a separate drawing path. */
static int dummy_draw_item(int id){
    switch(id){
    case 213: case 215: case 216: case 243: case 244: case 251:
    case 253: case 257: case 258: case 262: case 264:return 1;
    default:return 0;
    }
}
#include "tr2_home_interpolation.h"
static void draw_room(uint32_t i){
    const Tr2Room *r=level->rooms+i;
    room_faces(r,r->quads,4);room_faces(r,r->triangles,3);
}
static int static_visible(unsigned room,const uint8_t *placement,const uint8_t *definition){
    /* Static definitions contain visual bounds at +6, collision bounds at
       +18 and flags at +30. TR2 tests flag 2 before doing any mesh work. */
    if(!(tr2_u16(definition+30)&2))return 0;
    int16_t bounds[6];for(int i=0;i<6;i++)bounds[i]=tr2_i16(definition+6+i*2);
    double angle=tr2_u16(placement+12)*(2*PI/65536),c=cos(angle),s=sin(angle);
    int32_t matrix[12];
    for(int row=0;row<3;row++){
        /* OpenGL's view has upward Y and backward Z; TR2 uses the opposite. */
        double sign=row? -1:1;
        matrix[row*4]=(int32_t)llround(sign*(render_view[row]*c-render_view[8+row]*s)*16384);
        matrix[row*4+1]=(int32_t)llround(sign*render_view[4+row]*16384);
        matrix[row*4+2]=(int32_t)llround(sign*(render_view[row]*s+render_view[8+row]*c)*16384);
        double translation=render_view[12+row];
        for(int j=0;j<3;j++)translation+=render_view[j*4+row]*tr2_i32(placement+j*4);
        /* Keep extreme transforms conservatively rather than overflow while
           adapting the interpolated camera to the original fixed-point test. */
        if(fabs(translation)>=131072)return 1;
        matrix[row*4+3]=(int32_t)llround(sign*translation*16384);
    }
    double fov=world.cinematic_active?view_fov:80;
    int perspective=(int)(height/(2*tan(fov*PI/360)*.75));
    const double *r=room_rectangles[room];
    int view_width=(int)lround(width/render_pixel_scale);
    int clip[4]={(int)floor((r[0]+1)*view_width*.5),(int)ceil((r[2]+1)*view_width*.5),
        (int)floor((1-r[3])*height*.5),(int)ceil((1-r[1])*height*.5)};
    return tr2_render_bounds(bounds,matrix,perspective,20*16384,(int64_t)(render_far_distance()*16384),view_width/2,height/2,view_width-1,height-1,clip)!=0;
}
static void room_statics(uint32_t i){
        const Tr2Room *r=level->rooms+i;
        for(uint32_t j=0;j<r->statics.count;j++){
            const uint8_t *p=r->statics.data+j*20;uint16_t id=tr2_u16(p+18);
            for(uint32_t k=0;k<level->statics.count;k++){
                const uint8_t *s=level->statics.data+k*32;if(tr2_u32(s)!=id)continue;
                if(!static_visible(i,p,s))break;
                uint16_t mesh=tr2_u16(s+4);if(mesh>=level->mesh_offsets.count)continue;
                int shade=placement_shade(r,p+14);
                object_light((int)i,tr2_i32(p),tr2_i32(p+4),tr2_i32(p+8),shade);
                glPushMatrix();load_view_origin(tr2_i32(p),tr2_i32(p+4),tr2_i32(p+8));
                glRotatef(tr2_u16(p+12)*(360.f/65536),0,1,0);draw_mesh(mesh);glPopMatrix();
            }
        }
}
static void upload_pages(const Tr2Level *assets,GLuint *pages,int tinted){
    glGenTextures((GLsizei)assets->tile_count,pages);uint8_t pixels[256*256*4];
    for(uint32_t tile=0;tile<assets->tile_count;tile++){
        for(int i=0;i<65536;i++){
            uint16_t c=tr2_u16(assets->tiles16+tile*131072+i*2);
            pixels[i*4]=(uint8_t)(((c>>10)&31)*255/31);pixels[i*4+1]=(uint8_t)(((c>>5)&31)*255/31);
            pixels[i*4+2]=(uint8_t)((c&31)*255/31);pixels[i*4+3]=(c&0x8000)?255:0;
            if(tinted)for(int k=0;k<3;k++)pixels[i*4+k]=tr2_water_channel((c>>(10-k*5))&31,level->water_tint[k]);
        }
        tr2_texture_filter(pages[tile],texture_filtering);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812f /* GL_CLAMP_TO_EDGE */);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,256,256,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    }
}
/* A reflective mesh excludes the entire model, including uncoated parts. */
static uint8_t reflective_models[265];
static int reflective_model(unsigned id){
    return id<sizeof reflective_models && reflective_models[id];
}
static void init_geometry(void){
    memset(reflective_models,0,sizeof reflective_models);
    for(uint32_t i=0;i<level->models.count;i++){
        const uint8_t *m=level->models.data+i*18;
        unsigned id=tr2_u32(m);
        if(id>=sizeof reflective_models)continue;
        for(unsigned j=0;j<tr2_u16(m+4);j++){
            if(tr2_reflective_face(level,tr2_u16(m+6)+j,0,-1)){reflective_models[id]=1;break;}
        }
    }
    upload_pages(level,textures,0);upload_pages(level,water_textures,1);
    mesh_lists=glGenLists((GLsizei)level->mesh_offsets.count);
    water_mesh_lists=glGenLists((GLsizei)level->mesh_offsets.count);
    for(uint32_t i=0;i<level->mesh_offsets.count;i++){
        const uint8_t *mesh=level->mesh_data.data+tr2_u32(level->mesh_offsets.data+4*i);
        double radius2=0;
        for(int j=0;j<tr2_u16(mesh+10);j++){
            const uint8_t *v=mesh+12+j*6;
            double x=tr2_i16(v),y=tr2_i16(v+2),z=tr2_i16(v+4);
            radius2=fmax(radius2,x*x+y*y+z*z);
        }
        mesh_radius[i]=sqrt(radius2);compile_mesh(i);
    }
}
void tr2_home_texture_filtering(int enabled){
    texture_filtering=!!enabled;
    if(weapon_assets)for(unsigned i=0;i<weapon_assets->tile_count;i++){tr2_texture_filter(weapon_textures[i],texture_filtering);tr2_texture_filter(weapon_water_textures[i],texture_filtering);}
    if(level)for(uint32_t tile=0;tile<level->tile_count;tile++){tr2_texture_filter(textures[tile],texture_filtering);tr2_texture_filter(water_textures[tile],texture_filtering);}
}
static void camera_matrix(void){
    double f[3]={sin(heading)*cos(pitch),sin(pitch),cos(heading)*cos(pitch)};
    double r[3]={cos(heading),0,-sin(heading)},u[3]={r[1]*f[2]-r[2]*f[1],r[2]*f[0]-r[0]*f[2],r[0]*f[1]-r[1]*f[0]},m[16]={0};
    for(int i=0;i<3;i++){m[4*i]=r[i];m[4*i+1]=u[i];m[4*i+2]=-f[i];m[12]-=r[i]*eye[i];m[13]-=u[i]*eye[i];m[14]+=f[i]*eye[i];}
    m[15]=1;
    if(world.cinematic_active){double c=cos(view_roll*PI/180),s=sin(view_roll*PI/180);
        for(int i=0;i<4;i++){double x=m[4*i],y=m[4*i+1];m[4*i]=c*x-s*y;m[4*i+1]=s*x+c*y;}}
    memcpy(render_view,m,sizeof m);glLoadMatrixd(m);
}
/* Optional inventory-model presentation; collection still uses the original
   world item. Like TR1B, centre the model and rest its bounds on the support. */
static int draw_pickup_model(const Tr2Object *o,unsigned index){
    int visual=tr2_inventory_model(o->id);
    if(visual==o->id)return 0;
    const uint8_t *frame=tr2_model_static_frame(level,(unsigned)visual);if(!frame)return 0;
    int bounds[6];for(int i=0;i<6;i++)bounds[i]=tr2_i16(frame+i*2);
    double cx=(bounds[0]+bounds[1])*.5,cz=(bounds[4]+bounds[5])*.5;
    const Tr2Actor *a=&o->pose;int yaw=a->yaw;
    if(index<level->items.count)yaw=tr2_i16(level->items.data+index*24+16);
    double sn=tr2_sin(yaw)/16384.0,cs=tr2_cos(yaw)/16384.0,support=a->y;
    Tr2Height h;
    if(tr2_query(level,a->x,a->y,a->z,a->room,&h,NULL) && abs(h.floor-a->y)<32){
        for(int x=0;x<2;x++)for(int z=0;z<2;z++){
            double dx=bounds[x]-cx,dz=bounds[4+z]-cz;
            int px=a->x+(int)lround(dx*cs+dz*sn),pz=a->z+(int)lround(dz*cs-dx*sn);
            if(tr2_query(level,px,a->y,pz,a->room,&h,NULL) && abs(h.floor-a->y)<256 && h.floor<support)support=h.floor;
        }
    }
    object_light_at_depth(a->room,a->x,(int)(support+(bounds[2]-bounds[3])*.5),a->z,-1,fog_depth(a->x,a->y,a->z));
    render_entry=NULL;model_creature=NULL;
    model((unsigned)visual,-3,0,a->x-cx*cs-cz*sn,support-2-bounds[3],a->z-cz*cs+cx*sn,
          yaw*(360.0/65536),UINT64_MAX,0,0,0);
    return 1;
}
static void sprite(int index,int x,int y,int z,int shade,int clip_room){
    if((uint32_t)index>=level->sprites.count)return;
    /* Hardware sprites (40b9b6..40b9d9) temporarily clear water tint.
       Keep their authored/dynamic lighting and fog, without colour tint. */
    uint32_t rgb=tr2_shade_rgb(shade,0);
    const uint8_t *p=level->sprites.data+index*16;unsigned tile=tr2_u16(p);if(tile>=level->tile_count)return;
    /* Root 40c030/40b6a0 projects a screen rectangle at one shared depth.
       Construct it in view space: independently transformed world-space
       corners can round to different depths and fight with stacked sprites. */
    GLdouble view[16];glGetDoublev(GL_MODELVIEW_MATRIX,view);
    double cx=view[0]*x+view[4]*y+view[8]*z+view[12];
    double cy=view[1]*x+view[5]*y+view[9]*z+view[13];
    double cz=view[2]*x+view[6]*y+view[10]*z+view[14];
    int xs[4]={tr2_i16(p+8),tr2_i16(p+12),tr2_i16(p+12),tr2_i16(p+8)},ys[4]={tr2_i16(p+10),tr2_i16(p+10),tr2_i16(p+14),tr2_i16(p+14)};
    float u0=(p[2]+.5f)/256.f,v0=(p[3]+.5f)/256.f,u1=(p[2]+tr2_u16(p+4)/256.f-.5f)/256.f,v1=(p[3]+tr2_u16(p+6)/256.f-.5f)/256.f;
    MaskedFace *face=collecting_masks?queue_face(4,clip_room,textures[tile],texture_effects && tr2_transparent_sprite(level,index)?HALF_SPRITE:MASKED_SPRITE):NULL;
    if(face){
        face->depth=-cz;
        for(int i=0;i<4;i++){
            MaskedVertex *v=face->v+i;
            v->xyz[0]=cx+xs[i];v->xyz[1]=cy-ys[i];v->xyz[2]=cz;
            v->uv[0]=(i==0 || i==3)?u0:u1;v->uv[1]=i<2?v0:v1;v->rgb=rgb;
        }
        return;
    }
    glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT);glDisable(GL_LIGHTING);glDisable(GL_CULL_FACE);glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glBindTexture(GL_TEXTURE_2D,textures[tile]);
    glColor3ub((GLubyte)(rgb>>16),(GLubyte)(rgb>>8),(GLubyte)rgb);
    glPushMatrix();glLoadIdentity();
    glBegin(GL_QUADS);for(int i=0;i<4;i++){glTexCoord2f(i==0 || i==3?u0:u1,i<2?v0:v1);glVertex3d(cx+xs[i],cy-ys[i],cz);}glEnd();glPopMatrix();glPopAttrib();
}
static int sprite_index(int id){
    for(uint32_t i=0;i<level->sequences.count;i++){const uint8_t *s=level->sequences.data+i*8;if(tr2_i32(s)==id)return tr2_u16(s+6);}return -1;
}
