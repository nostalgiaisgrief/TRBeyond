/* PS1 SLUS_001.52 uses the same display texture for crystals and Midas.
   Capture once per view, before the first reflective mesh. */
enum { REFLECT_CRYSTAL=-6, REFLECT_GOLD=-7 };
static GLuint reflection_scene;
static int reflection_scene_ready,reflection_width,reflection_height;
static void bind_reflection_scene(void){
    if(!reflection_scene)glGenTextures(1,&reflection_scene);
    glBindTexture(GL_TEXTURE_2D,reflection_scene);
    if(reflection_scene_ready)return;
    GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);
    if(reflection_width!=viewport[2] || reflection_height!=viewport[3]){
        reflection_width=viewport[2];reflection_height=viewport[3];
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,reflection_width,reflection_height,0,GL_RGB,GL_UNSIGNED_BYTE,NULL);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,0x812f /* GL_CLAMP_TO_EDGE */);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,0x812f /* GL_CLAMP_TO_EDGE */);
    }
    glCopyTexSubImage2D(GL_TEXTURE_2D,0,0,0,viewport[0],viewport[1],reflection_width,reflection_height);
    reflection_scene_ready=1;
}
static void draw_mesh_effect(const TombMeshView *m,int world_space,int reflection) {
    if(!settings_ps1_extra_effects)reflection=0;
    int interpolated=0;
    if(render_track<render_count){
        int slot=render_node++,identity=(int)(m-visual->meshes);float matrix[16];
        if(render_recording){glGetFloatv(GL_MODELVIEW_MATRIX,matrix);tomb_render_record(render_tracks+render_track,render_tick,slot,render_parent,identity,matrix);return;}
        if(tomb_render_sample(render_tracks+render_track,render_tick,slot,identity,camera_alpha,matrix)){
            glPushMatrix();glLoadMatrixd(lighting_view);glMultMatrixf(matrix);interpolated=1;
        }
    }
    GLdouble matrix[16];glGetDoublev(GL_MODELVIEW_MATRIX,matrix);
    /* DOS polygon winding rejection (e.g. 41981); screen Y is inverted here. */
    glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CW);
    int32_t rotation[9],local[3];
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)rotation[i*3+j]=(int32_t)lround(matrix[j*4+i]*16384);
    tomb_light_vector(&model_light,rotation,local);
    light_UseProgram(shade_program);lighting_options(0);light_Uniform1i(shade_laura,laura_mesh+1);light_ActiveTexture(0x84c1);glBindTexture(GL_TEXTURE_2D,tiles[visual->tile_count*2]);light_ActiveTexture(0x84c0);
    int room_far=m->vertex_stride==8 && settings_draw_distance==0;
    int mesh_depth=world_space?(int)floor(-matrix[14]):0;
    light_Uniform1i(shade_room_far,room_far);
    int warp=settings_water_style!=0 && m->vertex_stride==8 && (water_eye!=water_room);
    light_Uniform1i(shade_water,water_tint(m->vertex_stride==8?water_room:water_object));light_Uniform1i(shade_warp,warp);
    for(int group=0;group<4;group++) {
        int n=(group%2)?3:4;
        for(size_t f=0;f<m->face_count[group];f++) {
            const unsigned char *face=m->faces[group]+f*(n+1)*2;
            if(room_far){
                int beyond=0;
                for(int j=0;j<n;j++){
                    const unsigned char *p=m->vertices+u16(face+2*j)*m->vertex_stride;
                    int depth=(int)floor(-(matrix[2]*s16(p)+matrix[6]*s16(p+2)+matrix[10]*s16(p+4)+matrix[14]));
                    beyond+=depth>20480;
                }
                /* DOS room faces reject only when every vertex is beyond far. */
                if(beyond==n)continue;
            }
            unsigned material=u16(face+2*n);
            const unsigned char *texture=NULL;
            if(reflection){
                glEnable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);bind_reflection_scene();
            }else if(group<2) {
                texture=visual->textures+20*tomb_visual_texture(visual,material&32767,effect_ticks);
                glEnable(GL_TEXTURE_2D);
                glBindTexture(GL_TEXTURE_2D,tiles[(lighting_rgba()?0:visual->tile_count)+(u16(texture+2)&32767)]);
                lighting_filter();
                if(settings_texture_filtering){
                    unsigned lo[2]={65535,65535},hi[2]={0,0};
                    for(int j=0;j<n;j++)for(int c=0;c<2;c++){unsigned v=u16(texture+4+j*4+c*2)>>8;if(v<lo[c])lo[c]=v;if(v>hi[c])hi[c]=v;}
                    light_Uniform4f(shade_bounds,(lo[0]+.5f)/256,(lo[1]+.5f)/256,(hi[0]+.5f)/256,(hi[1]+.5f)/256);
                }
                if(u16(texture)==1) glEnable(GL_ALPHA_TEST); else glDisable(GL_ALPHA_TEST);
            } else { glDisable(GL_TEXTURE_2D); glDisable(GL_ALPHA_TEST); }
            int water_surface=texture && water_draw_room!=SIZE_MAX && m->vertex_stride==8 && tomb_visual_water_face(visual,water_draw_room,face,n);
            int translucent=texture && (water_surface?water_ps1_colour():visual->rgba_tiles && u16(texture)==2);
            /* PS1 ABR 0: half foreground plus half background, after opaque geometry. */
            if(m->vertex_stride==8 && translucent!=room_translucent_pass)continue;
            light_Uniform1i(shade_surface,translucent);
            if(water_surface && !translucent)glEnable(GL_ALPHA_TEST);
            light_Uniform1i(shade_material,reflection?reflection:texture?(lighting_rgba()?-4:-1):(int)(material&255));
            if(translucent){glDisable(GL_ALPHA_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);}
            glBegin(n==4?GL_QUADS:GL_TRIANGLES);
            for(int j=0;j<n;j++) {
                unsigned index=u16(face+2*j);
                const unsigned char *p=m->vertices+index*m->vertex_stride;
                int shade,depth=mesh_depth;
                if(world_space && settings_draw_distance==DRAW_SMOOTH_FOG){
                    double x=s16(p),y=s16(p+2),z=s16(p+4);
                    depth=tomb_mesh_camera_distance(matrix,x,y,z);
                }else if(m->vertex_stride==8){
                    depth=(int)floor(-(matrix[2]*s16(p)+matrix[6]*s16(p+2)+matrix[10]*s16(p+4)+matrix[14]));
                }
                if(m->vertex_stride==8){
                    shade=s16(p+6);
                    if(settings_draw_distance==0)shade=tomb_light_room_depth(shade,depth);
                    else if(extended_fog_enabled())shade=max_distance_fog_shade(shade,depth);
                    if(water_room)shade=tomb_water_effect_shade(&water_effect,m->vertex_count-index,effect_ticks,shade);
                }else{
                    shade=tomb_light_vertex(m,index,&model_light,local);
                    if(extended_fog_enabled())shade=max_distance_fog_shade(shade,depth);
                }
                float dx=0,dy=0;
                if(warp){
                    double depth=-(matrix[2]*s16(p)+matrix[6]*s16(p+2)+matrix[10]*s16(p+4)+matrix[14]);
                    if(depth>=10){
                        double scale=height/480.0;int ox,oy;
                        /* Keep wave phase attached to the world, not projected
                           pixels: camera motion must not advance the wave.
                           Shared vertices across room boundaries use the same phase. */
                        const TombRoom *room=level->rooms+water_draw_room;
                        int wx=room->x+s16(p),wy=s16(p+2),wz=room->z+s16(p+4);
                        tomb_water_effect_offset(&water_effect,effect_ticks,
                            tomb_asr(wx,7)+tomb_asr(wz,8),
                            tomb_asr(wy,7)+tomb_asr(wz,7),&ox,&oy);
                        dx=(float)(ox*scale*render_pixel_scale/width);dy=(float)(-oy*scale/height);
                    }
                }
                glColor3f((float)(shade<0?0:shade>8191?8191:shade)/8192.f,.5f+dx,.5f+dy);
                /* PS1 UVs use quad-strip order even though converted faces
                   use perimeter order. Triangles retain their three UVs. */
                int uv=visual->level->asset.edition==2 && n==4 && j>=2?5-j:j;
                if(reflection){
                    const unsigned char *normal=m->normals && index<m->normal_count?m->normals+index*6:NULL;
                    double x=normal?s16(normal):0,y=normal?s16(normal+2):0,z=normal?s16(normal+4):0;
                    double u=128+floor((matrix[0]*x+matrix[4]*y+matrix[8]*z)/128);
                    double v=128-floor((matrix[1]*x+matrix[5]*y+matrix[9]*z)/128);
                    glTexCoord2d(u,v);
                }else if(texture)glTexCoord2f(u16(texture+4+uv*4)/65536.f,u16(texture+6+uv*4)/65536.f);
                glVertex3f((float)s16(p),(float)s16(p+2),(float)s16(p+4));
            }
            glEnd();
            if(translucent){glDisable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_TRUE);}
        }
    }
    light_Uniform1i(shade_surface,0);light_Uniform1i(shade_room_far,0);glDisable(GL_CULL_FACE);light_Uniform1i(shade_laura,0);light_UseProgram(0);if(interpolated)glPopMatrix();
}

static void draw_mesh(const TombMeshView *m,int world_space){draw_mesh_effect(m,world_space,0);}
