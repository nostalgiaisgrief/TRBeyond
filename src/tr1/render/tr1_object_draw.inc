static void vr_upright_sprite_matrix(const float position[16],double m[16]){
    double head[3];tomb_vr_point(&vr,vr.input.head.p,head);double dx=head[0]-position[12],dz=head[2]-position[14],n=hypot(dx,dz);
    if(n<1){dx=0;dz=-1;n=1;}
    memset(m,0,16*sizeof *m);m[0]=-dz/n;m[2]=dx/n;m[5]=-1;m[8]=dx/n;m[10]=dz/n;
    for(int j=0;j<3;j++)m[12+j]=position[12+j];m[15]=1;
}
static void draw_billboard(int sprite,const float position[16],int intensity,int pickup_room) {
    const unsigned char *p=visual->sprite_textures+16*sprite;
    GLdouble view[16];glGetDoublev(GL_MODELVIEW_MATRIX,view);double v[3];
    for(int i=0;i<3;i++)v[i]=view[i]*position[12]+view[4+i]*position[13]+view[8+i]*position[14]+view[12+i];
    if(v[2]>=-10 || v[2]<=-world_far_distance)return;
    float left=(float)s16(p+8),top=-(float)s16(p+10),right=(float)s16(p+12),bottom=-(float)s16(p+14);
    float u=p[2]/256.f,t=p[3]/256.f,du=(u16(p+4)+1)/65536.f,dv=(u16(p+6)+1)/65536.f;
    glPushMatrix();
    if(play.shooter.mode==TOMB_MODE_VR && xr.render_eye>=0 && !cinema_mode){
        double m[16];vr_upright_sprite_matrix(position,m);glMultMatrixd(m);
    }else{glLoadIdentity();glTranslatef((float)v[0],(float)v[1],(float)v[2]);}
    glEnable(GL_TEXTURE_2D);glEnable(GL_ALPHA_TEST);glBindTexture(GL_TEXTURE_2D,tiles[(lighting_rgba()?0:visual->tile_count)+u16(p)]);lighting_filter();glColor3f(1,1,1);
    int depth=settings_draw_distance==DRAW_NO_FOG?0:(int)-v[2];
    if(settings_draw_distance==DRAW_SMOOTH_FOG)depth=tomb_camera_distance(v[0],v[1],v[2]);
    int shade=extended_fog_enabled()?fmin(8191,fmax(0,max_distance_fog_shade(intensity,depth))):tomb_sprite_shade((int16_t)intensity,depth);
    if(shade<0){glPopMatrix();return;}
    /* Keep the image on the original billboard, but fold its depth proxy onto
       a supporting plane. The proxy is evaluated along each viewing ray, so
       image size/UVs stay unchanged and solid foreground objects still occlude. */
    int pickup=pickup_room>=0;
    light_UseProgram(pickup?pickup_program:shade_program);
    light_Uniform4f(pickup?pickup_bounds:shade_bounds,u+.5f/256,t+.5f/256,u+du-.5f/256,t+dv-.5f/256);
    if(pickup){
        double normal[3]={0,1,0};TombSectorRef ref;TombHeights h;
        if(tomb_find_sector(level,(int)position[12],(int)position[13],(int)position[14],pickup_room,&ref) &&
           tomb_static_heights(level,ref,(int)position[12],(int)position[14],0,&h) && abs(h.floor-(int)position[13])<256){
            for(int axis=0;axis<2;axis++){
                int x=(int)position[12],z=(int)position[14];TombHeights lo,hi;
                if(tomb_static_heights(level,ref,x-(axis==0?32:0),z-(axis==1?32:0),0,&lo) &&
                   tomb_static_heights(level,ref,x+(axis==0?32:0),z+(axis==1?32:0),0,&hi) && abs(hi.floor-lo.floor)<=128)
                    normal[axis==0?0:2]=-(hi.floor-lo.floor)/64.0;
            }
        }
        double n[3];for(int j=0;j<3;j++)n[j]=view[j]*normal[0]+view[4+j]*normal[1]+view[8+j]*normal[2];
        light_Uniform4f(pickup_plane,(float)n[0],(float)n[1],(float)n[2],(float)(n[0]*v[0]+n[1]*v[1]+n[2]*v[2]-8));
    }
    light_ActiveTexture(0x84c1);glBindTexture(GL_TEXTURE_2D,tiles[visual->tile_count*2]);light_ActiveTexture(0x84c0);glColor3f(shade/8192.f,0,0);lighting_options(pickup);light_Uniform1i(pickup?pickup_material:shade_material,lighting_rgba()?-4:-1);light_Uniform1i(pickup?pickup_water:shade_water,water_tint(water_object));if(!pickup)light_Uniform1i(shade_warp,0);
    glBegin(GL_QUADS);glTexCoord2f(u,t);glVertex3f(left,top,0);glTexCoord2f(u+du,t);glVertex3f(right,top,0);glTexCoord2f(u+du,t+dv);glVertex3f(right,bottom,0);glTexCoord2f(u,t+dv);glVertex3f(left,bottom,0);glEnd();light_UseProgram(0);glPopMatrix();
}
static int draw_object(const TombObject *o) {
    water_object=(level->rooms[o->actor.room].flags&1)!=0;
    if(o->object==6){
        const TombPlaytest *owner=coop_connected?coop.players[(size_t)(o-objects.items)>=objects.source_count]:&play;
        return draw_lara_actor(o,owner);
    }
    if(o->object==168){
        const TombActor *a=&o->actor;if(a->animation<0 || (size_t)a->animation>=visual->mesh_count)return 0;
        render_select(render_object_key(o),a,0);glPushMatrix();glTranslatef((float)a->x,(float)a->y,(float)a->z);
        glRotatef(a->yaw*(360.f/65536.f),0,1,0);glRotatef(a->current*(360.f/65536.f),1,0,0);glRotatef(a->goal*(360.f/65536.f),0,0,1);
        TombLighting old=model_light;int32_t point[3]={a->x,a->y,a->z};tomb_light_room(visual->lighting+a->room,point,lighting_depth(),sine_table,&model_light);light_in_view();mesh(visual->meshes+a->animation);model_light=old;glPopMatrix();render_track=SIZE_MAX;return 1;
    }
    /* SetupObjects assigns DrawDummy (1ac80) to these controllers. */
    if(o->object==170 || o->object==183 || o->object==128 || o->object==179 || o->object==177)return 1;
    TombModel m;TombPose a,b;const TombActor *actor=&o->actor;
    int pod_open=0;if(o->object==163 || o->object==181)for(size_t j=0;j<objects.count;j++)if(o==objects.items+j)pod_open=objects.enemies->items[j].flags!=0;
    render_select(render_object_key(o),actor,(o->object>=48 && o->object<=51));
    const TombCreature *creature=NULL;
    if((tomb_enemy_object(o->object) || o->object==24) && objects.enemies)for(size_t i=0;i<objects.count;i++)if(o==objects.items+i){creature=objects.enemies->items+i;break;}
    if(!tomb_visual_model(visual,o->object,&m) || !m.mesh_count || m.mesh_count>64 || actor->animation<0 || (size_t)actor->animation>=level->animation_count)return 0;
    const TombAnim *anim=level->animations+actor->animation;
    int rate=visual->animations[32*actor->animation+4],frame=actor->frame-anim->first_frame;
    if(!rate || (frame<0 && o->object!=29))return 0;
    int key=frame/rate;float t=(float)(frame%rate)/rate;
    if(o->object==29){
        if(!tomb_visual_skateboard_key(visual,actor->animation,key,&a))return 0;
        if(!tomb_visual_skateboard_key(visual,actor->animation,key+1,&b))b=a;
    }else{
        if(!tomb_visual_key(visual,actor->animation,(size_t)key,&a) || a.count!=m.mesh_count)return 0;
        if(!tomb_visual_key(visual,actor->animation,(size_t)key+1,&b))b=a;
    }
    glPushMatrix();glTranslatef((float)actor->x,(float)actor->y,(float)actor->z);
    glRotatef(actor->yaw*(360.f/65536.f),0,1,0);
    if(creature){glRotatef(creature->pitch*(360.f/65536.f),1,0,0);glRotatef(creature->roll*(360.f/65536.f),0,0,1);}
    int intensity=-1;for(size_t i=0;i<objects.count;i++)if(o==objects.items+i){intensity=level->items[i].intensity;break;}
    actor_lighting(actor,&a,intensity,creature?creature->pitch:0,creature?creature->roll:0);
    glTranslatef(a.root[0]+t*(b.root[0]-a.root[0]),a.root[1]+t*(b.root[1]-a.root[1]),a.root[2]+t*(b.root[2]-a.root[2]));
    int door=o->object>=57 && o->object<=64;
    /* Open panels can lie exactly on room walls. Resolve equal-depth surfaces
       in favour of the panel without moving its geometry or collision. */
    if(door){glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-1,-1);}
    rotate_pose(&a,&b,0,t);crystal_render=o->object==83;mesh(visual->meshes+m.mesh_start);crystal_render=0;
    GLfloat stack[64][16];int depth=0,parents[64],parent=0;
    for(unsigned i=1;i<m.mesh_count;i++) {
        const unsigned char *bone=visual->trees+4*m.tree_word+(i-1)*16;int flags=s32(bone);
        if(flags&1){if(!depth){glPopMatrix();return 0;}parent=parents[depth-1];glLoadMatrixf(stack[--depth]);}
        if(flags&2){if(depth>=64){glPopMatrix();return 0;}parents[depth]=parent;glGetFloatv(GL_MODELVIEW_MATRIX,stack[depth++]);}
        glTranslatef((float)s32(bone+4),(float)s32(bone+8),(float)s32(bone+12));rotate_pose(&a,&b,(int)i,t);
        if(creature && ((o->object==34 && i==2) || ((o->object>=30 && o->object<=32) && i==1) || (o->object==7 && i==3) || (o->object==8 && i==14) || (o->object==18 && (i==11 || i==12)) || (o->object==19 && i==22) || (o->object==24 && i==3) || ((o->object==27 || o->object==28) && i==7) || ((o->object==10 || o->object==11) && i==8) || ((o->object==12 || o->object==13 || o->object==14) && i==20) || (o->object==15 && i==14) || ((o->object==16 || o->object==17) && i==2)))glRotatef(creature->head*(360.f/65536.f),0,1,0);
        if(creature && o->object>=20 && o->object<=22){if(i==1)glRotatef(creature->head*(360.f/65536.f),0,1,0);if(i==3)glRotatef(creature->neck*(360.f/65536.f),0,1,0);}
        if(creature && o->object==33 && i==3){glRotatef(creature->head*(360.f/65536.f),1,0,0);glRotatef(creature->neck*(360.f/65536.f),0,0,1);}
        if(creature && o->object==23 && i==11){glRotatef(creature->head*(360.f/65536.f),0,1,0);glRotatef(creature->neck*(360.f/65536.f),1,0,0);}
        if((o->object==163 || o->object==181) && i>=9 && (pod_open || i<=23) && !render_recording){++render_node;parent=(int)i;continue;}
        render_parent=parent;if(o->object==46){++render_node;}else if(((o->object!=24 || i<11 || i>14) && ((o->object!=21 && o->object!=22) || i<15 || i>20)) || render_recording)cinematic_mesh(o->object,(int)i,visual->meshes+m.mesh_start+i);else ++render_node;parent=(int)i;
    }
    if(door)glDisable(GL_POLYGON_OFFSET_FILL);
    glPopMatrix();render_track=SIZE_MAX;
    if(o->object==30){
        TombModel board,kid;if(!tomb_visual_model(visual,29,&board) || !tomb_visual_model(visual,30,&kid))return 0;
        TombObject skateboard=*o;skateboard.object=29;skateboard.actor.animation=(int16_t)(actor->animation-kid.animation+board.animation);
        render_secondary=1+objects.count+TOMB_DART_CAPACITY+256+(size_t)(o-objects.items);
        int ok=draw_object(&skateboard);render_secondary=SIZE_MAX;if(!ok)return 0;
    }
    if(o->object==46 && !render_recording)
        tr1_lightning_draw(&objects,o,visual,sine_table,render_tick,settings_detail,settings_full_colour);
    if(o->object==44){TombObject head;if(!tomb_folly_head(&objects,o,&head))return 0;
        render_secondary=1+objects.count+TOMB_DART_CAPACITY+256+(size_t)(o-objects.items);
        int ok=draw_object(&head);render_secondary=SIZE_MAX;return ok;
    }
    return 1;
}
/* Inventory models use their resting pose at native world scale. Centre their
   footprint on the pickup and put the bottom above its authored support. */
