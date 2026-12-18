static void update_camera(double dt) {
    (void)dt;
    fps_view_tick();
    if(play.shooter.mode && play.lara.health>0 && !cinema_mode && !(objects.peru && objects.peru->scion_item>=0) && play.lara.actor.current!=50 && play.lara.actor.current!=51) {
        double pos[3];tomb_shooter_anchor(&play,pos);
        memcpy(camera.previous_eye,camera.eye,sizeof camera.eye);memcpy(camera.previous_target,camera.target,sizeof camera.target);
        memcpy(shooter_previous,shooter_current,sizeof shooter_current);memcpy(shooter_current,pos,sizeof pos);if(!camera.ready)memcpy(shooter_previous,pos,sizeof pos);
        block_view_previous=block_view_current;block_view_current=play.fps.block_view;
        if(!camera.ready)block_view_previous=block_view_current;
        tomb_shooter_view(&play,pos,camera.eye,camera.target,&camera.room);
        if(!camera.ready){memcpy(camera.previous_eye,camera.eye,sizeof camera.eye);memcpy(camera.previous_target,camera.target,sizeof camera.target);}
        camera.ready=1;camera.fixed_target=0;
        if(objects.enemies)for(int i=0;i<3;i++)objects.enemies->camera[i]=(int32_t)camera.eye[i];
        if(objects.peru)objects.peru->camera_target_y=(int32_t)camera.target[1];
        return;
    }
    if(!caves) {
        tomb_objects_camera_begin(&objects);
        TombSectorRef ref;TombHeights h;const TombActor *a=&play.lara.actor;
        if(tomb_find_sector(level,a->x,a->y,a->z,a->room,&ref) && tomb_static_heights(level,ref,a->x,a->z,0,&h))
            tomb_objects_trigger(&objects,h.trigger_index,h.floor==a->y);
    }
    if(objects.peru && objects.peru->scion_item>=0){
        TombDosCamera shot=camera.dos;int fov,roll;
        if(tomb_scion_camera(&objects,sine_table,&shot,&fov,&roll)){
            int cut=!camera.ready || camera.fixed_target!=-2;
            for(int i=0;i<3;i++){camera.previous_eye[i]=camera.eye[i];camera.previous_target[i]=camera.target[i];}
            camera.eye[0]=shot.eye.x;camera.eye[1]=shot.eye.y;camera.eye[2]=shot.eye.z;
            camera.target[0]=shot.target.x;camera.target[1]=shot.target.y;camera.target[2]=shot.target.z;
            if(cut){memcpy(camera.previous_eye,camera.eye,sizeof camera.eye);memcpy(camera.previous_target,camera.target,sizeof camera.target);}
            camera.dos=shot;camera.room=shot.eye.room;camera.ready=1;camera.fixed_target=-2;
            return;
        }
    }
    /* DOS normal-Lara effect 0x1df30 changes camera mode/FOV, retaining
       the cinematic eye and target for the next chase-camera tick. */
    if(camera.fixed_target==-2)camera.fixed_target=0;
    if(!camera.ready)camera_bounce=0;
    for(unsigned i=0;i<play.sound_count;i++)if(play.sounds[i].kind==10)camera_bounce=play.sounds[i].id;
    for(unsigned i=0;i<play.sound_count;i++)if(play.sounds[i].kind==8){
        TombActor impact={0};impact.x=play.sounds[i].x;impact.y=play.sounds[i].y;impact.z=play.sounds[i].z;
        camera_bounce=tomb_dos_camera_stomp(&camera.dos.eye,&impact,camera_bounce);
    }
    int spectating=coop_connected && objects.pickup_claims && play.lara.health<=0 && partner.lara.health>0;
    static int last_spectating;
    if(spectating!=last_spectating){camera.ready=0;last_spectating=spectating;}
    TombPlaytest *subject=spectating?&partner:&play;
    TombActor focus=subject->lara.actor;int object=0;TombCameraRequest r=subject->camera_request;
    r.pitch=subject->lara.pitch;r.angle=tomb_word((int)r.angle+(int)(orbit*10430.378350470453));
    if(distance!=1536)r.distance=(int32_t)distance;
    /* DOS moving-lava death shot: chase the object, without a fixed-camera
       record. The direct request stores item index + 1 so item zero is valid. */
    if(r.flags==3 && r.fixed_index<0 && r.item_target>0 && (size_t)(r.item_target-1)<objects.count) {
        const TombObject *o=objects.items+(r.item_target-1);
        focus=o->actor;object=o->object;r.pitch=0;r.item_target=1;
    } else if(objects.camera.active && (objects.camera.active==5 || !(r.flags&(TOMB_CAMERA_COMBAT|TOMB_CAMERA_LOOK)))) {
        if(objects.camera.active==5)r.flags&=~(TOMB_CAMERA_COMBAT|TOMB_CAMERA_LOOK);
        r.fixed_index=(int16_t)objects.camera.index;r.speed=objects.camera.speed;
        if(objects.camera.target>=0) {
            size_t id=(size_t)objects.camera.target;const TombObject *o=objects.items+id;TombModel m;
            object=o->object;r.item_target=1;focus=o->actor;
            if(!tomb_object_supported(object) && tomb_visual_model(visual,object,&m) && m.animation<level->animation_count){focus.animation=(int16_t)m.animation;focus.frame=level->animations[m.animation].first_frame;}
        }
    }
    if(!camera.ready && (play.gameplay_options&TOMB_SKIP_STATS))r.flags|=TOMB_CAMERA_SNAP;
    if(!tomb_camera_tick_effects(&camera,level,visual,&focus,object,sine_table,&r,&camera_bounce,coop_mode?&coop_camera_random:&objects.enemies->random))play.status="DOS camera query failed";
    if(objects.enemies)for(int i=0;i<3;i++)objects.enemies->camera[i]=(int32_t)camera.eye[i];
    objects.peru->camera_target_y=(int32_t)camera.target[1];
}
