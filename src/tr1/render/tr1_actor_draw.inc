static void mesh(const TombMeshView *m){draw_mesh(m,1);}
static void rotate_pose(const TombPose *a,const TombPose *b,int joint,float t) {
    GLfloat rotation[16];
    tomb_preview_rotation(a->rotation[joint],b->rotation[joint],t,rotation);
    glMultMatrixf(rotation);
}
static int pistol_pose(int weapon,int frame,TombPose *p) {
    int an=weapon==4?(frame<13?164:frame<47?165:frame<80?166:frame<114?167:168):(frame<5?160:frame<13?161:frame<24?162:163);
    return tomb_visual_key(visual,(size_t)an,(size_t)(frame-level->animations[an].first_frame),p);
}
/* CUT1/2/4 Lara uses the ordinary 15-part skeleton. Original mesh swaps
   remain authoritative for whether each hand/holster contains a weapon. */
static const TombMeshView *cinematic_weapon_mesh(int object,int part,const TombMeshView *original){
    if(!cinematic_equipment || object!=77)return NULL;
    TombModel base,guns,shot;
    if(!tomb_visual_model(cinematic_equipment,0,&base))return NULL;
    if(part==7 && cinematic_shotgun && tomb_visual_model(cinematic_equipment,2,&shot))return cinematic_equipment->meshes+shot.mesh_start+7;
    if(part!=1 && part!=4 && part!=10 && part!=13)return NULL;
    /* Vanilla cutscene bare thighs have 26 vertices, bare hands have 8.
       Gun-bearing meshes have 34 and 24 respectively, including effect 14. */
    int occupied=original->vertex_count==(unsigned)(part==1 || part==4?34:24);
    if(!occupied)return NULL;
    int id=cinematic_sidearm==2?3:cinematic_sidearm==3?4:1;
    if(!tomb_visual_model(cinematic_equipment,id,&guns))return NULL;
    return cinematic_equipment->meshes+guns.mesh_start+part;
}
static void cinematic_mesh(int object,int part,const TombMeshView *original){
    const TombMeshView *replacement=cinematic_weapon_mesh(object,part,original);
    if(!replacement){mesh(original);return;}
    TombVisual *saved=visual;GLuint *saved_tiles=tiles;size_t track=render_track;
    visual=cinematic_equipment;tiles=cinematic_equipment_tiles;render_track=SIZE_MAX;
    mesh(replacement);visual=saved;tiles=saved_tiles;render_track=track;
}
static void gun_flash(void) {
    TombModel flash;if(!tomb_visual_model(visual,166,&flash) || !flash.mesh_count)return;
    glPushMatrix();glTranslatef(0,155,55);glRotatef(-16380*(360.f/65536.f),1,0,0);
    /* Presentation RNG is separate from the original gameplay RNG. */
    int saved_node=render_node,saved_parent=render_parent;render_parent=saved_node-1;render_node=saved_node>11?63:62;
    TombLighting saved=model_light;tomb_light_static(0x1400,lighting_depth(),&model_light);
    glRotatef((float)fmod(elapsed*13871,360),0,0,1);mesh(visual->meshes+flash.mesh_start);model_light=saved;glPopMatrix();render_node=saved_node;render_parent=saved_parent;
}
static GLfloat fps_hand_view[16]; /* Render regression capture, populated only in front-end tests. */
static int fps_overlay_active(void) {
    return !pose_mode && !cinema_mode && play.shooter.mode==TOMB_MODE_FPS &&
        play.lara.health>0 && !(objects.peru && objects.peru->scion_item>=0) &&
        play.lara.actor.current!=50 && play.lara.actor.current!=51 &&
        (render_recording?play.fps.block_view==0:block_view_sample()<=0);
}
static int draw_lara_actor(const TombObject *clone,const TombPlaytest *player) {
    if(!clone && !pose_mode && player->shooter.mode==TOMB_MODE_VR)return 1;
    int mimic_pose=!(clone && objects.enemies->targets && objects.enemies->items[clone-objects.items].flags);
    int fps=player==&play && !clone && fps_overlay_active();
    if(fps && (render_recording || !tomb_fps_ready(player)))return 1;
    int view_weapon=fps && fps_view.weapon?fps_view.weapon:player->weapon_type;
    int view_sidearm=fps?(view_weapon==4?1:view_weapon):player->sidearm_type;
    int view_drawn=fps?3:player->pistols.drawn;
    float focus=fps?(float)fps_view_sample(fps_view.previous_focus,fps_view.focus):0;
    float lower=fps?(float)fps_view_sample(fps_view.previous_lower,fps_view.lower):0;
    int left_frame=player->pistols.left.frame,right_frame=player->pistols.right.frame;
    if(fps && view_weapon!=player->weapon_type)left_frame=right_frame=view_weapon==4?47:4;
    TombModel model; TombPose a,b; uint16_t selected[15];
    if(!tomb_visual_model(visual,0,&model) || !tomb_visual_lara_meshes(visual,!caves,selected)) return 0;
    const TombActor *actor=clone?&clone->actor:pose_mode?&start.actor:&player->lara.actor;
    TombActor view_actor;
    if(fps){
        view_actor=*actor;view_actor.animation=11;view_actor.frame=level->animations[11].first_frame;actor=&view_actor;
        render_track=SIZE_MAX;glClear(GL_DEPTH_BUFFER_BIT);
    }else if(!pose_mode)render_select(clone?render_object_key(clone):player==&partner?render_count-1:0,actor,0);
    int selected_animation=pose_mode?animation:actor->animation;
    const TombAnim *anim=level->animations+selected_animation;
    int rate=visual->animations[32*selected_animation+4];
    double frame=pose_mode?fmod(elapsed*30,anim->last_frame-anim->first_frame+1):actor->frame-anim->first_frame;
    int key=(int)frame/rate;
    float fraction=(float)(frame-key*rate)/rate;
    if(!tomb_visual_key(visual,(size_t)selected_animation,(size_t)key,&a)) return 0;
    if(!tomb_visual_key(visual,(size_t)selected_animation,(size_t)key+1,&b)) b=a;
    if(mimic_pose && !fps && !pose_mode && player->door_hit_ticks && player->door_hit_direction>=0 && player->door_hit_direction<4) {
        static const unsigned hits[4]={125,127,126,128};
        if(!tomb_visual_key(visual,hits[player->door_hit_direction],(size_t)player->door_hit_ticks,&a))return 0;
        b=a;fraction=0;
    }
    if(a.count!=15 || b.count!=15) return 0;
    TombPose left,right;int armed=mimic_pose && !pose_mode && caves && player->pistols.status>=2 && player->pistols.status<=4;
    if(armed && (!pistol_pose(view_weapon,left_frame,&left) || !pistol_pose(view_weapon,right_frame,&right)))return 0;
    if(caves && !pose_mode) {
        TombModel guns,face;if(!tomb_visual_model(visual,view_sidearm==2?3:view_sidearm==3?4:1,&guns))guns=model;
        if(!player->inventory.counts[view_sidearm==2?2:view_sidearm==3?3:0])guns=model;
        int pistol_drawn=view_weapon==4?0:view_drawn;
        selected[1]=(uint16_t)((pistol_drawn&1?model.mesh_start:guns.mesh_start)+1);
        selected[4]=(uint16_t)((pistol_drawn&2?model.mesh_start:guns.mesh_start)+4);
        if(pistol_drawn&1)selected[13]=(uint16_t)(guns.mesh_start+13);
        if(pistol_drawn&2)selected[10]=(uint16_t)(guns.mesh_start+10);
        TombModel shotgun;
        if(player->inventory.counts[1] && tomb_visual_model(visual,2,&shotgun)) {
            if(view_weapon==4 && view_drawn){selected[10]=(uint16_t)(shotgun.mesh_start+10);selected[13]=(uint16_t)(shotgun.mesh_start+13);}
            else selected[7]=(uint16_t)(shotgun.mesh_start+7);
        }
        if(player->pistols.status==4 && ((player->shooter.mode?player->shooter.input:player->last_input)&64) && tomb_visual_model(visual,4,&face))selected[14]=(uint16_t)(face.mesh_start+14);
    }
    if(!pose_mode && actor->current==46 && actor->animation!=139){
        TombModel extra;if(!tomb_visual_model(visual,5,&extra) || extra.mesh_count!=15)return 0;
        for(int i=0;i<15;i++)selected[i]=(uint16_t)(extra.mesh_start+i);
    }
    uint32_t gold_mask=0;
    if(!pose_mode && !clone && actor->current==51){
        TombModel gold;if(!tomb_visual_model(visual,5,&gold))return 0;
        gold_mask=tomb_midas_gold(actor->frame-level->animations[actor->animation].first_frame-1);
        for(int j=0;j<15;j++)if(gold_mask&(1u<<j))selected[j]=(uint16_t)(gold.mesh_start+j);
    }
    /* DOS DrawDoppelganger (293d4) substitutes all fifteen meshes, then calls
       DrawLara with the clone actor and the live Lara head/torso/arm state. */
    if(clone){
        TombModel skin;if(!tomb_visual_model(visual,6,&skin) || skin.mesh_count!=15)return 0;
        for(int j=0;j<15;j++)selected[j]=(uint16_t)(skin.mesh_start+j);
        model=skin;
    }
    /* Explicit CPU copy of GL matrices avoids depending on driver stack depth. */
    GLfloat stack[15][16]; int depth=0,parents[15],parent=0;
    glPushMatrix();
    if(fps){
        /* A view model has no world translation or camera interpolation phase. */
        glLoadIdentity();glScalef(1,-1,-1);
        /* Keep forearm cutoffs below the viewport. Focus shifts toward centre,
           retaining an offset so the sight picture stays unobstructed. */
        glTranslatef(0,lower*650.f,0);
        glTranslatef(view_weapon==4?40.f-35.f*focus:-35.f*focus,
            view_weapon==4?960.f-40.f*(left_frame<=50?1.f:left_frame<57?(57.f-left_frame)/7.f:left_frame>74?(left_frame-74.f)/5.f:0.f):735.f,view_weapon==4?200.f:0.f);
        if(view_weapon==4){
            /* Enlarge around the barrel area, rather than moving it toward the near plane. */
            glTranslatef(0,-180,220);glScalef(1.55f,1.55f,1.55f);glTranslatef(0,180,-220);
        }
    }else {
        glTranslatef((float)actor->x,(float)actor->y,(float)actor->z);
        glRotatef((clone || pose_mode?actor->yaw:tomb_shooter_render_yaw(player))*(360.f/65536.f),0,1,0);
        if(!pose_mode){
            const TombCreature *c=clone?objects.enemies->items+(clone-objects.items):NULL;
            glRotatef((c?c->pitch:player->lara.pitch)*(360.f/65536.f),1,0,0);glRotatef((c?c->roll:player->movement.lean)*(360.f/65536.f),0,0,1);
        }
    }
    int intensity=level->items[start.item_index].intensity;
    actor_lighting(actor,&a,intensity,pose_mode?0:player->lara.pitch,pose_mode?0:player->movement.lean);
    GLfloat base[16];glGetFloatv(GL_MODELVIEW_MATRIX,base);
    glTranslatef(a.root[0]+fraction*(b.root[0]-a.root[0]),a.root[1]+fraction*(b.root[1]-a.root[1]),a.root[2]+fraction*(b.root[2]-a.root[2]));
    int laura=coop_mode && player==coop.players[1] && !clone;
    laura_mesh=laura?0:-1;
    rotate_pose(&a,&b,0,fraction); if(!fps)draw_mesh_effect(visual->meshes+selected[0],1,(gold_mask&1)?REFLECT_GOLD:0);
    for(int i=1;i<15;i++) {
        const unsigned char *bone=visual->trees+4*model.tree_word+(i-1)*16;
        int flags=s32(bone);
        if(flags&1) { if(!depth) { glPopMatrix(); return 0; } parent=parents[depth-1]; glLoadMatrixf(stack[--depth]); }
        if(flags&2) { if(depth>=15) { glPopMatrix(); return 0; } parents[depth]=parent; glGetFloatv(GL_MODELVIEW_MATRIX,stack[depth++]); }
        glTranslatef((float)s32(bone+4),(float)s32(bone+8),(float)s32(bone+12));
        if(fps && i==11 && view_weapon!=4)glTranslatef(0,focus*650.f,0);
        if(armed && i>=8 && i<=13) {
            const TombGunArm *arm=i<11?&player->pistols.right:&player->pistols.left;
            const TombPose *pose=i<11?&right:&left;
            if(view_weapon!=4 && (i==8 || i==11)) {
                GLfloat matrix[16];glGetFloatv(GL_MODELVIEW_MATRIX,matrix);
                for(int col=0;col<3;col++)for(int row=0;row<3;row++)matrix[4*col+row]=base[4*col+row];
                glLoadMatrixf(matrix);glRotatef((fps?0:arm->yaw)*(360.f/65536.f),0,1,0);glRotatef((fps?0:arm->pitch)*(360.f/65536.f),1,0,0);glRotatef(arm->roll*(360.f/65536.f),0,0,1);
            }
            rotate_pose(pose,pose,i,0);
        } else rotate_pose(&a,&b,i,fraction);
        if(mimic_pose && !fps && !pose_mode && (i==7 || i==14)) {
            glRotatef((i==7?player->lara.torso_yaw:player->lara.head_yaw)*(360.f/65536.f),0,1,0);
            glRotatef((i==7?player->lara.torso_pitch:player->lara.head_pitch)*(360.f/65536.f),1,0,0);
        }
        if(fps && front_test && i==10)glGetFloatv(GL_MODELVIEW_MATRIX,fps_hand_view);
        render_parent=parent;laura_mesh=laura?i:-1;
        if(!fps ||
           (i>=9 && i<=10) || ((focus<1 || view_weapon==4) && i>=12 && i<=13))
            draw_mesh_effect(visual->meshes+selected[i],1,(gold_mask&(1u<<i))?REFLECT_GOLD:0);
        laura_mesh=-1;parent=i;
        if(armed && (!fps || (view_weapon==player->weapon_type && lower==0)) && view_weapon!=4 && ((i==10 && player->pistols.right.flash) || (i==13 && player->pistols.left.flash && (!fps || player->shooter.dual))))gun_flash();
    }
    laura_mesh=-1;glPopMatrix();render_track=SIZE_MAX; return 1;
}
static int lara(void){
    int ok=draw_lara_actor(NULL,&play);
    if(ok && coop_connected && (render_recording || render_visible(render_count-1,partner.lara.actor.room)))
        ok=draw_lara_actor(NULL,&partner);
    return ok;
}
