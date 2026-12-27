static int draw_scene_objects(const uint8_t *alternate,const uint8_t *visible,int reflectors){
    int pending=0;
    for(uint32_t i=0;i<world.count;i++){
        if((int)i==level->lara)continue;
        if(i<level->items.count && alternate[tr2_u16(level->items.data+i*24+2)])continue;
        const Tr2Object *o=world.objects+i;const Tr2Actor *a=&o->pose;
        if(o->listed_room<0 || (o->flags&0x8000))continue;
        if(tr2_pickup_id(o->id) && (o->status==2 || o->status==3))continue;
        if(dummy_draw_item(o->id) || tr2_no_enemies_hidden(level,o->id))continue;
        int door=o->id>=106 && o->id<=113;
        if(door?!visible[o->listed_room]:!render_visible_entry(1+i,a->room,visible))continue;
        if(o->status==3)continue;
        int spr=sprite_index(o->id);
        int pickup=spr>=0 && (level->custom.options&TR2_3D_PICKUPS) && tr2_pickup_id(o->id);
        unsigned model_id=o->id==13 && o->snow.drive.armed?51u:(uint32_t)o->id;
        if(texture_effects && reflective_model(pickup?(unsigned)tr2_inventory_model(o->id):model_id)){
            if(!reflectors){pending=1;continue;}
        }else if(reflectors)continue;
        if(pickup && draw_pickup_model(o,i))continue;
        if(spr>=0){
            /* DrawSpriteItem 4199c0 uses the placed item's two shades via
               451580, not room ambient/directional light. Its -4096 bias is
               undone before S_DrawSprite. Both room-origin and sprite
               distance shading are retained by sprite_item_shade. */
            int shade=4096;
            if(i<level->items.count){const uint8_t *item=level->items.data+i*24;shade=tr2_i16(item+18);
                if(level->rooms[a->room].light_mode)shade+=(tr2_i16(item+20)-shade)*tr2_room_light_phase(level,level->rooms+a->room,light_phase)/31;}
            sprite(spr,a->x,a->y,a->z,sprite_item_shade(shade,o->listed_room,a->x,a->y,a->z),-1);continue;
        }
        const uint8_t *animation=level->animations.data+a->control.animation*32;
        render_entry=render_entries?render_entries+1+i:NULL;
        ground_shadow(a,o->id);
        int light_x=a->x,light_y=a->y,light_z=a->z;render_particle_position(1+i,o->id,&light_x,&light_y,&light_z);
        /* CalculateObjectLighting (41be89/41bf34) uses the item's authored
           shades and origin when its first shade is nonnegative. */
        int shade=-1;
        if(i<level->items.count && (unsigned)a->room<level->room_count){
            const uint8_t *shades=level->items.data+i*24+18;
            if(tr2_i16(shades)>=0)shade=placement_shade(level->rooms+a->room,shades);
        }
        int depth=fog_depth(light_x,light_y,light_z);
        if(shade<0){
            if(render_entry && render_entry->root.tick==render_tick){
                int centre[3];
                for(int axis=0;axis<3;axis++){
                    int old=render_entry->light_centre[0][axis],now=render_entry->light_centre[1][axis];
                    centre[axis]=(int)lround(old+render_alpha*(now-old));
                }
                light_x=centre[0];light_y=centre[1];light_z=centre[2];
            }else{
                int offset[3];tr2_object_light_offset(level,a,offset);
                light_x=a->x+offset[0];light_y=a->y+offset[1];light_z=a->z+offset[2];
            }
        }
        object_light_at_depth(a->room,light_x,light_y,light_z,shade,depth);
        model_creature=world.creatures+i;
        /* TR2 accepts equal depth after room drawing. Retain the existing
           GL workaround for now: camera-relative transforms alone do not
           eliminate rasterization differences between coplanar triangles.
           This bias is not a depth-bias rule found in Tomb2.exe. */
        if(door){glPushAttrib(GL_POLYGON_BIT);bias_room_overlap();}
        model(model_id,a->control.animation,a->control.frame-tr2_i16(animation+16),a->x,a->y,a->z,a->yaw*(360.0/65536),tr2_object_mesh_mask(o),a->pitch,a->control.roll,(o->id==13 || o->id==51)?o->effect_counter:0);model_creature=NULL;
        if(door)glPopAttrib();
        if(o->id==22 && o->effect_counter< -100){
            render_entry=NULL;
            for(int id=218;id<=219;id++){
                const uint8_t *bones=tr2_model(level,id);
                if(bones)model(id,tr2_u16(bones+16),0,a->x,o->lift_origin,a->z,a->yaw*(360.0/65536),
                               id==218?UINT64_C(0xff3fffff):UINT64_MAX,0,0,0);
            }
        }
        if(o->id==22 || o->id==218){
            const uint8_t *front=tr2_model(level,o->id),*back=tr2_model(level,o->id+1);
            if(front && back){int anim=tr2_u16(back+16)+a->control.animation-tr2_u16(front+16);
                render_entry=render_entries?render_entries+render_hair()+1:NULL;
                model(o->id+1,anim,a->control.frame-tr2_i16(animation+16),a->x,a->y,a->z,a->yaw*(360.0/65536),0x1fffff,a->pitch,a->control.roll,0);}
        }
    }
    render_entry=NULL;
    for(int i=0;i<TR2_MAX_FRAGMENTS;i++){
        const Tr2Fragment *f=world.fragments+i;if(!f->active || !render_visible_entry(render_fragments()+i,f->room,visible))continue;
        if(texture_effects && tr2_reflective_face(level,f->mesh,0,-1)){
            if(!reflectors){pending=1;continue;}
        }else if(reflectors)continue;
        int shade=f->shade-4096;if(shade<0)shade=0;
        object_light(f->room,f->x,f->y,f->z,shade);
        glPushMatrix();glTranslated(f->x,f->y,f->z);glRotated(f->yaw*(360.0/65536),0,1,0);glRotated(f->pitch*(360.0/65536),1,0,0);glRotated(f->roll*(360.0/65536),0,0,1);
        if(render_entries)render_sample(&render_entries[render_fragments()+i].root,0,f->object);
        draw_mesh(f->mesh);glPopMatrix();
    }
    return pending;
}

