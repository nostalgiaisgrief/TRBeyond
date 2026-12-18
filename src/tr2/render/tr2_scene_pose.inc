static void load_view_origin(double x,double y,double z){
    double matrix[16];tomb_render_view_origin(render_view,x,y,z,matrix);glLoadMatrixd(matrix);
}
static void load_view_pose(const float pose[16]){
    double matrix[16];tomb_render_view_pose(render_view,pose,matrix);glLoadMatrixd(matrix);
}
static Tr2Camera render_camera_previous,render_camera_current;
static int render_camera_key,render_camera_target,render_flip,render_cine_frame;
static int render_shot_change;
static int previous_fov,current_fov,previous_roll,current_roll;
static double view_fov=80,view_roll;
static Tr2Level render_light_level;
static Tr2World render_light_world;
static Tr2Hazards render_light_hazards;
static Tr2DynamicLight render_lights[2][10];
static int render_light_count[2];
static double tps_anchor_track[2][3];
static void render_capture(int advance_hair);
static void update_eye(void);
static size_t render_darts(void){return 1+world.count;}
static size_t render_fragments(void){return render_darts()+TR2_MAX_DARTS;}
static size_t render_effects(void){return render_fragments()+TR2_MAX_FRAGMENTS;}
static size_t render_hair(void){return render_effects()+TR2_MAX_EFFECTS;}
static void render_matrix(TombRenderTrack *track,int node,int parent,int identity){
    float matrix[16];glGetFloatv(GL_MODELVIEW_MATRIX,matrix);
    /* TR2's original keyframe matrix blend can contain scale. Snapshot a
       rigid basis so the shared hierarchical interpolation preserves limbs. */
    double length=0;for(int i=0;i<3;i++)length+=matrix[i]*matrix[i];length=sqrt(length);
    if(length>0)for(int i=0;i<3;i++)matrix[i]/=(float)length;
    double dot=0;for(int i=0;i<3;i++)dot+=matrix[i]*matrix[4+i];
    length=0;for(int i=0;i<3;i++){matrix[4+i]-=(float)(dot*matrix[i]);length+=matrix[4+i]*matrix[4+i];}length=sqrt(length);
    if(length>0)for(int i=0;i<3;i++)matrix[4+i]/=(float)length;
    for(int i=0;i<3;i++)matrix[8+i]=matrix[(i+1)%3]*matrix[4+(i+2)%3]-matrix[(i+2)%3]*matrix[4+(i+1)%3];
    tomb_render_record(track,render_tick,node,parent,identity,matrix);
}
static int render_sample(TombRenderTrack *track,int node,int identity){
    float matrix[16];if(!tomb_render_sample(track,render_tick,node,identity,render_alpha,matrix))return 0;
    load_view_pose(matrix);return 1;
}
static int braid_coordinate(const float *matrix,int axis,int x,int y,int z){
    return (int)lroundf(matrix[12+axis]+matrix[axis]*x+matrix[4+axis]*y+matrix[8+axis]*z);
}
static void braid_update(void){
    const uint8_t *model=tr2_model(level,2);if(!model)return;
    Tr2Sphere body[5];int anchor[3],bones[6][3];
    const TombRenderTrack *pose=&render_entries[0].pose;
    const uint8_t *lara=tr2_model(level,0);
    if(!lara || tr2_u16(lara+4)<15)return;
    /* Keep TR2's five collision spheres, including the shared upper-arm
       mesh, but place them on the same pose as the rendered head. */
    static const int joints[]={0,7,14,8,11},meshes[]={0,7,14,8,8};
    for(int i=0;i<5;i++){
        const TombRenderNode *node=pose->nodes+joints[i];
        if(node->tick!=render_tick)return;
        unsigned mesh_index=tr2_u16(lara+6)+meshes[i];
        const uint8_t *mesh=level->mesh_data.data+tr2_u32(level->mesh_offsets.data+mesh_index*4);
        int x=tr2_i16(mesh),y=tr2_i16(mesh+2),z=tr2_i16(mesh+4);
        body[i]=(Tr2Sphere){braid_coordinate(node->world,0,x,y,z),braid_coordinate(node->world,1,x,y,z),
            braid_coordinate(node->world,2,x,y,z),tr2_i16(mesh+6)};
        if(i>=3)body[i].radius=body[i].radius*3/2;
    }
    for(int j=0;j<3;j++)anchor[j]=braid_coordinate(pose->nodes[14].world,j,0,TR2_HAIR_HEAD_Y,TR2_HAIR_HEAD_Z);
    unsigned tree=tr2_u32(model+8);
    for(int i=0;i<6;i++)for(int j=0;j<3;j++)bones[i][j]=tr2_i32(level->trees.data+(tree+i*4+1+j)*4);
    memcpy(hair_state.point[0],anchor,sizeof anchor);
    if(!hair_state.ready){
        memset(hair_state.velocity,0,sizeof hair_state.velocity);
        for(int i=0;i<6;i++){
            hair_state.pitch[i]=-16384;hair_state.yaw[i]=0;int offset[3];tr2_rotate_offset(0,-16384,bones[i],offset);
            for(int j=0;j<3;j++)hair_state.point[i+1][j]=hair_state.point[i][j]+offset[j];
        }
        hair_state.ready=1;hair_wind=0;return;
    }
    int bounds[6];tr2_best_bounds(level,&actor,bounds);
    int water_height=tr2_water_height(level,actor.x+(bounds[0]+bounds[1])/2,actor.z+(bounds[4]+bounds[5])/2,actor.room,NULL);
    Tr2Height h;Tr2Sector ref;int floor=actor.y;
    if(tr2_query(level,anchor[0],anchor[1],anchor[2],actor.room,&h,&ref)){
        floor=h.floor<anchor[1]?actor.y:h.floor;
        if(level->rooms[ref.room].flags&32){
            hair_random=hair_random*0x41c64e6d+12345;int change=(hair_random>>16)&7;
            if(change){hair_wind+=change-4;if(hair_wind<0)hair_wind=0;else if(hair_wind>=8)hair_wind--;}
        }else hair_wind=0;
    }
    tr2_hair_step(&hair_state,(const int (*)[3])bones,body,actor.control.water_status,water_height,floor,hair_wind);
}
static void braid(void){
    const uint8_t *model=tr2_model(level,2);if(!model || !hair_state.ready)return;
    float segments[TOMB_RENDER_NODES][16],head[16],offset[3]={0};
    uint64_t valid=0;
    if(render_entries){
        valid=tomb_render_sample_all(&render_entries[render_hair()].pose,render_tick,render_alpha,segments);
        const TombRenderTrack *lara=&render_entries[0].pose;
        if((valid&1) && tomb_render_sample(lara,render_tick,14,lara->nodes[14].identity,render_alpha,head)){
            /* Keep the root attached to the head between simulation ticks. */
            for(int j=0;j<3;j++)offset[j]=head[12+j]+head[4+j]*TR2_HAIR_HEAD_Y+head[8+j]*TR2_HAIR_HEAD_Z-segments[0][12+j];
        }
    }
    for(int i=0;i<6;i++){
        glPushMatrix();
        if(valid&(UINT64_C(1)<<i)){
            double matrix[16];tomb_render_view_pose(render_view,segments[i],matrix);
            for(int j=0;j<3;j++)matrix[12+j]+=render_view[j]*offset[0]+render_view[4+j]*offset[1]+render_view[8+j]*offset[2];
            glLoadMatrixd(matrix);
        }else{
            load_view_origin(hair_state.point[i][0],hair_state.point[i][1],hair_state.point[i][2]);
            glRotated(hair_state.yaw[i]*(360.0/65536),0,1,0);glRotated(hair_state.pitch[i]*(360.0/65536),1,0,0);
        }
        draw_mesh(tr2_u16(model+6)+i);glPopMatrix();
    }
}
