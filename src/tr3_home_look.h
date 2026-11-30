/* Original head-joint camera anchor (443360/443ca0), using 14-bit matrices. */
typedef struct {int r[3][3];int64_t t[3];} HomeJoint;
static void joint_rotate(HomeJoint *m,int axis,int angle){
    int s=sine(angle),c=sine(angle+16384),a=(axis+1)%3,b=(axis+2)%3;
    for(int i=0;i<3;i++){int u=m->r[i][a],v=m->r[i][b];m->r[i][a]=(int)(((int64_t)u*c+(int64_t)v*s)>>14);m->r[i][b]=(int)(((int64_t)v*c-(int64_t)u*s)>>14);}
}
static void joint_translate(HomeJoint *m,int x,int y,int z){for(int i=0;i<3;i++)m->t[i]+=(int64_t)m->r[i][0]*x+(int64_t)m->r[i][1]*y+(int64_t)m->r[i][2]*z;}
static void joint_frame(HomeJoint *m,const uint8_t **p){
    unsigned a=tr3_u16(*p),x=0,y=0,z=0;*p+=2;
    if(a>>14==1)x=(a&1023)<<6;else if(a>>14==2)y=(a&1023)<<6;else if(a>>14==3)z=(a&1023)<<6;
    else{unsigned b=tr3_u16(*p);*p+=2;x=((a>>4)&1023)<<6;y=(((a&15)<<6)|(b>>10))<<6;z=(b&1023)<<6;}
    joint_rotate(m,1,y);joint_rotate(m,0,x);joint_rotate(m,2,z);
}
static HomeJoint head_joint_frame(const Tr3Home *h,const uint8_t *f,int pitch,int yaw){
    HomeJoint m={{{16384,0,0},{0,16384,0},{0,0,16384}},{0,0,0}},stack[16];unsigned sp=0;
    joint_rotate(&m,1,h->yaw);joint_rotate(&m,0,h->pitch);joint_rotate(&m,2,h->roll);
    joint_translate(&m,tr3_i16(f+12),tr3_i16(f+14),tr3_i16(f+16));f+=18;
    const uint8_t *model=tr3_model(h->level,0);
    for(unsigned i=0;i<15;i++){
        if(i){const uint8_t *b=h->level->trees.data+4*(tr3_u32(model+8)+(i-1)*4);unsigned flags=tr3_u32(b);
            if((flags&1) && sp)m=stack[--sp];if((flags&2) && sp<16)stack[sp++]=m;
            joint_translate(&m,tr3_i32(b+4),tr3_i32(b+8),tr3_i32(b+12));}
        joint_frame(&m,&f);
        if(i==14){joint_rotate(&m,1,yaw);joint_rotate(&m,0,pitch);}
    }
    return m;
}
/* Draw-skeleton order. Hair uses GetBestFrame; lighting uses interpolated torso. */
static HomeJoint visual_joint_frame(const Tr3Home *h,const uint8_t *f,int joint){
    HomeJoint m={{{16384,0,0},{0,16384,0},{0,0,16384}},{0,0,0}},stack[16];unsigned sp=0;
    joint_rotate(&m,1,h->yaw);joint_rotate(&m,0,h->pitch);joint_rotate(&m,2,h->roll);
    joint_translate(&m,tr3_i16(f+12),tr3_i16(f+14),tr3_i16(f+16));f+=18;
    const uint8_t *model=tr3_model(h->level,0);
    for(int i=0;i<=joint && i<15;i++){
        if(i){const uint8_t *b=h->level->trees.data+4*(tr3_u32(model+8)+(i-1)*4);unsigned flags=tr3_u32(b);
            if((flags&1) && sp)m=stack[--sp];if((flags&2) && sp<16)stack[sp++]=m;
            joint_translate(&m,tr3_i32(b+4),tr3_i32(b+8),tr3_i32(b+12));}
        int gun[9],flare[4],armed=i>=8 && i<=13?tr3_home_gun_pose(h,i<11?1:0,gun):0;
        int flaring=i>=11 && i<=13 && tr3_home_flare_pose(h,flare) && flare[2];
        if(flaring){gun[0]=flare[0];gun[1]=flare[1];}
        if((armed>=2 && armed<=4) || flaring){
            HomeJoint skipped=m;joint_frame(&skipped,&f);
            const uint8_t *a=h->level->animations.data+32*gun[1];int rate=a[4]?a[4]:1;
            const uint8_t *g=h->level->frames.data+tr3_u32(a)+((gun[0]-tr3_i16(a+16))/rate)*a[5]*2+18;
            for(int k=0;k<i;k++)g+=(tr3_u16(g)&0xc000)?2:4;
            if(!flaring && tr3_home_gun_type(h)!=4 && (i==8 || i==11)){
                HomeJoint rotation={{{16384,0,0},{0,16384,0},{0,0,16384}},{0,0,0}};
                joint_rotate(&rotation,1,h->yaw);joint_rotate(&rotation,0,h->pitch);joint_rotate(&rotation,2,h->roll);
                memcpy(m.r,rotation.r,sizeof m.r);joint_rotate(&m,1,gun[3]);joint_rotate(&m,0,gun[4]);joint_rotate(&m,2,gun[5]);
            }
            joint_frame(&m,&g);
        }else joint_frame(&m,&f);
        if(i==7 || i==14){joint_rotate(&m,1,i==7?h->torso_yaw:h->head_yaw);joint_rotate(&m,0,i==7?h->torso_pitch:h->head_pitch);}
    }
    return m;
}
void tr3_home_visual_joint(const Tr3Home *h,int joint,int nearest,int out[12]){
    Tr3Home pose;if(tr3_home_hit_pose(h,&pose.animation,&pose.frame)){int animation=pose.animation,frame=pose.frame;pose=*h;pose.animation=animation;pose.frame=frame;h=&pose;}
    const uint8_t *a=anim(h),*f=tr3_home_frame(h);int rate=a[4],elapsed=h->frame-tr3_u16(a+16),fraction=rate?elapsed%rate:0;
    int remaining=tr3_u16(a+18)-elapsed+fraction;if(remaining<rate)rate=remaining;
    if(nearest && fraction>rate/2){f+=2*a[5];fraction=0;}
    HomeJoint m=visual_joint_frame(h,f,joint);
    if(!nearest && fraction && rate>0){HomeJoint n=visual_joint_frame(h,f+a[5]*2,joint);for(int i=0;i<3;i++){m.t[i]+=(n.t[i]-m.t[i])*fraction/rate;for(int j=0;j<3;j++)m.r[i][j]+=(n.r[i][j]-m.r[i][j])*fraction/rate;}}
    int world[]={h->x,h->y,h->z};for(int i=0;i<3;i++){for(int j=0;j<3;j++)out[i*4+j]=m.r[i][j];out[i*4+3]=(int)m.t[i]+world[i]*16384;}
}
static HomeCameraPoint head_point(const Tr3Home *h,int x,int y,int z,int pitch,int yaw){
    const uint8_t *f=tr3_home_frame(h),*a=anim(h);HomeJoint m=head_joint_frame(h,f,pitch,yaw);
    int rate=a[4],elapsed=h->frame-tr3_u16(a+16),fraction=rate?elapsed%rate:0;
    joint_translate(&m,x,y,z);
    if(fraction){HomeJoint n=head_joint_frame(h,f+a[5]*2,pitch,yaw);joint_translate(&n,x,y,z);int remaining=tr3_u16(a+18)-elapsed+fraction;if(remaining<rate)rate=remaining;
        if(rate>0){for(int i=0;i<3;i++)m.t[i]+=(n.t[i]-m.t[i])*fraction/rate;}}
    return (HomeCameraPoint){h->x+(int)(m.t[0]>>14),h->y+(int)(m.t[1]>>14),h->z+(int)(m.t[2]>>14),h->room};
}
/* LookCamera 418a56: head-local anchors, eight obstruction steps and /4 smoothing. */
static void camera_look(Tr3Home *h){
    int pitch=h->head_pitch*2,yaw=h->head_yaw*2;
    if(pitch>10010)pitch=10010;if(pitch< -13650)pitch=-13650;
    if(yaw>14560)yaw=14560;if(yaw< -14560)yaw=-14560;
    int key[]={pitch,yaw,h->x,h->y,h->z,h->state,h->goal};
    if(!h->look_cached || memcmp(key,h->look_key,sizeof key)){
        HomeCameraPoint origin=head_point(h,0,16,64,pitch,yaw);
        if(!camera_clear(camera_sector(h,origin),origin.y))origin=head_point(h,0,16,0,pitch,yaw);
        if(!camera_clear(camera_sector(h,origin),origin.y))origin=head_point(h,0,16,-64,pitch,yaw);
        HomeCameraPoint desired=head_point(h,0,0,-1024,pitch,yaw),target=head_point(h,0,0,2048,pitch,yaw);
        int dx=(desired.x-origin.x)>>3,dy=(desired.y-origin.y)>>3,dz=(desired.z-origin.z)>>3;
        HomeCameraPoint eye=origin;int previous=eye.room,step;
        for(step=0;step<8;step++){
            previous=eye.room;Sector s=camera_sector(h,eye);if(s.room>=0)eye.room=s.room;
            if(!camera_clear(s,eye.y))break;
            eye.x+=dx;eye.y+=dy;eye.z+=dz;
        }
        if(step){eye.x-=dx;eye.y-=dy;eye.z-=dz;}eye.room=previous;
        h->look_eye[0]=eye.x;h->look_eye[1]=eye.y;h->look_eye[2]=eye.z;h->look_room=eye.room;
        h->look_target[0]=target.x;h->look_target[1]=target.y;h->look_target[2]=target.z;
        memcpy(h->look_key,key,sizeof key);h->look_cached=1;
    }
    HomeCameraPoint ideal={h->look_eye[0],h->look_eye[1],h->look_eye[2],h->look_room};
    camera_vertical(h,&ideal);
    /* CameraCollisionBounds uses 224 for Look, 384 for chase. */
    for(int side=0;side<4;side++){
        int axis=side&1,sign=side<2?-1:1;HomeCameraPoint edge=ideal;
        if(axis)edge.z+=sign*224;else edge.x+=sign*224;
        if(!camera_clear(camera_sector(h,edge),ideal.y)){int *v=axis?&ideal.z:&ideal.x;*v=sign<0?(*v&~1023)+224:(*v|1023)-224;}
    }
    int position[]={ideal.x,ideal.y,ideal.z};
    for(int i=0;i<3;i++){h->eye[i]+=(position[i]-h->eye[i])>>2;h->target[i]+=(h->look_target[i]-h->target[i])>>2;}
    HomeCameraPoint eye={h->eye[0],h->eye[1],h->eye[2],h->camera_room};
    Sector s=camera_sector(h,eye);if(s.room>=0)eye.room=s.room;camera_vertical(h,&eye);
    if(!camera_clear(camera_sector(h,eye),eye.y))eye=ideal;
    h->eye[0]=eye.x;h->eye[1]=eye.y;h->eye[2]=eye.z;h->camera_room=eye.room;
}
