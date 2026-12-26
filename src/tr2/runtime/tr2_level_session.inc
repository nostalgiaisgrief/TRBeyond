void tr2_home_close(void){
    reflection_close();
    quick_draw=0;
    tomb_render_surface_free(&resolution_surface);
    tomb_render_surface_free(&aspect_surface);
    tr2_audio_close();
    free(render_entries);render_entries=render_entry=NULL;render_count=0;render_tick=0;render_alpha=1;
    if(level){glDeleteTextures((GLsizei)level->tile_count,textures);glDeleteTextures((GLsizei)level->tile_count,water_textures);if(water_mesh_lists)glDeleteLists(water_mesh_lists,(GLsizei)level->mesh_offsets.count);if(mesh_lists)glDeleteLists(mesh_lists,(GLsizei)level->mesh_offsets.count);tr2_world_free(&world);tr2_free(level);}
    for(int i=0;i<1024;i++){free(water_faces[i]);water_faces[i]=NULL;}
    for(int i=0;i<1024;i++){free(room_priority[i]);room_priority[i]=NULL;}
    if(weapon_assets){glDeleteTextures((GLsizei)weapon_assets->tile_count,weapon_textures);glDeleteTextures((GLsizei)weapon_assets->tile_count,weapon_water_textures);tr2_free(weapon_assets);weapon_assets=NULL;}
    free(cut_meshes);cut_meshes=NULL;
    free(mesh_has_mask);mesh_has_mask=NULL;
    free(masked_faces);masked_faces=NULL;masked_count=masked_capacity=0;
    free(mesh_radius);mesh_radius=NULL;
    level=NULL;mesh_lists=water_mesh_lists=0;memset(&world,0,sizeof world);memset(textures,0,sizeof textures);
}
static int cut_room(int x,int y,int z,int fallback){
    /* Tomb2.exe 4123b0 tests the interior sectors of every room. */
    for(unsigned i=0;i<level->room_count;i++){
        const Tr2Room *r=level->rooms+i;
        if(x>=r->x+1024 && x<r->x+(r->nx-1)*1024 && z>=r->z+1024 && z<r->z+(r->nz-1)*1024 && y>=r->top && y<=r->bottom)return (int)i;
    }
    return fallback;
}
static void cut_actor(Tr2Actor *a,int id,Tr2Object *object){
    a->x=world.cinematic_origin.x;a->y=world.cinematic_origin.y;a->z=world.cinematic_origin.z;a->yaw=(int16_t)scene_yaw;
    int joint[3]={0};if(tr2_joint(level,a,id,0,joint))a->room=(int16_t)cut_room(joint[0],joint[1],joint[2],a->room);
    if(object){
        if((a->control.flags&128) && object->status!=3)
            tr2_dynamic_light(&world,joint[0],joint[1],joint[2],12,11);
        tr2_object_animate(level,object);
    }else tr2_animate(level,a);
    for(int i=0;i<a->event_count;i++)if(a->event_kind[i]==6){
        int effect=a->event_value[i];
        if(effect==14 && !object)cut_pistol_hands^=2;
        if(effect==15 && !object)cut_pistol_hands^=1;
        if(effect>=18 && effect<=20){
            const uint8_t *m=tr2_model(level,id),*replacement=tr2_model(level,97+effect-18);
            if(!m || !replacement)continue;
            unsigned count=tr2_u16(m+4),first=tr2_u16(m+6),other=tr2_u16(replacement+6);
            if(count>tr2_u16(replacement+4) || first+count>level->mesh_offsets.count || other+count>level->mesh_offsets.count)continue;
            for(unsigned n=0;n<count;n++){
                unsigned original=cut_meshes[first+n];cut_meshes[first+n]=cut_meshes[other+n];cut_meshes[other+n]=original;
            }
            if(!object && effect==20){cut_lara_swapped=cut_meshes[first]!=first;cut_pistol_hands=0;}
        }
        if(effect==21 && object)object->status=3;
        if(effect==22 && object)object->status=1;
        if(effect==23)a->control.flags|=128;
        if(effect==24)a->control.flags&=(uint16_t)~128u;
        if(effect==26)hair_state.ready=0;
    }
}
enum { RESTART_ENTRY=2 };
static int open_session(const char *root,const char *filename,int level_index,const char *slot,int flags,int item,int extra,int carry,unsigned options,const unsigned char choices[7]){
    char path[MAX_PATH],error[256];
    snprintf(path,sizeof path,"%s/sine.bin",root);if(!tr2_math_load(path))return 0;
    snprintf(path,sizeof path,"%s/%s",root,filename);Tr2Level *candidate=tr2_load(path,error,sizeof error);
    if(!candidate){fprintf(stderr,"TR2: %s\n",error);return 0;}
    if(!candidate->water_tint_authored)tr2_water_campaign_tint(filename,candidate->water_tint);
    Tr2World fresh={0};Tr2Actor start={0};Tr2Water supply={1800,0};
    int cinema=level_index<0,restart=carry==RESTART_ENTRY;
    if(candidate->tile_count>256 || candidate->lara<0 || (!cinema && !tr2_actor_init(candidate,&start)) || !tr2_world_init(candidate,&fresh)){tr2_free(candidate);return 0;}
    Tr2CampaignTotals totals=cinema || carry?prior_totals:(Tr2CampaignTotals){0};
    if(cinema){start=fresh.objects[candidate->lara].pose;fresh.cinematic_active=1;fresh.cinematic_frame=-1;
        fresh.cinematic_origin=(Tr2Position){start.x,start.y,start.z,start.room,0};fresh.cinematic_yaw=scene_yaw;}
    else {
        if(restart){
            /* Entry inventory and prior totals also survive a manual save/load.
               Rebuild the world without awarding starting items a second time. */
            *fresh.inventory=*world.start_inventory;
            *fresh.combat=*world.start_combat;
            tr2_campaign_entry(&fresh);
            fresh.combat->back_weapon=world.start_combat->back_weapon;
            *fresh.start_combat=*fresh.combat;
        }else if(carry){
            Tr2World previous={0};previous.inventory=&carry_inventory;previous.combat=&carry_combat;
            tr2_campaign_carry(&fresh,&previous);totals=tr2_campaign_totals();
            /* The two extra quest pickup slots have no meaning across editions. */
            if(level && level->golden_mask!=candidate->golden_mask){
                fresh.inventory->count[205]=fresh.inventory->count[206]=0;
                *fresh.start_inventory=*fresh.inventory;
            }
        }else tr2_campaign_start(&fresh,level_index);
        if(!slot && level_index>1){
            if(!restart)tr2_campaign_inventory_flags(&fresh,flags);
            if(item){tr2_inventory_add(&fresh,item);tr2_campaign_entry(&fresh);}
            if(!tr2_arrival_start(candidate,&fresh,&start,extra)){tr2_world_free(&fresh);tr2_free(candidate);return 0;}
        }
    }
    if(choices && !carry && !slot && !cinema)tr2_start_weapons(&fresh,choices);
    candidate->custom=(Tr2Customisation){.options=options,.sidearm=fresh.inventory->count[135]?1:0,.last_drawn=fresh.combat->last_weapon};
    if(fresh.combat->weapon==2 || fresh.combat->weapon==3)candidate->custom.sidearm=fresh.combat->weapon;
    if(!restart && (cinema || carry) && (carry_custom.options&TR2_CONSISTENT_WEAPONS) && !(flags&1)){
        candidate->custom=carry_custom;
        candidate->custom.swim_override=candidate->custom.swim_jump_held=candidate->custom.swim_tap_ticks=0;
        candidate->custom.switch_pending=candidate->custom.campaign_home=0;
        fresh.combat->back_weapon=carry_combat.back_weapon;
        if(!cinema && carry_custom.last_drawn){
            fresh.combat->weapon=fresh.combat->requested=fresh.combat->last_weapon=carry_custom.last_drawn;
        }
        *fresh.start_combat=*fresh.combat;
    }
    if(slot && !tr2_load_save(slot,candidate,&fresh,&start,&supply,&totals)){tr2_world_free(&fresh);tr2_free(candidate);return 0;}
    tr2_home_close();session_level=level_index;prior_totals=totals;campaign_home_exit=0;level=candidate;world=fresh;actor=start;water=supply;cutscene=cinema;cut_pistol_hands=0;level->world=&world;world.lara=&actor;if(!slot)tr2_tps_level(&actor);
    if(!cinema)tr2_no_enemies_apply(level,&world);
    cut_lara_swapped=0;campaign_home_exit=level->custom.campaign_home;autosave_due=0;autosave_inventory(1);
    const char *basename=strrchr(filename,'/');basename=basename?basename+1:filename;
    const char *backslash=strrchr(basename,'\\');
    cut1_laptop=cinema && !_stricmp(backslash?backslash+1:basename,"CUT1.TR2");
    cut3_grips=cinema && !_stricmp(backslash?backslash+1:basename,"CUT3.TR2") && level->textures.count>593;
    if(cinema){
        cut_meshes=malloc(level->mesh_offsets.count*sizeof *cut_meshes);
        if(!cut_meshes){tr2_home_close();return 0;}
        for(unsigned i=0;i<level->mesh_offsets.count;i++)cut_meshes[i]=i;
    }
    init_draw_distance();
    if(!water_surfaces_init()){tr2_home_close();return 0;}
    priority_flip=world.flip_status;
    for(unsigned i=0;i<level->room_count;i++)room_priority[i]=tr2_room_priorities(level->rooms+i);

    world.assault_scores=*tr2_scores_saved();
    health_previous=actor.control.health;health_timer=100;death_ticks=death_return=0;
    memset(&camera,0,sizeof camera);memset(&look,0,sizeof look);memset(&hair_state,0,sizeof hair_state);
    memset(pickup_icons,0,sizeof pickup_icons);
    previous_input=0;simulation_ticks=hair_random=0;hair_wind=light_phase=texture_phase=camera_water=world_fog=0;accumulator=0;
    for(int i=0;i<32;i++){hair_random=hair_random*0x41c64e6du+12345;water_offsets[i]=(int)((hair_random>>16)&31);}
    if(cutscene || world.cinematic_active)camera.position.room=actor.room;
    if(cutscene || world.cinematic_active)tr2_world_camera(level,&world,&actor,&camera,&look);else tr2_camera_tick(level,&actor,&camera);
    mesh_radius=calloc(level->mesh_offsets.count,sizeof *mesh_radius);
    mesh_has_mask=calloc(level->mesh_offsets.count,1);
    if(!mesh_has_mask || !mesh_radius){tr2_home_close();return 0;}
    if(level_index==0 || level_index==18 || (level->custom.options&TR2_CONSISTENT_WEAPONS)){
        for(int gun=1;gun<=7;gun++)if(!tr2_model(level,tr2_weapon_model(gun))){
            snprintf(path,sizeof path,"%s/DATA/%s.TR2",root,level->golden_mask?"LEVEL1":"WALL");
            weapon_assets=tr2_load(path,error,sizeof error);
            if(weapon_assets && weapon_assets->tile_count<=256){upload_pages(weapon_assets,weapon_textures,0);upload_pages(weapon_assets,weapon_water_textures,1);}
            else{if(weapon_assets)tr2_free(weapon_assets);weapon_assets=NULL;fprintf(stderr,"TR2B weapon meshes unavailable: %s\n",path);}
            break;
        }
    }
    level->weapon_donor=weapon_assets;
    update_eye();init_geometry();
    render_count=render_hair()+2;render_entries=calloc(render_count,sizeof *render_entries);
    if(!render_entries){tr2_home_close();return 0;}tr2_home_interpolation_reset();
    /* Sound availability does not prevent rendering or controlling Lara. */
    if(!tr2_audio_init(level,root))fprintf(stderr,"TR2 Home audio unavailable\n");
    fprintf(stderr,"TR2B: %s, Lara item %d room %d at %d,%d,%d yaw %d\n",filename,level->lara,actor.room,actor.x,actor.y,actor.z,actor.yaw);
    return 1;
}
int tr2_level_open(const char *root,const char *filename,int index){return open_session(root,filename,index,NULL,0,0,0,0,index<0?carry_custom.options:0,NULL);}
int tr2_level_start(const char *root,const char *filename,int index,int flags,int item,int extra,int campaign_home,int carry,unsigned options,const unsigned char choices[7]){
    if(!open_session(root,filename,index,NULL,flags,item,extra,carry,options,choices))return 0;
    level->custom.campaign_home=campaign_home_exit=index==0 && campaign_home;
    return 1;
}
static int on_home_gate_tiles(const Tr2Actor *a){
    /* ASSAULT room 50: four gravel quads along the west face of the estate gate. */
    return a->room==50 && a->x>=58368 && a->x<59392 && a->z>=68608 && a->z<72704 &&
        a->y==2560 && a->control.health>0 && !(a->control.flags&8);
}
int tr2_level_restart(const char *root,const char *file,int index,int extra){
    return open_session(root,file,index,NULL,0,0,extra,RESTART_ENTRY,level->custom.options,NULL);
}
int tr2_level_save(const char *path,int index){return tr2_slot_write(path,index,level,&world,&actor,&water,&prior_totals);}
int tr2_level_restore(const char *root,const char *file,int index,const char *path){return open_session(root,file,index,path,0,0,0,0,0,NULL);}