static void render(void){
    reflection_ready=0;
    if(water_style && water_faces_flip!=world.flip_status)classify_water_surfaces();
    render_light_level=*level;render_light_world=world;render_light_hazards=*world.hazards;
    render_light_level.world=&render_light_world;render_light_world.hazards=&render_light_hazards;
    if(render_light_count[0]==render_light_count[1])for(int i=0;i<render_light_count[1];i++){
        Tr2DynamicLight *p=render_light_hazards.lights+i;const Tr2DynamicLight *a=render_lights[0]+i,*b=render_lights[1]+i;
        if(abs(a->x-b->x)<=1024 && abs(a->y-b->y)<=1024 && abs(a->z-b->z)<=1024){
            p->x=(int)lround(a->x+render_alpha*(b->x-a->x));p->y=(int)lround(a->y+render_alpha*(b->y-a->y));p->z=(int)lround(a->z+render_alpha*(b->z-a->z));
        }
    }
    world_fog=0;
    if(width<1 || height<1)return;
    glViewport(0,0,width,height);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDisable(GL_CULL_FACE);
    glMatrixMode(GL_PROJECTION);glLoadIdentity();double fov=world.cinematic_active?view_fov:80;double top=16*tan(fov*PI/360)*0.75,right=top*width/(height*render_pixel_scale);
    glFrustum(-right,right,-top,top,16,render_far_distance());glMatrixMode(GL_MODELVIEW);camera_matrix();
    uint8_t alternate[1024]={0},visible[1024]={0};if(cutscene){/* InitCinematicRooms 0x412060 includes every non-alternate room. */
        for(unsigned i=0;i<level->room_count;i++){visible[i]=1;room_rectangles[i][0]=room_rectangles[i][1]=-1;room_rectangles[i][2]=room_rectangles[i][3]=1;}
    }else visible_rooms(visible);
    outside_visible=0;
    if(tr2_model(level,254))for(uint32_t i=0;i<level->room_count;i++)if(visible[i] && (level->rooms[i].flags&8)){outside_visible=1;break;}
    for(uint32_t i=0;i<level->room_count;i++)if(level->rooms[i].alternate>=0)alternate[level->rooms[i].alternate]=1;
    Tr2Sector view_sector;camera_water=tr2_find_sector(level,(int)eye[0],(int)eye[1],(int)eye[2],(tr2_tps_active(level)?render_camera_room:camera.position.room),&view_sector) && (level->rooms[view_sector.room].flags&1);
    /* Original 0x418aec removes camera translation before drawing object 254. */
    glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
    object_light(-1,0,0,0,0);
    if(outside_visible){
        /* 418a20 seeds the full viewport when the camera room has flag 8,
           including rooms that also carry 0x40. Otherwise 418d10 builds
           the sky bounds from the visible non-inside rooms. */
        double bounds[4]={1,1,-1,-1};
        if((unsigned)render_camera_room<level->room_count && (level->rooms[render_camera_room].flags&8)){
            bounds[0]=bounds[1]=-1;bounds[2]=bounds[3]=1;
        }
        for(uint32_t i=0;i<level->room_count;i++)if(visible[i] && !(level->rooms[i].flags&64))for(int k=0;k<4;k++){
            double v=room_rectangles[i][k];if(k<2?v<bounds[k]:v>bounds[k])bounds[k]=v;
        }
        int x=(int)floor((bounds[0]+1)*width*.5),y=(int)floor((bounds[1]+1)*height*.5);
        int right_edge=(int)ceil((bounds[2]+1)*width*.5),top_edge=(int)ceil((bounds[3]+1)*height*.5);
        if(right_edge>x && top_edge>y){glEnable(GL_SCISSOR_TEST);glScissor(x,y,right_edge-x,top_edge-y);draw_sky();glDisable(GL_SCISSOR_TEST);}
    }
    glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);
    /* Room silhouettes can survive the original 20480 far flag (4020a0).
       Give them depth-buffer space without extending object draw distance.
       Projection x/y and the original fog thresholds are unchanged. */
    glMatrixMode(GL_PROJECTION);glLoadIdentity();glFrustum(-right,right,-top,top,16,draw_distance_setting?level_max_distance:1048576);glMatrixMode(GL_MODELVIEW);
    world_fog=1;fog_forward[0]=sin(heading)*cos(pitch);fog_forward[1]=sin(pitch);fog_forward[2]=cos(heading)*cos(pitch);
    texture_phase=(int)(simulation_ticks?(simulation_ticks-1)/5:0);
    /* Distance shade changes with the camera, even between simulation ticks.
       Submit visible rooms directly: recording and immediately replaying a
       display list each frame adds work without reusing the calculated data. */
    glEnable(GL_SCISSOR_TEST);
    if(!draw_distance_setting && outside_visible){
        glPushAttrib(GL_ENABLE_BIT|GL_CURRENT_BIT|GL_DEPTH_BUFFER_BIT);
        glDisable(GL_TEXTURE_2D);glDisable(GL_LIGHTING);glDisable(GL_BLEND);glDisable(GL_ALPHA_TEST);
        glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);glColor3ub(0,0,0);
        glPushMatrix();glLoadIdentity();
        for(uint32_t i=0;i<level->room_count;i++)if(!alternate[i] && visible[i] && (level->rooms[i].flags&64)){
            room_scissor(i);draw_room_far_fill(level->rooms+i,render_far_distance());
        }
        glPopMatrix();glPopAttrib();
    }
    collecting_masks=1;
    for(uint32_t i=0;i<level->room_count;i++)if(!alternate[i] && visible[i]){room_scissor(i);draw_room(i);}
    /* Preserve the previous far clipping for statics, sprites and actors;
       all passes use the same projection/depth mapping. */
    glPushMatrix();glLoadIdentity();const GLdouble object_far[4]={0,0,1,render_far_distance()};glClipPlane(GL_CLIP_PLANE0,object_far);glPopMatrix();glEnable(GL_CLIP_PLANE0);
    /* 41972f tests static bounds against the room portal rectangle, but
       4019e0 resets polygon clipping to the full viewport. A static mesh can
       cross its owning room's portal bounds (e.g. Home's stair railings). */
    glDisable(GL_SCISSOR_TEST);
    /* TR2 submits room geometry before its static meshes (41961a, 41977c)
       and accepts equal depth. Room vertices and static vertices take
       different transform paths here, so a shared plane can round apart. */
    glPushAttrib(GL_POLYGON_BIT);
    glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(0,-4);
    for(uint32_t i=0;i<level->room_count;i++)if(!alternate[i] && visible[i])room_statics(i);
    glPopAttrib();
    glEnable(GL_SCISSOR_TEST);
    for(uint32_t i=0;i<level->room_count;i++)if(!alternate[i] && visible[i]){
        room_scissor(i);
        const Tr2Room *r=level->rooms+i;
        for(uint32_t j=0;j<r->sprites.count;j++){const uint8_t *s=r->sprites.data+j*4;const uint8_t *v=r->vertices.data+tr2_u16(s)*12;int x=r->x+tr2_i16(v),y=tr2_i16(v+2),z=r->z+tr2_i16(v+4);sprite(tr2_u16(s+2),x,y,z,room_vertex_shade(r,tr2_u16(s),v,x,y,z,tr2_room_light_phase(level,r,light_phase)),(int)i);}
    }
    glDisable(GL_SCISSOR_TEST);
    int reflectors_pending=draw_scene_objects(alternate,visible,0);
    if(world.hazards){
        for(int i=0;i<TR2_MAX_DARTS;i++){const Tr2Object *d=world.hazards->darts+i;const Tr2Actor *a=&d->pose;if(!d->active || !render_visible_entry(render_darts()+i,a->room,visible))continue;
            const Tr2Level *assets=d->id==248 || d->id==249?tr2_weapon_assets(level,d->id):level;
            const uint8_t *m=tr2_model(assets,(uint32_t)d->id);if(!m)continue;object_light(a->room,a->x,a->y,a->z,-1);
            if(d->id>=209 && d->id<=211){
                glPushMatrix();glTranslated(a->x,a->y,a->z);glRotated(a->yaw*(360.0/65536),0,1,0);
                float scale=d->timer/256.f;glScalef(scale,scale,scale);draw_mesh(tr2_u16(m+6));glPopMatrix();continue;
            }
            if(d->id==225){
                model(d->id,a->control.animation,a->control.frame-tr2_i16(level->animations.data+a->control.animation*32+16),a->x,a->y,a->z,a->yaw*(360.0/65536),UINT64_MAX,0,0,0);
                continue;
            }
            glPushMatrix();glTranslated(a->x,a->y,a->z);glRotated(a->yaw*(360.0/65536),0,1,0);glRotated(a->pitch*(360.0/65536),1,0,0);glRotated(a->control.roll*(360.0/65536),0,0,1);if(render_entries)render_sample(&render_entries[render_darts()+i].root,0,d->id);draw_mesh(tr2_u16(m+6)+(assets==level?0:level->mesh_offsets.count));
            if(d->id==152 && ((uint16_t)d->timer&32768))draw_flare_flame(-6,6);
            glPopMatrix();}
        for(int i=0;i<TR2_MAX_EFFECTS;i++){const Tr2Fragment *f=world.hazards->effects+i;if(!f->active || !render_visible_entry(render_effects()+i,f->room,visible))continue;if(f->object==240 || f->object==245 || f->object==247){const uint8_t *flash=tr2_model(level,f->object);if(flash){object_light(-1,0,0,0,f->shade);glPushMatrix();load_view_origin(f->x,f->y,f->z);glRotatef(f->yaw*(360.f/65536),0,1,0);glRotatef(f->pitch*(360.f/65536),1,0,0);glRotatef(f->roll*(360.f/65536),0,0,1);if(render_entries)render_sample(&render_entries[render_effects()+i].root,0,f->object);draw_mesh(tr2_u16(flash+6));glPopMatrix();}continue;}int base=sprite_index(f->object);if(base>=0){int x=f->x,y=f->y,z=f->z;render_particle_position(render_effects()+i,f->object,&x,&y,&z);sprite(base-f->mesh,x,y,z,fog_shade(f->shade,fog_depth(x,y,z)),-1);}}
    }
    /* A single shared capture excludes all reflective models and Lara.
       Their opaque faces still write depth before the sorted overlays. */
    if(reflectors_pending){
        reflection_capture();
        draw_scene_objects(alternate,visible,1);
    }
    const uint8_t *anim=level->animations.data+actor.control.animation*32;
    int light_x=actor.x,light_y=actor.y,light_z=actor.z;render_particle_position(0,0,&light_x,&light_y,&light_z);
    object_light(actor.room,light_x,light_y-512,light_z,-1);
    if(!(world.objects[level->lara].flags&256)){
        render_entry=render_entries;
        ground_shadow(&actor,0);
        model(0,actor.control.animation,actor.control.frame-tr2_i16(anim+16),actor.x,actor.y,actor.z,actor.yaw*(360.0/65536),UINT64_MAX,actor.pitch,actor.control.roll,0);
        braid();
    }
    render_entry=NULL;
    collecting_masks=0;draw_masked_faces();
    glDisable(GL_CLIP_PLANE0);
    world_fog=0;
}

