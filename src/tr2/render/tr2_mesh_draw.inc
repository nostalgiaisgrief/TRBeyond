static int object_extended_fog(void){return world_fog && draw_distance_setting==2 && object_fog_depth>12288;}
static void mesh_faces(const Tr2Level *assets,const GLuint *pages,uint32_t mesh_index,const uint8_t **cursor,const uint8_t *vertices,int count_vertices,int n,int coloured,const uint8_t *lights,const uint8_t *normals,int depth,const double *smooth_matrix){
    int capped=smooth_matrix || object_extended_fog();
    GLdouble matrix[16];GLfloat direction[4]={0};
    if(capped && normals){if(smooth_matrix)memcpy(matrix,smooth_matrix,sizeof matrix);else glGetDoublev(GL_MODELVIEW_MATRIX,matrix);glGetLightfv(GL_LIGHT0,GL_POSITION,direction);}
    int have_mask_matrix=0;
    GLfloat ambient[4],diffuse[4];
    int count=tr2_u16(*cursor);*cursor+=2;
    for(int i=0;i<count;i++){
        const uint8_t *p=*cursor;*cursor+=(n+1)*2;uint16_t texture=tr2_u16(p+n*2);
        int reflective=tr2_reflective_face(assets,mesh_index,n,coloured?-1:i);
        if(coloured && assets->water_tint_authored && reflective)continue;
        if(!coloured && reflective && compiling_mask)*compiling_mask=1;
        uint16_t grip_face[4];int face_coloured=coloured;
        /* The later outfit's holstered pistols also contain skin-brown
           palette faces. Apply the same approved CUT3 correction there. */
        if(cut3_grips && assets==level && coloured && texture==921){
            const uint8_t *pistols=tr2_model(assets,1);
            unsigned base=pistols?tr2_u16(pistols+6):UINT_MAX;
            int side=pistols?(mesh_index==base+1?1:mesh_index==base+4?2:0):0;
            if(side){
                int a=tr2_u16(p),b=tr2_u16(p+2),c=tr2_u16(p+4);
                if(n==4){texture=(uint16_t)(a==32?163:162);face_coloured=0;}
                else if(n==3 && side==2 && a==35 && ((b==39 && c==40) || (b==40 && c==36))){
                    int first=b==39;
                    grip_face[0]=(uint16_t)(first?39:36);
                    grip_face[1]=(uint16_t)(first?40:35);
                    grip_face[2]=(uint16_t)(first?35:40);
                    grip_face[3]=texture=(uint16_t)(first?178:179);
                    p=(const uint8_t *)grip_face;face_coloured=0;
                }
            }
        }
        /* Approved authenticity exception: CUT3's alternate-outfit pistol
           grips have two skin-textured triangles on each holster. Reuse the
           metal grip triangles from its pistol model, preserving winding
           and matching UVs along the shared diagonal. Source files stay intact. */
        if(cut3_grips && assets==level && !coloured && n==3 && texture==593){
            const uint8_t *outfit=tr2_model(assets,99);
            unsigned base=outfit?tr2_u16(outfit+6):UINT_MAX;
            int side=mesh_index==base+1?1:mesh_index==base+4?2:0;
            int a=tr2_u16(p),b=tr2_u16(p+2),c=tr2_u16(p+4);
            int first=(side==1 && a==40 && b==39 && c==35) || (side==2 && a==35 && b==39 && c==40);
            int second=(side==1 && a==36 && b==40 && c==35) || (side==2 && a==35 && b==40 && c==36);
            if(first || second){
                grip_face[0]=(uint16_t)(first?39:36);
                grip_face[1]=(uint16_t)((first==(side==1))?35:40);
                grip_face[2]=(uint16_t)((first==(side==1))?40:35);
                grip_face[3]=texture=(uint16_t)(first?178:179);
                p=(const uint8_t *)grip_face;
            }
        }
        const uint8_t *descriptor=NULL;
        MaskedFace *queued=NULL;
        int semi=tr2_transparent_face(assets,face_coloured?texture:texture_index(assets,texture),(int)mesh_index,-1,n,i,face_coloured);
        if(!face_coloured)descriptor=assets->textures.data+texture_index(assets,texture)*20;
        int sorted=descriptor && tr2_texture_sorted(assets,descriptor,n);
        if(semi || sorted){
            if(compiling_mask)*compiling_mask=1;
            if(collecting_masks && ((semi && texture_effects) || sorted))
                queued=queue_face(n,-1,descriptor?pages[tr2_u16(descriptor+2)&0x7fff]:0,
                    semi && texture_effects?(face_coloured?HALF_COLOURED:HALF_POLYGON):MASKED_POLYGON);
        }
        if(queued){
            int valid=1;
            for(int j=0;j<n;j++)if(tr2_u16(p+j*2)>=count_vertices)valid=0;
            if(!valid){masked_count--;continue;}
        }
        if(queued && !have_mask_matrix){
            glGetDoublev(GL_MODELVIEW_MATRIX,matrix);
            if(normals && !capped){
                glGetFloatv(GL_LIGHT_MODEL_AMBIENT,ambient);
                glGetLightfv(GL_LIGHT0,GL_DIFFUSE,diffuse);
                glGetLightfv(GL_LIGHT0,GL_POSITION,direction);
            }
            have_mask_matrix=1;
        }
        if(!queued){
            if(face_coloured){glDisable(GL_TEXTURE_2D);glDisable(GL_ALPHA_TEST);}else set_texture(assets,pages,texture);
            glBegin(n==4?GL_QUADS:GL_TRIANGLES);
        }
        for(int j=0;j<n;j++){
            int index=tr2_u16(p+j*2);if(index>=count_vertices)continue;
            const uint8_t *v=vertices+index*6;
            /* SetupBelowWater (451d98) tints all mesh vertices, including
               prelit statics and doors, even with the camera above water. */
            uint32_t rgb=sky_mesh?tr2_shade_rgb(4095,0):lights?tr2_shade_rgb(tr2_prelit_shade(tr2_i16(lights+index*2),world_fog?object_shade:fog_shade(menu_mesh_shade,depth)),world_fog && object_water && !water_style):0xffffff;
            if(capped && !sky_mesh){
                int shade;
                if(lights)shade=tr2_prelit_shade(tr2_i16(lights+index*2),object_shade);
                else{
                    double dot=0,norm[3]={0},length=0,dl=0;
                    if(normals && object_base_light.divider){
                        for(int k=0;k<3;k++){for(int j=0;j<3;j++)norm[k]+=matrix[j*4+k]*tr2_i16(normals+index*6+j*2);length+=norm[k]*norm[k];dl+=direction[k]*direction[k];dot+=norm[k]*direction[k];}
                        if(length>0 && dl>0)dot/=sqrt(length*dl);else dot=0;
                    }
                    shade=object_base_light.shade+(object_base_light.divider?(int)lround((0x4000000/object_base_light.divider)*dot):0);
                }
                int vertex_depth=smooth_matrix?tomb_mesh_camera_distance(smooth_matrix,tr2_i16(v),tr2_i16(v+2),tr2_i16(v+4)):object_fog_depth;
                rgb=tr2_shade_rgb(fog_shade(shade,vertex_depth),object_water && !water_style);
            }
            if(queued){
                if(normals && !capped){
                    /* The two opposing GL lights implement one signed dot. */
                    double dot=0,length=0,dl=0;
                    for(int k=0;k<3;k++){
                        double normal=0;
                        for(int axis=0;axis<3;axis++)normal+=matrix[axis*4+k]*tr2_i16(normals+index*6+2*axis);
                        length+=normal*normal;dl+=direction[k]*direction[k];dot+=normal*direction[k];
                    }
                    dot=object_base_light.divider && dl>0 && length>0?dot/sqrt(dl*length):0;
                    rgb=0;
                    for(int k=0;k<3;k++)rgb=(rgb<<8)|(unsigned)lround(255*fmin(1,fmax(0,ambient[k]+dot*diffuse[k])));
                }
                queue_vertex(queued,j,matrix,tr2_i16(v),tr2_i16(v+2),tr2_i16(v+4),rgb,descriptor?descriptor+4+j*4:NULL);
                if(face_coloured){
                    const uint8_t *c=assets->palette16+(texture>>8)*4;uint8_t tint[3];
                    if(pages==water_textures || pages==weapon_water_textures){for(int k=0;k<3;k++)tint[k]=tr2_water_channel(c[k]*31/255,level->water_tint[k]);c=tint;}
                    unsigned r=((rgb>>16)&255)*c[0]/255,g=((rgb>>8)&255)*c[1]/255,b=(rgb&255)*c[2]/255;
                    queued->v[j].rgb=(r<<16)|(g<<8)|b;
                }
                continue;
            }
            float red=((rgb>>16)&255)/255.f,green=((rgb>>8)&255)/255.f,blue=(rgb&255)/255.f;
            if(normals)glNormal3f(tr2_i16(normals+index*6)/16384.f,tr2_i16(normals+index*6+2)/16384.f,tr2_i16(normals+index*6+4)/16384.f);
            if(face_coloured){const uint8_t *c=assets->palette16+(texture>>8)*4;uint8_t tint[3];
                /* PC flat colours correspond to palette-textured PS1 faces. */
                if(pages==water_textures || pages==weapon_water_textures){for(int k=0;k<3;k++)tint[k]=tr2_water_channel(c[k]*31/255,level->water_tint[k]);c=tint;}
                glColor3f(c[0]/255.f*red,c[1]/255.f*green,c[2]/255.f*blue);}
            else{glColor3f(red,green,blue);texcoord(assets,texture,j);}
            glVertex3s(tr2_i16(v),tr2_i16(v+2),tr2_i16(v+4));
        }if(!queued)glEnd();
        if(!coloured && reflective && normals && texture_effects && collecting_masks){
            MaskedFace *reflection=queue_face(n,-1,0,REFLECTION);
            if(reflection){
                double transform[16];glGetDoublev(GL_MODELVIEW_MATRIX,transform);
                for(int j=0;j<n;j++){
                    int index=tr2_u16(p+j*2);if(index>=count_vertices){masked_count--;break;}
                    const uint8_t *v=vertices+index*6;
                    queue_vertex(reflection,j,transform,tr2_i16(v),tr2_i16(v+2),tr2_i16(v+4),0xffffff,NULL);
                    reflection_uv(reflection->v[j].uv,transform,normals+index*6);
                }
            }
        }
    }
}
static void mesh_geometry(const Tr2Level *assets,const GLuint *pages,uint32_t index,int depth,const double *smooth_matrix){
    const uint8_t *p=assets->mesh_data.data+tr2_u32(assets->mesh_offsets.data+index*4)+10;
    int vertices_count=tr2_u16(p);p+=2;const uint8_t *vertices=p;p+=vertices_count*6;
    int normals=tr2_i16(p);p+=2;const uint8_t *lights=normals<0?p:NULL,*normal_data=normals>0?p:NULL;p+=normals<0?-normals*2:normals*6;
    glPushAttrib(GL_ENABLE_BIT);if(normal_data && !sky_mesh && !smooth_matrix && !object_extended_fog()){glEnable(GL_LIGHTING);glEnable(GL_NORMALIZE);glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);}else glDisable(GL_LIGHTING);
    mesh_faces(assets,pages,index,&p,vertices,vertices_count,4,0,lights,normal_data,depth,smooth_matrix);mesh_faces(assets,pages,index,&p,vertices,vertices_count,3,0,lights,normal_data,depth,smooth_matrix);
    mesh_faces(assets,pages,index,&p,vertices,vertices_count,4,1,lights,normal_data,depth,smooth_matrix);mesh_faces(assets,pages,index,&p,vertices,vertices_count,3,1,lights,normal_data,depth,smooth_matrix);
    glPopAttrib();
}
static void compile_mesh(uint32_t index){
    compiling_mask=mesh_has_mask+index;
    glNewList(mesh_lists+index,GL_COMPILE);mesh_geometry(level,textures,index,0,NULL);glEndList();
    glNewList(water_mesh_lists+index,GL_COMPILE);mesh_geometry(level,water_textures,index,0,NULL);glEndList();compiling_mask=NULL;
}
int tr2_home_mesh_source_test(void){
    /* Venice's thigh/holster and switch meshes are solid. Queuing must not
       change their pixels as the camera rotates, with either level source. */
    unsigned char pixels[256*256*3],reference[sizeof pixels];int saved=texture_effects,ok=1;texture_effects=0;
    for(int model=0;model<2;model++)for(int angle=0;angle<6;angle++)for(int deferred=0;deferred<2;deferred++){
        unsigned mesh=model?tr2_u16(tr2_model(level,104)+6):1;
        glViewport(0,0,256,256);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(-300,300,-300,300,1,4000);
        glMatrixMode(GL_MODELVIEW);glLoadIdentity();glTranslated(0,0,-2000);
        const GLdouble clip[4]={0,0,1,4000};glClipPlane(GL_CLIP_PLANE0,clip);
        glRotated(180,1,0,0);glRotated(-25,1,0,0);glRotated(angle*60,0,1,0);glTranslated(0,model?0:-180,0);
        glDisable(GL_SCISSOR_TEST);glDisable(GL_BLEND);glDisable(GL_LIGHTING);glDisable(GL_POLYGON_OFFSET_FILL);glDisable(GL_CLIP_PLANE0);
        glEnable(GL_CULL_FACE);glFrontFace(GL_CW);glCullFace(GL_BACK);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_TRUE);
        glClearColor(.25f,.5f,.75f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        world_fog=0;sky_mesh=1;masked_count=0;collecting_masks=deferred;
        mesh_geometry(level,textures,mesh,0,NULL);collecting_masks=0;draw_masked_faces();sky_mesh=0;
        glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(0,0,256,256,GL_RGB,GL_UNSIGNED_BYTE,pixels);
        if(!deferred)memcpy(reference,pixels,sizeof pixels);
        else if(memcmp(reference,pixels,sizeof pixels)){ok=0;fprintf(stderr,"Mesh source mismatch: model %d angle %d\n",model,angle);}
    }
    texture_effects=saved;ok=ok && glGetError()==GL_NO_ERROR;
    fprintf(stderr,"TR2 solid mesh depth source %d, 12 views: %s\n",level->water_tint_authored,ok?"PASS":"FAIL");return ok;
}
static void draw_mesh_unculled(uint32_t index){
    int tinted=world_fog && object_water && water_style && !sky_mesh;
    const GLuint *pages=tinted?water_textures:textures;
    if(world_fog && draw_distance_setting==DRAW_SMOOTH_FOG && !menu_mesh_shade){
        double matrix[16];glGetDoublev(GL_MODELVIEW_MATRIX,matrix);
        /* Rigid mesh transforms preserve the radius. Keep nearby meshes on
           their usual path, including the normal-lit mesh display lists. */
        double safe=12288-mesh_radius[index];
        if(safe<=0 || matrix[12]*matrix[12]+matrix[13]*matrix[13]+matrix[14]*matrix[14]>safe*safe){
            mesh_geometry(level,pages,index,0,matrix);return;
        }
    }
    if(menu_mesh_shade || object_extended_fog() || (collecting_masks && mesh_has_mask[index])){mesh_geometry(level,pages,index,0,NULL);return;}
    /* Prelit meshes bypass GL lighting. Their placement/room light, flares
       and fog must be added before packing vertex colours on every draw. */
    if(world_fog){
        const uint8_t *p=level->mesh_data.data+tr2_u32(level->mesh_offsets.data+index*4)+10;
        if(tr2_i16(p+2+tr2_u16(p)*6)<0){
            mesh_geometry(level,pages,index,0,NULL);return;
        }
    }
    glCallList((tinted?water_mesh_lists:mesh_lists)+index);
}
static void draw_mesh(uint32_t index){
    /* TR2's object polygon paths reject backfaces (408ea0/405840).
       Scope this to world meshes; sprites, shadows and menu state are separate. */
    glPushAttrib(GL_ENABLE_BIT|GL_POLYGON_BIT);
    if(world_fog){glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CW);}
    if(index<level->mesh_offsets.count)draw_mesh_unculled(index);
    else if(weapon_assets)mesh_geometry(weapon_assets,world_fog && object_water && water_style?weapon_water_textures:weapon_textures,index-level->mesh_offsets.count,0,NULL);
    glPopAttrib();
}
