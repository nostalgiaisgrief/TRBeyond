static int draw(void) {
    reflection_scene_ready=0;
    render_track=SIZE_MAX;
    /* Every world frame owns its depth state, including after 2D presentation. */
    glEnable(GL_DEPTH_TEST);glDepthMask(GL_TRUE);glDisable(GL_SCISSOR_TEST);glDisable(GL_POLYGON_OFFSET_FILL);
    glViewport(0,0,width,height);glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    double focal=tomb_preview_aspect_focal(height),shot_roll=0;
    if(objects.peru && objects.peru->scion_item>=0){
        TombDosCamera shot;int fov,roll;
        if(tomb_scion_camera(&objects,sine_table,&shot,&fov,&roll) && fov>0 && fov<32768){
            int half=fov/2,si=tomb_hazard_sine(sine_table,half),co=tomb_hazard_sine(sine_table,half+16384);
            if(si)focal=height*((320*co/si)/480.0);shot_roll=roll*(6.283185307179586/65536.0);
        }
    }
    if(cinema_mode && cinema_fov>0 && cinema_fov<32768){int half=cinema_fov/2,si=tomb_hazard_sine(sine_table,half),co=tomb_hazard_sine(sine_table,half+16384);if(si)focal=height*((320*co/si)/480.0);shot_roll=cinema_roll*(6.283185307179586/65536.0);}
    effect_focal=focal;
    double half_x=5.0*width/(focal*render_pixel_scale),half_y=5.0*height/focal;
    double vr_fx=0,vr_fy=0,vr_cx=0,vr_cy=0;
    world_far_distance=world_far_plane();
    if(xr.render_eye>=0){XrFovf f=xr.views[xr.render_eye].fov;double l=tan(f.angleLeft),r=tan(f.angleRight),b=tan(f.angleDown),t=tan(f.angleUp);glFrustum(l*4,r*4,b*4,t*4,4,world_far_distance);vr_fx=width/(r-l);vr_fy=height/(t-b);vr_cx=-l*vr_fx;vr_cy=-b*vr_fy;focal=effect_focal=vr_fy;}
    else glFrustum(-half_x,half_x,-half_y,half_y,10,world_far_distance);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    const TombActor *actor=pose_mode?&start.actor:&play.lara.actor;
    double target[3]={actor->x,actor->y-450,actor->z};
    double eye[3]={target[0]+cos(orbit)*distance,target[1]-550,target[2]+sin(orbit)*distance};
    if(!pose_mode && !manual_camera && camera.ready) { for(int i=0;i<3;i++){double t=camera_alpha;target[i]=camera.previous_target[i]+t*(camera.target[i]-camera.previous_target[i]);eye[i]=camera.previous_eye[i]+t*(camera.eye[i]-camera.previous_eye[i]);} }
    if(play.shooter.mode && !pose_mode && !cinema_mode && play.lara.health>0 && !(objects.peru && objects.peru->scion_item>=0) && play.lara.actor.current!=50 && play.lara.actor.current!=51){
        double pos[3];tomb_shooter_anchor(&play,pos);
        if(render_count && (play.shooter.mode==TOMB_MODE_FPS || render_tracks[0].tick==render_tick))for(int j=0;j<3;j++)pos[j]=shooter_previous[j]+camera_alpha*(shooter_current[j]-shooter_previous[j]);
        int room;tomb_shooter_view_blend(&play,pos,block_view_sample(),eye,target,&room);camera.room=room;
    }
    GLdouble view[16];
    if(play.shooter.mode==TOMB_MODE_VR && vr.ready && !cinema_mode){TombVrPose pose=xr.render_eye>=0?xr_pose(xr.views[xr.render_eye].pose,1):vr.input.head;vr_view(&pose,eye,view);}
    else{
        if(!tomb_preview_view(eye,target,view)){fprintf(stderr,"invalid view eye=%f,%f,%f target=%f,%f,%f\n",eye[0],eye[1],eye[2],target[0],target[1],target[2]);return 0;}
        if(shot_roll){double cs=cos(shot_roll),sn=sin(shot_roll);for(int j=0;j<4;j++){double x=view[j*4],y=view[j*4+1];view[j*4]=cs*x-sn*y;view[j*4+1]=sn*x+cs*y;}}
    }
    glMultMatrixd(view);memcpy(lighting_view,view,sizeof view);
    int eye_room=(!manual_camera && camera.ready)?camera.room:actor->room;
    if(play.shooter.mode==TOMB_MODE_VR)eye_room=actor->room;
    TombSectorRef eye_ref;
    if(tomb_find_sector(level,(int32_t)eye[0],(int32_t)eye[1],(int32_t)eye[2],eye_room,&eye_ref))eye_room=eye_ref.room;
    water_eye=eye_room>=0 && (size_t)eye_room<level->room_count && (level->rooms[eye_room].flags&1);
    if(xr.render_eye>=0){if(!tomb_room_visibility_projection(visual,eye_room,eye,view,width,height,vr_fx,vr_fy,vr_cx,vr_cy,room_rects))return 0;}
    else if(!cinema_mode && !tomb_room_visibility_projection(visual,eye_room,eye,view,width,height,focal*render_pixel_scale,focal,width*.5,height*.5,room_rects))return 0;
    if(cinema_mode){for(size_t i=0;i<level->room_count;i++)room_rects[i]=(TombScreenRect){0,0,width,height};for(size_t i=0;i<level->room_count;i++)if(level->rooms[i].alternate>=0)room_rects[level->rooms[i].alternate]=(TombScreenRect){0};}
    for(size_t i=0;i<level->room_count;i++) {
        TombScreenRect clip=room_rects[i];
        if(clip.left>=clip.right || clip.bottom>=clip.top)continue;
        glEnable(GL_SCISSOR_TEST);
        glScissor(clip.left,clip.bottom,clip.right-clip.left,clip.top-clip.bottom);
        const TombRoom *room=level->rooms+i;
        glPushMatrix(); glTranslatef((float)room->x,0,(float)room->z);
        water_draw_room=i;water_object=water_room=(room->flags&1)!=0;mesh(visual->rooms+i);water_draw_room=SIZE_MAX; glPopMatrix();
        const TombMeshView *room_mesh=visual->rooms+i;
        for(size_t j=0;j<room_mesh->sprite_count;j++){
            const unsigned char *entry=room_mesh->sprites+j*4;
            const unsigned char *v=room_mesh->vertices+u16(entry)*room_mesh->vertex_stride;
            float position[16]={0};position[12]=(float)(room->x+s16(v));position[13]=(float)s16(v+2);position[14]=(float)(room->z+s16(v+4));
            draw_billboard(u16(entry+2),position,s16(v+6),-1);
        }
        water_room=0;
        glDisable(GL_SCISSOR_TEST); /* Static objects use the full viewport in DOS. */
        for(size_t j=0;j<room->static_count;j++) {
            const TombStaticPlacement *p=room->statics+j;
            for(size_t k=0;k<level->static_def_count;k++) {
                const TombStaticDef *def=level->static_defs+k;
                if(def->id!=p->id) continue;
                if(!(def->flags&2))break;
                glPushMatrix(); glTranslatef((float)p->x,(float)p->y,(float)p->z);
                glRotatef(p->rotation*(360.f/65536.f),0,1,0);
                GLdouble object_view[16];glGetDoublev(GL_MODELVIEW_MATRIX,object_view);
                tomb_light_static(tomb_word(p->intensity),lighting_depth(),&model_light);
                if(tomb_static_visible_range(def,object_view,width,height,xr.render_eye>=0?vr_fx:tomb_preview_aspect_focal(height)*render_pixel_scale,xr.render_eye>=0?vr_fy:tomb_preview_aspect_focal(height),xr.render_eye>=0?vr_cx:width*.5,xr.render_eye>=0?vr_cy:height*.5,clip,world_far_distance))mesh(visual->meshes+def->mesh);
                glPopMatrix(); break;
            }
        }
    }
    glDisable(GL_SCISSOR_TEST);
    int midas_reflection=settings_ps1_extra_effects && !cinema_mode && !pose_mode &&
        (actor->current==51 || (coop_connected && partner.lara.actor.current==51));
    int defer_shadow=midas_reflection || (settings_ps1_extra_effects && caves && (play.gameplay_options&TOMB_SAVE_CRYSTALS));
    if(!cinema_mode){
        if(!defer_shadow)draw_lara_shadow();
        draw_object_shadows();
    }
    const TombPlaytest *viewer=coop_connected && play.lara.health<=0 && partner.lara.health>0?&partner:&play;
    if(caves)for(size_t i=0;i<objects.count;i++) {
        const TombObject *o=objects.items+i;
        if((o->object==83 && !(play.gameplay_options&TOMB_SAVE_CRYSTALS)) || o->object<0 || (!cinema_mode && !tomb_object_supported(o->object)) || (o->actor.flags&6)==6 || (tomb_pickup_object(o->object) && (o->actor.flags&4)))continue;
        if(render_object_visible(i)) {
            if(tomb_pickup_object(o->object)){
                if(!objects.pickup_claims || !(objects.pickup_claims[i]&viewer->pickup_bit))draw_world_pickup(i,viewer);
            }
            else if(!draw_object(o)){fprintf(stderr,"object draw failed: %d animation %d frame %d\n",o->object,o->actor.animation,o->actor.frame);return 0;}
        }
    }
    /* Crystals capture during object drawing. Midas needs the same view
       before the shadow or any partially transformed body parts are drawn. */
    if(midas_reflection && !reflection_scene_ready)bind_reflection_scene();
    if(!cinema_mode && defer_shadow)draw_lara_shadow();
    if(caves && objects.hazards)for(int i=0;i<TOMB_DART_CAPACITY;i++) {
        const TombObject *o=&objects.hazards->darts[i].item;if(!o->active)continue;
        if(render_visible(1+objects.count+(size_t)i,o->actor.room)) {
            if(tomb_pickup_object(o->object)){if((play.gameplay_options&TOMB_3D_PICKUPS) && draw_pickup_model(o,0))continue;TombHazardEffect e={0};e.id=o->object;e.x=o->actor.x;e.y=o->actor.y;e.z=o->actor.z;e.room=o->actor.room;draw_hazard_effect(&e,SIZE_MAX,4096);}
            else if(!draw_object(o)){fprintf(stderr,"object draw failed: %d animation %d frame %d\n",o->object,o->actor.animation,o->actor.frame);return 0;}
        }
    }
    if(caves && objects.hazards)for(int i=0;i<256;i++){const TombHazardEffect *e=objects.hazards->effects+i;if(e->active){if(render_visible(1+objects.count+TOMB_DART_CAPACITY+(size_t)i,e->room))draw_hazard_effect(e,1+objects.count+TOMB_DART_CAPACITY+(size_t)i,4096);}}
    if(!cinema_mode)water_particles_draw();
    /* FPS hands clear world depth. Keep them after the PS1 water pass so
       opaque walls still occlude water; world-space Lara stays before it. */
    int defer_fps=(visual->rgba_tiles || water_ps1_colour()) && fps_overlay_active();
    int lara_ok=cinema_mode || defer_fps?1:lara();if(!cinema_mode)vr_hands_draw();
    if(objects.pickup_claims && !cinema_mode){
        glPushAttrib(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glEnable(GL_BLEND);light_BlendColor(0,0,0,.4f);
        glBlendFunc(0x8003,0x8004); /* GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA */
        glDepthMask(GL_FALSE);
        for(size_t i=0;i<objects.count;i++)
            if(objects.pickup_claims[i]==viewer->pickup_bit && render_object_visible(i))draw_world_pickup(i,viewer);
        glPopAttrib();
    }
    if(visual->rgba_tiles || water_ps1_colour()){
        room_translucent_pass=1;glPushMatrix();glLoadMatrixd(view);
        for(size_t i=0;i<level->room_count;i++){
            TombScreenRect clip=room_rects[i];if(clip.left>=clip.right || clip.bottom>=clip.top)continue;
            glEnable(GL_SCISSOR_TEST);glScissor(clip.left,clip.bottom,clip.right-clip.left,clip.top-clip.bottom);
            const TombRoom *room=level->rooms+i;
            glPushMatrix();glTranslatef((float)room->x,0,(float)room->z);
            water_draw_room=i;water_object=water_room=(room->flags&1)!=0;mesh(visual->rooms+i);water_draw_room=SIZE_MAX;glPopMatrix();
        }
        glPopMatrix();glDisable(GL_SCISSOR_TEST);room_translucent_pass=0;
    }
    water_room=0;
    if(defer_fps)lara_ok=lara();
    water_eye=water_room=water_object=0; GLenum gl_error=glGetError();
    if(!lara_ok || gl_error)fprintf(stderr,"draw error: Lara=%d GL=%u state=%d animation=%d frame=%d\n",lara_ok,(unsigned)gl_error,play.lara.actor.current,play.lara.actor.animation,play.lara.actor.frame);
    return lara_ok && gl_error==GL_NO_ERROR;
}

