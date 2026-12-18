static void rotate_frame(const uint8_t **cursor,const uint8_t *end){
    if(*cursor+2>end)return;
    uint16_t a=tr2_u16(*cursor);*cursor+=2;unsigned x=0,y=0,z=0;
    switch(a>>14){
    case 1:x=a&1023;break;
    case 2:y=a&1023;break;
    case 3:z=a&1023;break;
    default:
        if(*cursor+2>end)return;
        {uint16_t b=tr2_u16(*cursor);*cursor+=2;x=(a>>4)&1023;y=((a&15)<<6)|(b>>10);z=b&1023;}break;
    }
    glRotatef(y*(360.f/1024),0,1,0);glRotatef(x*(360.f/1024),1,0,0);glRotatef(z*(360.f/1024),0,0,1);
}
/* Donor indices follow local indices so interpolation tracks each mesh identity. */
static const Tr2Level *weapon_source(int model_id){
    return tr2_model(level,model_id)?level:weapon_assets;
}
static unsigned weapon_mesh(int model_id,unsigned joint,unsigned fallback){
    const Tr2Level *source=weapon_source(model_id);
    const uint8_t *m=source?tr2_model(source,model_id):NULL;
    if(!m || joint>=tr2_u16(m+4))return fallback;
    return tr2_u16(m+6)+joint+(source==level?0:level->mesh_offsets.count);
}
static unsigned model_mesh(uint32_t id,unsigned start,unsigned i,int track){
    unsigned mesh=start+i;
    if((id==13 || id==51) && i==1 && track){const uint8_t *t=tr2_model(level,91);if(t)mesh=tr2_u16(t+6)+(track==1?1:7);}
    if(id==0 && actor.extra_animation && !cutscene){
        const int s=actor.control.current,frame=actor.control.frame-tr2_i16(level->animations.data+actor.control.animation*32+16);
        int source=-1;
        if(s==7 && i==10)source=frame<180?12:0;
        if(s==9 && (i==0 || i==10))source=frame<401?12:0;
        if(s==10){if((level->custom.options&TR2_CONSISTENT_WEAPONS) && (i==1 || i==4))return mesh;if(i==0)source=12;else if(i==10)source=frame>=316?3:0;else if(i==14)source=0;}
        if(s==10 && i==10 && frame>=316 && (level->custom.options&TR2_CONSISTENT_WEAPONS) && level->custom.last_drawn)
            return weapon_mesh(tr2_weapon_model(level->custom.last_drawn),i,mesh);
        if(source>=0){const uint8_t *m=tr2_model(level,source);if(m && i<tr2_u16(m+4))return tr2_u16(m+6)+i;}
    }
    if(cutscene && id==0){
        /* 43123f starts cinematic Lara with pistol-model thighs. Effects
           14/15 exchange each hand with the corresponding pistol hand. */
        /* The outfit exchange is reversible: after CUT3 changes into the
           wetsuit, restore the usual holster presentation. Each draw event
           removes that side's holstered pistol as it supplies the hand. */
        int pistol_thigh=(i==1 && (cut_pistol_hands&1)) || (i==4 && (cut_pistol_hands&2));
        if(cut_lara_swapped && (i==1 || i==4) && (level->custom.options&TR2_CONSISTENT_WEAPONS)){
            int sidearm=pistol_thigh?0:level->custom.sidearm;
            if(sidearm==1)return cut_meshes[mesh];
            if(sidearm)return weapon_mesh(tr2_weapon_model(sidearm),i,cut_meshes[mesh]);
            /* The donor's bare thighs match the early, classic outfit;
               CUT3's local bare thighs belong to the later wetsuit. */
            const uint8_t *bare=weapon_assets?tr2_model(weapon_assets,0):NULL;
            return bare?level->mesh_offsets.count+tr2_u16(bare+6)+i:mesh;
        }
        if((!cut_lara_swapped && (i==1 || i==4)) || (i==10 && (cut_pistol_hands&2)) || (i==13 && (cut_pistol_hands&1))){
            if(!cut_lara_swapped && pistol_thigh)return mesh;
            if(level->custom.options&TR2_CONSISTENT_WEAPONS){
                if(!level->custom.sidearm)return mesh;
                return weapon_mesh(tr2_weapon_model(level->custom.sidearm),i,mesh);
            }
            const uint8_t *gun=tr2_model(level,1);if(gun)return tr2_u16(gun+6)+i;
        }
        return cut_meshes?cut_meshes[mesh]:mesh;
    }
    if(cut_meshes)return cut_meshes[mesh];
    if(id==0 && world.combat && (i==1 || i==4)){
        int drawn=world.combat->weapon>=1 && world.combat->weapon<=3 && (world.combat->meshes&(i==1?1:2));
        return level->custom.sidearm && !drawn?weapon_mesh(tr2_weapon_model(level->custom.sidearm),i,mesh):mesh;
    }
    if(id==0 && world.combat && world.combat->weapon>=1 && world.combat->weapon<=3){
        if((i==13 && (world.combat->meshes&1)) || (i==10 && (world.combat->meshes&2)))
            mesh=weapon_mesh(tr2_weapon_model(world.combat->weapon),i,mesh);
    }
    if(id==0 && world.combat && world.combat->weapon>=4 && world.combat->weapon<=7 && i==10 && (world.combat->meshes&2))mesh=weapon_mesh(tr2_weapon_model(world.combat->weapon),i,mesh);
    if(id==0 && world.combat->weapon==8 && i==13 && (world.combat->meshes&1)){const uint8_t *flare=tr2_model(level,9);if(flare)mesh=tr2_u16(flare+6)+i;}
    return mesh;
}
/* PS1 28454/41760 -> 66180: additive sprite236, normal palette.
   GPU modulation uses 128 as neutral. Flare randomness is shade, not size. */
