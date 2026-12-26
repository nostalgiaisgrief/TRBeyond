/* Masked horizontal faces at the current wet/dry boundary are the water overlay. */
static int water_surface(const Tr2Room *room,const uint8_t *face,int n){
    unsigned texture=tr2_u16(face+n*2)&0x7fff;
    if(!tr2_u16(level->textures.data+texture*20))return 0;
    int x=0,z=0,y=tr2_i16(room->vertices.data+tr2_u16(face)*12+2);
    for(int j=0;j<n;j++){
        const uint8_t *v=room->vertices.data+tr2_u16(face+j*2)*12;
        if(tr2_i16(v+2)!=y)return 0;
        x+=tr2_i16(v);z+=tr2_i16(v+4);
    }
    return tr2_water_height(level,room->x+x/n,room->z+z/n,(int)(room-level->rooms),NULL)==y;
}
static void classify_water_surfaces(void){
    for(uint32_t i=0;i<level->room_count;i++){
        const Tr2Room *r=level->rooms+i;
        for(uint32_t j=0;j<r->quads.count;j++)water_faces[i][j]=(uint8_t)water_surface(r,r->quads.data+j*10,4);
        for(uint32_t j=0;j<r->triangles.count;j++)water_faces[i][r->quads.count+j]=(uint8_t)water_surface(r,r->triangles.data+j*8,3);
    }
    water_faces_flip=world.flip_status;
}
static int water_surfaces_init(void){
    size_t capacity[1024];
    for(uint32_t i=0;i<level->room_count;i++)capacity[i]=level->rooms[i].quads.count+level->rooms[i].triangles.count;
    for(uint32_t i=0;i<level->room_count;i++){
        int other=level->rooms[i].alternate;
        if(other<0 || (unsigned)other>=level->room_count)continue;
        size_t larger=capacity[i]>capacity[other]?capacity[i]:capacity[other];
        capacity[i]=capacity[other]=larger;
    }
    for(uint32_t i=0;i<level->room_count;i++)if(capacity[i]){
        water_faces[i]=malloc(capacity[i]);if(!water_faces[i])return 0;
    }
    classify_water_surfaces();
    return 1;
}
static int sprite_item_shade(int shade,int room,int x,int y,int z){
    shade=tr2_dynamic_shade(&render_light_world,x,y,z,shade);
    /* DrawSpriteItem 4199ee -> 451540 inherits the owning room's matrix
       from DrawRooms 41969d. Its translation is the room origin (Y=0),
       not the sprite position. S_DrawSprite 40c2aa adds sprite fog again.
       Smooth Fog deliberately uses only the sprite's actual distance:
       radial distance to the room origin can darken nearby pickups. */
    if(draw_distance_setting!=DRAW_SMOOTH_FOG && (unsigned)room<level->room_count){const Tr2Room *r=level->rooms+room;
        shade=fog_shade(shade,fog_depth(r->x,0,r->z));}
    return fog_shade(shade,fog_depth(x,y,z));
}
static int room_vertex_shade(const Tr2Room *room,unsigned vertex,const uint8_t *v,int x,int y,int z,int phase){
    int shade=tr2_i16(v+6);
    /* Root 4516ee uses the vertex effect index, not lighting2.
       Table built at 44d8be: phase * (index-16) * 512 / 31. */
    if(room->light_mode){int effect=tr2_u16(v+8)&31;if(effect<31)shade+=phase*(effect-16)*512/31;}
    /* 451871 clamps dynamic lighting before 402179 adds water shimmer.
       Clamping after shimmer loses it when a light saturates the vertex. */
    shade=tr2_dynamic_shade(&render_light_world,x,y,z,shade);
    if(room->flags&1){unsigned index=room->vertices.count-vertex;int phase=(water_offsets[index&31]+(int)simulation_ticks)&31;shade+=tr2_asr(tr2_sin(phase*2048)*768,14);}
    int depth=fog_depth(x,y,z);shade=!draw_distance_setting && depth>=20480?8191:fog_shade(shade,depth);
    return shade;
}
static uint32_t room_vertex_color(const Tr2Room *room,unsigned vertex,const uint8_t *v,int x,int y,int z,int phase){
    return tr2_shade_rgb(room_vertex_shade(room,vertex,v,x,y,z,phase),water_style==TR2_WATER_PC && (camera_water || (room->flags&1)));
}
static void room_faces(const Tr2Room *room,Tr2Span faces,int n){
    /* The save may already have swapped the room pair at load time. */
    int index=(int)(room-level->rooms);
    if(priority_flip!=world.flip_status && room->alternate>=0)index=room->alternate;
    const uint8_t *priority=room_priority[index];
    if(priority && n==3)priority+=room->quads.count;
    int phase=tr2_room_light_phase(level,room,light_phase);
    int wobble=water_style!=TR2_WATER_PS1 && (((room->flags&1)!=0)!=camera_water);
    GLdouble view[16],projection[16];
    if(wobble){memcpy(view,render_view,sizeof view);glGetDoublev(GL_PROJECTION_MATRIX,projection);}
    glPushMatrix();load_view_origin(room->x,0,room->z);
    /* Room polygons are clockwise from their visible side. Drawing their backs
       exposes adjoining rooms' coplanar surfaces and causes depth fighting. */
    glPushAttrib(GL_ENABLE_BIT|GL_POLYGON_BIT);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);glFrontFace(GL_CW);
    for(uint32_t i=0;i<faces.count;i++){
        const uint8_t *p=faces.data+i*(n+1)*2;
        /* Root 419603..419636 passes the outside flag to 401ae0.
           Far room vertices keep their projected silhouette (4021bf),
           rather than being cut against a world-space far plane. Indoor
           polygons whose vertices all carry the far flag are rejected. */
        if(!draw_distance_setting && (!outside_visible || (room->flags&64))){
            int far_count=0;
            for(int j=0;j<n;j++){
                const uint8_t *v=room->vertices.data+tr2_u16(p+j*2)*12;
                if(fog_depth(room->x+tr2_i16(v),tr2_i16(v+2),room->z+tr2_i16(v+4))>=20480)far_count++;
            }
            if(far_count==n)continue;
        }
        uint16_t texture=tr2_u16(p+n*2);
        const uint8_t *descriptor=level->textures.data+texture_index(level,texture)*20;
        MaskedFace *queued=NULL;
        int source_room=(int)(room-level->rooms);
        if(world.flip_status && room->alternate>=0)source_room=room->alternate;
        int semi=texture_effects && tr2_transparent_face(level,texture_index(level,texture),-1,source_room,n,(int)i,0);
        if(collecting_masks && (tr2_texture_sorted(level,descriptor,n) || semi))
            queued=queue_face(n,(int)(room-level->rooms),(water_style && (camera_water || (room->flags&1))?water_textures:textures)[tr2_u16(descriptor+2)&0x7fff],semi?HALF_POLYGON:MASKED_POLYGON);
        if(!queued)set_texture(level,water_style && (camera_water || (room->flags&1))?water_textures:textures,texture);
        /* Different triangle slopes can round the same plane to distinct
           depth values. Keep the bias local to the later opaque polygon. */
        int bias=(!queued && priority)?priority[i]:0;
        if(bias){
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(-0.015625f*bias,-4.f*bias);
        }
        if(!queued)glBegin(n==4?GL_QUADS:GL_TRIANGLES);
        for(int j=0;j<n;j++){
            const uint8_t *v=room->vertices.data+tr2_u16(p+j*2)*12;
            int x=room->x+tr2_i16(v),y=tr2_i16(v+2),z=room->z+tr2_i16(v+4);
            uint32_t rgb=room_vertex_color(room,tr2_u16(p+j*2),v,x,y,z,phase);
            if(!queued)glColor4ub((GLubyte)(rgb>>16),(GLubyte)(rgb>>8),(GLubyte)rgb,255);
            if(!queued)texcoord(level,texture,j);
            double px=x,py=y,pz=z;
            /* Keep real depth. Collapsing far vertices onto one eye-ray
               distance causes z fighting and distorts crossing triangles.
               Original far shading/rejection above still determines visibility. */
            if(wobble && !(tr2_u16(v+8)&0x8000)){
                double vx=view[0]*x+view[4]*y+view[8]*z+view[12];
                double vy=view[1]*x+view[5]*y+view[9]*z+view[13];
                double vz=view[2]*x+view[6]*y+view[10]*z+view[14];
                if(vz<=-16){
                    float sx=(float)((1-vx*projection[0]/vz)*width*.5),sy=(float)((1+vy*projection[5]/vz)*height*.5),wx=sx,wy=sy;
                    tr2_water_wobble(&wx,&wy,(int)simulation_ticks,(room->flags&1)!=0,camera_water,tr2_u16(v+8));
                    wx=sx+(wx-sx)*(float)render_pixel_scale;
                    double dx=(wx-sx)*(-vz)*2/(width*projection[0]),dy=-(wy-sy)*(-vz)*2/(height*projection[5]);
                    px+=view[0]*dx+view[1]*dy;py+=view[4]*dx+view[5]*dy;pz+=view[8]*dx+view[9]*dy;
                }
            }
            if(queued)queue_vertex(queued,j,render_view,px,py,pz,rgb,descriptor+4+j*4);
            else glVertex3d(px-room->x,py,pz-room->z);
        }if(!queued)glEnd();
        if(bias)glDisable(GL_POLYGON_OFFSET_FILL);
    }glPopMatrix();glPopAttrib();
}