static int render_eye_room(const Tr2Position *p,int *room){
    Tr2Height h;Tr2Sector sector;
    /* A ceiling at -127 clicks can bound open space above a valid floor.
       Gold MoveCamera (410b95) uses the actual ceiling in its height test. */
    if(!tr2_query(level,p->x,p->y,p->z,p->room,&h,&sector) ||
       h.floor==TR2_NO_HEIGHT || p->y>h.floor || p->y<h.ceiling)return 0;
    *room=sector.room;return 1;
}
static void update_eye(void){
    const Tr2Camera *previous=render_tick && !memcmp(&camera,&render_camera_current,sizeof camera)?&render_camera_previous:&camera;
    double t=render_alpha,target[3];
    view_fov=(previous_fov+t*(current_fov-previous_fov))*(360.0/65536);
    view_roll=(previous_roll+t*tr2_word(current_roll-previous_roll))*(360.0/65536);
    eye[0]=previous->position.x+t*(camera.position.x-previous->position.x);
    eye[1]=previous->position.y+previous->shift+t*((double)camera.position.y+camera.shift-previous->position.y-previous->shift);
    eye[2]=previous->position.z+t*(camera.position.z-previous->position.z);
    target[0]=previous->target.x+t*(camera.target.x-previous->target.x);target[1]=previous->target.y+t*(camera.target.y-previous->target.y);target[2]=previous->target.z+t*(camera.target.z-previous->target.z);
    render_camera_room=camera.position.room;Tr2Sector sector;
    if(!cutscene && !world.cinematic_active && !tr2_tps_active(level) && previous!=&camera && t>0 && t<1){
        Tr2Position displayed={(int)eye[0],(int)eye[1],(int)eye[2],previous->position.room,0};
        if(!render_eye_room(&displayed,&render_camera_room)){
            /* Two valid game-tick cameras can straddle a solid corner.
               GetFloor alone accepts the interpolated point in a blocked
               sector and can return an unrelated room above it. Clip only
               the rendered in-between eye; leave original camera ticks alone. */
            Tr2Position origin={(int)target[0],(int)target[1],(int)target[2],previous->target.room,0};
            tr2_camera_los(level,&origin,&displayed,0);
            if(!render_eye_room(&displayed,&render_camera_room)){
                displayed=previous->position;displayed.y+=previous->shift;
                render_camera_room=displayed.room;
            }
            eye[0]=displayed.x;eye[1]=displayed.y;eye[2]=displayed.z;
        }
    }else if(tr2_find_sector(level,(int)eye[0],(int)eye[1],(int)eye[2],previous->position.room,&sector))render_camera_room=sector.room;
    if(tr2_tps_active(level)){
        double pos[3];tr2_tps_anchor(level,&actor,pos);
        if(render_entries && render_tick)for(int j=0;j<3;j++)pos[j]=tps_anchor_track[0][j]+t*(tps_anchor_track[1][j]-tps_anchor_track[0][j]);
        tr2_tps_view(level,&actor,pos,eye,target,&render_camera_room);view_roll=0;
    }
    double dx=target[0]-eye[0],dy=target[1]-eye[1],dz=target[2]-eye[2];
    heading=atan2(dx,dz);pitch=atan2(dy,sqrt(dx*dx+dz*dz));
}