static void draw_ps1_glow(int flare,int m16){
    if(!gun_flare_style || !collecting_masks)return;
    int index=sprite_index(236);if(index<0 || (unsigned)index>=level->sprites.count)return;
    const uint8_t *p=level->sprites.data+index*16;
    unsigned tile=tr2_u16(p);if(tile>=level->tile_count)return;
    GLdouble m[16];glGetDoublev(GL_MODELVIEW_MATRIX,m);
    double z=m16?-65:0,cx=m[8]*z+m[12],cy=m[9]*z+m[13],cz=m[10]*z+m[14];
    int r=flare?255:m16?127:63,g=flare?128:m16?112:56,b=flare?128:m16?31:15;
    if(flare){
        int shade=(world.hazards->random_draw&4095)|4096;
        int intensity=(8191-shade)>>5,depth=(int)(-cz/4);
        if(depth>12288)intensity-=(depth-12288)>>5;
        if(intensity<0)intensity=0;
        r=r*intensity>>8;g=g*intensity>>8;b=b*intensity>>8;
    }
    uint32_t rgb=(uint32_t)(r*2)<<16|(uint32_t)(g*2)<<8|(uint32_t)(b*2);
    double scale=flare?1:2;
    int xs[4]={tr2_i16(p+8),tr2_i16(p+12),tr2_i16(p+12),tr2_i16(p+8)};
    int ys[4]={tr2_i16(p+10),tr2_i16(p+10),tr2_i16(p+14),tr2_i16(p+14)};
    float u0=(p[2]+.5f)/256.f,v0=(p[3]+.5f)/256.f;
    float u1=(p[2]+tr2_u16(p+4)/256.f-.5f)/256.f,v1=(p[3]+tr2_u16(p+6)/256.f-.5f)/256.f;
    MaskedFace *f=queue_face(4,-1,textures[tile],ADDITIVE_GLOW);if(!f)return;
    f->depth=-cz;
    for(int i=0;i<4;i++){
        MaskedVertex *v=f->v+i;v->xyz[0]=cx+xs[i]*scale;v->xyz[1]=cy-ys[i]*scale;v->xyz[2]=cz;
        v->uv[0]=(i==0 || i==3)?u0:u1;v->uv[1]=i<2?v0:v1;v->rgb=rgb;
    }
}
int tr2_home_glow_test(void){
    if(!level || !world.hazards || sprite_index(236)<0)return 0;
    int saved=gun_flare_style,collect=collecting_masks,ok=1;
    unsigned random=world.hazards->random_draw;size_t count=masked_count;
    glPushMatrix();glLoadIdentity();glTranslated(10,20,-4096);
    collecting_masks=1;gun_flare_style=0;draw_ps1_glow(0,0);ok=masked_count==count;
    gun_flare_style=1;draw_ps1_glow(0,0);
    ok=ok && masked_count==count+1 && masked_faces[count].v[0].rgb==0x7e701e;
    draw_ps1_glow(0,1);ok=ok && masked_count==count+2 && masked_faces[count+1].v[0].rgb==0xfee03e && masked_faces[count+1].depth==4161;
    world.hazards->random_draw=0;draw_ps1_glow(1,0);
    ok=ok && masked_count==count+3 && masked_faces[count+2].v[0].rgb==0xfc7e7e;
    world.hazards->random_draw=4095;draw_ps1_glow(1,0);
    ok=ok && masked_count==count+4 && masked_faces[count+3].v[0].rgb==0;
    /* Exercise the actual additive pass and verify it restores GL state. */
    glEnable(GL_CULL_FACE);glDisable(GL_BLEND);draw_masked_faces();
    ok=ok && glIsEnabled(GL_CULL_FACE) && !glIsEnabled(GL_BLEND) && glGetError()==GL_NO_ERROR;
    /* Half blend must use the same sorted pass, restore state, and leave
       additive gun glow independent from the transparency selection. */
    GLuint test_page;glGenTextures(1,&test_page);glBindTexture(GL_TEXTURE_2D,test_page);
    unsigned char pixel[4]={255,255,255,255};
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glPushAttrib(GL_ALL_ATTRIB_BITS);glViewport(0,0,16,16);glDisable(GL_SCISSOR_TEST);
    glClearColor(0,0,1,1);glDepthMask(GL_TRUE);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);glPushMatrix();glLoadIdentity();glOrtho(-1,1,-1,1,1,10);glMatrixMode(GL_MODELVIEW);glLoadIdentity();
    for(int kind=HALF_POLYGON;kind<=HALF_COLOURED;kind++){
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        MaskedFace *f=queue_face(4,0,test_page,(enum MaskedKind)kind);
        f->room=-1;
        const double xy[4][2]={{-1,-1},{-1,1},{1,1},{1,-1}};
        for(int j=0;j<4;j++){f->v[j].xyz[0]=xy[j][0];f->v[j].xyz[1]=xy[j][1];f->v[j].xyz[2]=-2;f->v[j].rgb=0xff0000;f->v[j].uv[0]=f->v[j].uv[1]=.5f;}
        GLdouble clip[4]={0,0,-1,0};glClipPlane(GL_CLIP_PLANE0,clip);
        draw_masked_faces();unsigned char rgb[3];glReadPixels(8,8,1,1,GL_RGB,GL_UNSIGNED_BYTE,rgb);
        ok=ok && abs((int)rgb[0]-128)<=1 && rgb[1]==0 && abs((int)rgb[2]-128)<=1;
    }
    glMatrixMode(GL_PROJECTION);glPopMatrix();glMatrixMode(GL_MODELVIEW);glPopAttrib();glDeleteTextures(1,&test_page);
    fprintf(stderr,"TR2 half-transparent polygons, sprites and flat colours: %s\n",ok?"PASS":"FAIL");
    masked_count=count;world.hazards->random_draw=random;gun_flare_style=saved;collecting_masks=collect;glPopMatrix();
    return ok;
}
static void draw_flare_flame(int x,int y){
    const uint8_t *flame=tr2_model(level,235);
    if(!flame)return;
    glPushAttrib(GL_LIGHTING_BIT);
    glTranslatef(x,y,80);
    glRotatef(-16380*(360.f/65536),1,0,0);
    /* TR2 rotates around the flame mesh's local Y axis after pitching it. */
    unsigned angle=((world.hazards->random_draw>>10)&32767)*2;
    glRotatef(angle*(360.f/65536),0,1,0);
    object_light(-1,0,0,0,2048);
    draw_mesh(tr2_u16(flame+6));
    draw_ps1_glow(1,0);
    glPopAttrib();
}
static void model(uint32_t id,int animation,double ticks,double x,double y,double z,double yaw,uint64_t mesh_mask,int item_pitch,int item_roll,int track){
    const uint8_t *m=tr2_model(level,id);if(!m)return;
    unsigned meshes=tr2_u16(m+4),start=tr2_u16(m+6);if(!meshes || meshes>64)return;
    int ring_frame=animation==-2,static_frame=animation==-3;
    const uint8_t *end=level->frames.data+level->frames.count*2;
    float sampled_pose[TOMB_RENDER_NODES][16];
    int sampled=!render_recording && !ring_frame && !static_frame && render_entry;
    if(sampled){
        uint64_t valid=tomb_render_sample_all(&render_entry->pose,render_tick,render_alpha,sampled_pose);
        for(unsigned i=0;i<meshes;i++){
            if(!(valid&(UINT64_C(1)<<i)) || render_entry->pose.nodes[i].identity!=(int)model_mesh(id,start,i,track)){sampled=0;break;}
        }
        /* The loop above validates the active outfit's torso too. The back
           weapon must use that same interpolated torso after a mesh swap. */
    }
    double poses[2][64][16],fraction=0;
    int parents[64];
    /* Snapshot capture and unsnapshotted/menu models retain TR2's original
       frame decoding. Normal world drawing already has these poses. */
    if(!sampled){
        unsigned offset=0,stride=0;
        if(static_frame){
            const uint8_t *frame=tr2_model_static_frame(level,id);if(!frame)return;
            offset=(unsigned)(frame-level->frames.data);
        }else{
        if(animation<0)animation=tr2_u16(m+16);
        if((uint32_t)animation>=level->animations.count)return;
        const uint8_t *a=level->animations.data+animation*32;
        unsigned duration=tr2_u16(a+18)-tr2_u16(a+16)+1;
        unsigned rate=a[4]?a[4]:1;double tick=fmod(ticks,duration);unsigned index=(unsigned)(tick/rate);
        stride=a[5]*2;offset=tr2_u32(a)+index*stride;
        if(ring_frame)offset=tr2_u32(m+12)+(unsigned)ticks*a[5]*2;
        if(offset+18>level->frames.count*2)return;
        fraction=ring_frame?0:(tick-index*rate)/rate;
        const uint8_t *hit=id==0?tr2_hit_frame(level,&world):NULL;
        if(hit){offset=(unsigned)(hit-level->frames.data);fraction=0;}
        if(offset+a[5]*2+18>level->frames.count*2)fraction=0;
        }
        int parent_stack[64],parent_top=0;parents[0]=-1;
        for(unsigned i=1;i<meshes;i++){unsigned flags=tr2_u32(level->trees.data+(tr2_u32(m+8)+(i-1)*4)*4);int parent=(int)i-1;
            if((flags&1) && parent_top)parent=parent_stack[--parent_top];
            if(flags&2)parent_stack[parent_top++]=parent;parents[i]=parent;}
        for(int pass=0;pass<(fraction>0?2:1);pass++){
            const uint8_t *frame=level->frames.data+offset+pass*stride;
            glPushMatrix();glLoadIdentity();glTranslatef(tr2_i16(frame+12),tr2_i16(frame+14),tr2_i16(frame+16));frame+=18;
            int stack=0;rotate_frame(&frame,end);glGetDoublev(GL_MODELVIEW_MATRIX,poses[pass][0]);uint32_t tree=tr2_u32(m+8);
            for(unsigned i=1;i<meshes;i++){
                const uint8_t *bone=level->trees.data+(tree+(i-1)*4)*4;uint32_t flags=tr2_u32(bone);
                if((flags&1) && stack){glPopMatrix();stack--;}
                if(flags&2){glPushMatrix();stack++;}
                glTranslatef((float)tr2_i32(bone+4),(float)tr2_i32(bone+8),(float)tr2_i32(bone+12));
                /* The six CUT1 picture planes sit 20 units ahead of the lid.
                   Leave one unit of clearance so its backing cannot z-fight. */
                if(cut1_laptop && id==128)glTranslatef(-19,0,0);
                if(frame+4>end)break;const uint8_t *rotation_end=end,*rotation=frame;unsigned packed_size=(tr2_u16(frame)>>14)?2:4;frame+=packed_size;
                Tr2Combat *g=world.combat;
                if(id==0 && !actor.extra_animation && g && g->weapon>=1 && g->weapon<=3 && actor.gun_status>=2 && actor.gun_status<=4 && i>=8 && i<=13){
                    int arm=i>=11?0:1;const Tr2Level *assets=tr2_weapon_assets(level,1);const uint8_t *pistol=tr2_model(assets,1);
                    if(pistol){int f=g->arms[arm].frame;unsigned an=tr2_u16(pistol+16)+(f<5?0:f<13?1:f<24?2:3);
                        if(an<assets->animations.count){const uint8_t *aa=assets->animations.data+an*32;unsigned off=tr2_u32(aa)+(unsigned)(f-tr2_i16(aa+16))*aa[5]*2;
                            if(off+18<assets->frames.count*2){rotation_end=assets->frames.data+assets->frames.count*2;rotation=assets->frames.data+off+18;for(unsigned j=0;j<i && rotation+4<=rotation_end;j++)rotation+=(tr2_u16(rotation)>>14)?2:4;}}
                    }
                    /* 41a58f / 41b25e restore Lara's basis at each shoulder
                       before applying the independent arm rotation. */
                    if(i==8 || i==11){
                        double shoulder[16];glGetDoublev(GL_MODELVIEW_MATRIX,shoulder);
                        glLoadIdentity();glTranslated(shoulder[12],shoulder[13],shoulder[14]);
                        const Tr2ArmAim *aim=&g->arms[arm].aim;
                        glRotated(aim->yaw*(360.0/65536),0,1,0);
                        glRotated(aim->pitch*(360.0/65536),1,0,0);
                        glRotated(aim->roll*(360.0/65536),0,0,1);
                    }
                }
                /* DrawLara 41a174 and DrawLara_I 41adbc take the torso and head
                   from the M16 frame in standing aim, fire and unaim states. */
                int rifle_state=g?g->rifle.control.current:0;
                int m16_upper_body=g && g->weapon==5 && (i==7 || i==14) &&
                    (rifle_state==0 || rifle_state==2 || rifle_state==4);
                if(id==0 && !actor.extra_animation && g && ((g->rifle_active && ((i>=8 && i<=13) || m16_upper_body)) || (g->weapon==8 && g->flare_control && i>=11 && i<=13))){
                    const Tr2Level *assets=g->rifle_active?tr2_weapon_assets(level,tr2_weapon_model(g->weapon)):level;
                    const uint8_t *aa=assets->animations.data+g->rifle.control.animation*32;unsigned off=tr2_u32(aa)+(unsigned)(g->rifle.control.frame-tr2_i16(aa+16))*aa[5]*2;
                    if(off+18<assets->frames.count*2){rotation_end=assets->frames.data+assets->frames.count*2;rotation=assets->frames.data+off+18;for(unsigned j=0;j<i && rotation+4<=rotation_end;j++)rotation+=(tr2_u16(rotation)>>14)?2:4;}
                }
                rotate_frame(&rotation,rotation_end);
                if(ring_frame && id==121 && i>=2 && i<=4){
                    int seconds=world.inventory->ticks/30;
                    int angle=i==2?-(seconds%60)*1092:i==3?-(seconds%3600)*182/10:-(seconds/60)*182/10;
                    glRotatef(angle*(360.f/65536),0,0,1);
                }
                glRotatef(tr2_creature_joint_rotation((int)id,(int)i,model_creature)*(360.f/65536),0,(id==29 && i==15) || id==22?0:1,(id==29 && i==15) || id==22?1:0);
                if(id==0 && (i==7 || i==14)){Tr2Look pose;tr2_combat_look_pose(&actor,world.combat,&look,&pose);glRotatef((i==7?pose.torso_yaw:pose.yaw)*(360.f/65536),0,1,0);glRotatef((i==7?pose.torso_pitch:pose.pitch)*(360.f/65536),1,0,0);}
                glGetDoublev(GL_MODELVIEW_MATRIX,poses[pass][i]);
            }
            while(stack-- >0)glPopMatrix();glPopMatrix();
        }
    }
    glPushMatrix();if(world_fog && !render_recording && !sky_mesh)load_view_origin(x,y,z);else glTranslated(x,y,z);glRotated(yaw,0,1,0);
    glRotated(item_pitch*(360.0/65536),1,0,0);glRotated(item_roll*(360.0/65536),0,0,1);
    for(unsigned i=0;i<meshes;i++){
        int stone=(id==41 || id==43) && !(mesh_mask&(UINT64_C(1)<<i));
        if(!render_recording && !stone && !(mesh_mask&(UINT64_C(1)<<i)))continue;
        unsigned mesh=model_mesh(id,start,i,track);
        if(stone){const uint8_t *statue=tr2_model(level,id+1);if(statue && i<tr2_u16(statue+4))mesh=tr2_u16(statue+6)+i;}
        int saved_shade=object_shade;glPushMatrix();
        if(sampled){load_view_pose(sampled_pose[i]);}
        else{
            double matrix[16];for(int j=0;j<16;j++)matrix[j]=poses[0][i][j]+(fraction>0?(poses[1][i][j]-poses[0][i][j])*fraction:0);
            glMultMatrixd(matrix);
        }
        if(render_recording){render_matrix(&render_entry->pose,(int)i,parents[i],(int)mesh);glPopMatrix();continue;}
        if(!sampled && !ring_frame && render_entry)render_sample(&render_entry->pose,(int)i,(int)mesh);
        draw_mesh(mesh);
        if(id==0 && i==13 && world.combat->weapon==8 && (world.combat->meshes&1) && world.combat->arms[0].flash){
            draw_flare_flame(11,32);
        }
        /* DrawLara 41a359..41a388 only selects a hand-weapon draw path for
           gun states 2..5. Snowmobile firing also sets right_arm.flash_gun,
           but Lara's hands are busy, so that counter is not a hand flash. */
        int hand_weapon=actor.gun_status>=2 && actor.gun_status<=5;
        if(id==0 && hand_weapon && i==10 && world.combat->weapon==5 && world.combat->arms[1].flash){
            const uint8_t *flash=tr2_model(level,241);
            if(flash){glPushAttrib(GL_LIGHTING_BIT);object_light(-1,0,0,0,2560);glTranslatef(0,400,99);glRotatef(-15470*(360.f/65536),1,0,0);glRotatef((8192+(world.hazards->random_draw&16384))*(360.f/65536),0,0,1);draw_mesh(tr2_u16(flash+6));draw_ps1_glow(0,1);glPopAttrib();}
        }
        if(id==0 && hand_weapon && (i==10 || i==13) && world.combat->weapon>=1 && world.combat->weapon<=3 && world.combat->arms[i==13?0:1].flash){
            const uint8_t *flash=tr2_model(level,240);int weapon=world.combat->weapon;
            if(flash){glPushAttrib(GL_LIGHTING_BIT);object_light(-1,0,0,0,weapon==1?5120:weapon==2?4096:2560);glTranslatef(0,weapon==1?185:weapon==2?215:200,weapon==1?40:weapon==2?65:50);glRotatef(-16380*(360.f/65536),1,0,0);glRotatef((world.hazards->random_draw&65535)*(360.f/65536),0,0,1);draw_mesh(tr2_u16(flash+6));draw_ps1_glow(0,0);glPopAttrib();}
        }
        glPopMatrix();object_shade=saved_shade;
    }
    /* DrawLara back weapon, 0x41a2a8: attach mesh 14 to the torso with
       the weapon's final bone offset and initial packed rotation. */
    if(!render_recording && id==0 && world.combat->back_weapon){
        int model_id=tr2_weapon_model(world.combat->back_weapon);
        const Tr2Level *source=weapon_source(model_id);
        const uint8_t *gun=source?tr2_model(source,model_id):NULL;
        if(gun){uint32_t tree=tr2_u32(gun+8)+13*4,off=tr2_u32(gun+12);
            if(tree+4<=source->trees.count && off+18<source->frames.count*2){const uint8_t *b=source->trees.data+tree*4,*rotation=source->frames.data+off+18;
                const uint8_t *rotation_end=source->frames.data+source->frames.count*2;
                for(int j=0;j<14 && rotation+4<=rotation_end;j++)rotation+=(tr2_u16(rotation)>>14)?2:4;
                glPushMatrix();
                if(sampled){load_view_pose(sampled_pose[7]);}
                else{
                    double matrix[16];for(int j=0;j<16;j++)matrix[j]=poses[0][7][j]+(fraction>0?(poses[1][7][j]-poses[0][7][j])*fraction:0);
                    glMultMatrixd(matrix);if(render_entry)render_sample(&render_entry->pose,7,(int)model_mesh(id,start,7,track));
                }
                glTranslatef(tr2_i32(b+4),tr2_i32(b+8),tr2_i32(b+12));rotate_frame(&rotation,rotation_end);draw_mesh(weapon_mesh(model_id,14,0));glPopMatrix();
            }
        }
    }glPopMatrix();
}