static int draw_pickup_model(const TombObject *o,int16_t visual_yaw){
    if(play.shooter.mode==TOMB_MODE_VR && vr.ready){
        TombVrPickupPose pickup;if(!tomb_vr_pickup_pose(&vr,&play,o,visual_yaw,&pickup))return 0;
        TombPose light=pickup.pose;float cx=(light.bounds[0]+light.bounds[1])*.5f,cz=(light.bounds[4]+light.bounds[5])*.5f,bottom=light.bounds[3];
        for(int i=0;i<6;i++)light.bounds[i]=(int16_t)(light.bounds[i]-(i<2?cx:i<4?bottom:cz));
        actor_lighting(&pickup.light_actor,&light,-1,0,0);
        int held=0;for(int h=0;h<2;h++)if(vr.hands[h].pickup>=0 && (size_t)vr.hands[h].pickup<objects.count && o==objects.items+vr.hands[h].pickup)held=1;
        for(unsigned i=0;i<pickup.model.mesh_count;i++){
            if(held)pickup.matrix[i][13]+=vr.view_offset;
            glPushMatrix();glMultMatrixd(pickup.matrix[i]);mesh(visual->meshes+pickup.model.mesh_start+i);glPopMatrix();
        }
        return 1;
    }
    int id=tomb_pickup_model(o->object);TombModel model;TombPose pose;
    if(id<0 || !tomb_visual_model(visual,(unsigned)id,&model) || !model.mesh_count || model.mesh_count>64 ||
       !tomb_visual_key(visual,model.animation,0,&pose) || pose.count!=model.mesh_count)return 0;
    float cx=(pose.bounds[0]+pose.bounds[1])*.5f,cz=(pose.bounds[4]+pose.bounds[5])*.5f;
    float bottom=pose.bounds[3],support=(float)o->actor.y;
    int held=-1;
    if(play.shooter.mode==TOMB_MODE_VR && vr.ready)for(int h=0;h<2;h++){
        int i=vr.hands[h].pickup;
        if(i>=0 && (size_t)i<objects.count && o==objects.items+i && vr.input.hand[h].valid)held=h;
    }
    TombObject resting;
    if(held>=0){resting=*o;resting.actor=vr.hands[held].pickup_start;o=&resting;support=(float)o->actor.y;}
    /* A nearby slope may rise through the footprint. Use its highest corner,
       but never move floating/held pickups down to a remote floor. */
    TombSectorRef ref;TombHeights floor;
    if(tomb_find_sector(level,o->actor.x,o->actor.y,o->actor.z,o->actor.room,&ref) &&
       tomb_static_heights(level,ref,o->actor.x,o->actor.z,0,&floor) && abs(floor.floor-o->actor.y)<32){
        for(int x=0;x<2;x++)for(int z=0;z<2;z++){
            int32_t local[3]={(int32_t)(pose.bounds[x]-cx),0,(int32_t)(pose.bounds[4+z]-cz)},point[3];
            tomb_rotate_vector(visual_yaw,0,0,local,0,sine_table,point);
            int px=o->actor.x+point[0],pz=o->actor.z+point[2];
            if(tomb_find_sector(level,px,o->actor.y,pz,o->actor.room,&ref) &&
               tomb_static_heights(level,ref,px,pz,0,&floor) && abs(floor.floor-o->actor.y)<256 && floor.floor<support)support=(float)floor.floor;
        }
    }
    glPushMatrix();
    if(held>=0){
        double motion[16];tomb_vr_pickup_motion(&vr,held,motion);motion[13]+=vr.view_offset;
        glMultMatrixd(motion);
    }
    glTranslatef((float)o->actor.x,support-2,(float)o->actor.z);glRotatef(visual_yaw*(360.f/65536.f),0,1,0);
    TombPose light_pose=pose;for(int i=0;i<6;i++)light_pose.bounds[i]=(int16_t)(pose.bounds[i]-(i<2?cx:i<4?bottom:cz));
    TombActor light_actor=o->actor;light_actor.y=(int32_t)support-2;light_actor.yaw=visual_yaw;
    /* Sprite intensity is not a model shade. Room lighting initializes all
       lighting fields, avoiding inherited direction from the previous draw. */
    actor_lighting(&light_actor,&light_pose,-1,0,0);
    glTranslatef(pose.root[0]-cx,pose.root[1]-bottom,pose.root[2]-cz);
    rotate_pose(&pose,&pose,0,0);mesh(visual->meshes+model.mesh_start);
    GLfloat stack[64][16];int depth=0;
    for(unsigned j=1;j<model.mesh_count;j++){
        const unsigned char *bone=visual->trees+4*model.tree_word+(j-1)*16;int flags=s32(bone);
        if(flags&1){if(!depth){glPopMatrix();return 0;}glLoadMatrixf(stack[--depth]);}
        if(flags&2){if(depth>=64){glPopMatrix();return 0;}glGetFloatv(GL_MODELVIEW_MATRIX,stack[depth++]);}
        glTranslatef((float)s32(bone+4),(float)s32(bone+8),(float)s32(bone+12));rotate_pose(&pose,&pose,(int)j,0);
        mesh(visual->meshes+model.mesh_start+j);
    }
    glPopMatrix();return 1;
}
static void draw_hazard_effect(const TombHazardEffect *e,size_t track,int intensity) {
    water_object=e->room>=0 && (size_t)e->room<level->room_count && (level->rooms[e->room].flags&1);
    if(e->id==172 || e->id==173){
        TombModel m;if(!tomb_visual_model(visual,e->id,&m))return;
        float position[16]={0};position[12]=(float)e->x;position[13]=(float)e->y;position[14]=(float)e->z;
        if(track<render_count)tomb_render_sample(render_tracks+track,render_tick,0,e->id,camera_alpha,position);
        glPushMatrix();glTranslatef(position[12],position[13],position[14]);glRotatef(e->yaw*(360.f/65536.f),0,1,0);glRotatef(e->frame*(360.f/65536.f),1,0,0);
        TombLighting old=model_light;tomb_light_static((int16_t)(e->id==172?3584:4096),lighting_depth(),&model_light);mesh(visual->meshes+m.mesh_start);model_light=old;glPopMatrix();return;
    }
    if(e->id==166){TombModel m;if(!tomb_visual_model(visual,166,&m))return;
        glPushMatrix();glTranslatef((float)e->x,(float)e->y,(float)e->z);glRotatef(e->yaw*(360.f/65536.f),0,1,0);glRotatef(e->speed*(360.f/65536.f),0,0,1);
        TombLighting old=model_light;tomb_light_static(4096,lighting_depth(),&model_light);mesh(visual->meshes+m.mesh_start);model_light=old;glPopMatrix();return;
    }
    int sprite=tomb_hazard_sprite(visual,e->id,e->frame,NULL);if(sprite<0)return;
    float position[16]={0};position[12]=(float)e->x;position[13]=(float)e->y;position[14]=(float)e->z;
    if(track<render_count)tomb_render_sample(render_tracks+track,render_tick,0,e->id,camera_alpha,position);
    draw_billboard(sprite,position,intensity,tomb_pickup_object(e->id)?e->room:-1);
}

static void draw_world_pickup(size_t i,const TombPlaytest *viewer){
    TombObject *pickup=objects.items+i,ammo;
    if(objects.pickup_claims && pickup->object>=85 && pickup->object<=87 && viewer->inventory.counts[pickup->object-84]){
        ammo=*pickup;ammo.object+=4;pickup=&ammo;
    }
    if((viewer->gameplay_options&TOMB_3D_PICKUPS) && draw_pickup_model(pickup,i<level->item_count?level->items[i].yaw:0))return;
    TombHazardEffect e={0};e.id=pickup->object;e.x=pickup->actor.x;e.y=pickup->actor.y;e.z=pickup->actor.z;e.room=pickup->actor.room;
    draw_hazard_effect(&e,SIZE_MAX,i<level->item_count?level->items[i].intensity:4096);
}
