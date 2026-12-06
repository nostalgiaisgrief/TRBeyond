/* Original PC chase-camera geometry: 417ca3, 41a641, 41a0be, 41743c.
   Kept private to TR3: the DOS camera has different obstruction rules. */
#include "tr3_camera_bounce.h"
typedef struct {int x,y,z,room;} HomeCameraPoint;
/* Control functions set these before animation/collision changes Lara's state. */
static void camera_control(Tr3Home *h){
    int *p=h->camera_control;p[0]=0;p[1]=-1820;p[2]=1536;p[3]=10;p[4]=0;
    if(h->water==2 || h->water==4)p[1]=-4004;
    switch(h->state){
    case 11:p[0]=15470;break;
    case 24:p[1]=-8190;p[4]=2;break;
    case 25:p[0]=24570;break;
    case 10:case 30:case 31:p[1]=-10920;break;
    case 36:case 37:p[0]=6370;p[1]=-4550;p[4]=1;break;
    case 38:p[0]=13650;break;
    case 39:p[0]=-23660;p[1]=-2730;p[2]=1024;break;
    case 67:p[0]=23660;p[1]=-2730;p[2]=1024;break;
    case 40:case 41:p[0]=14560;p[1]=-4550;p[2]=1024;p[3]=6;break;
    case 42:case 43:p[0]=-14560;p[1]=-4550;p[2]=1024;break;
    case 46:p[0]=30940;p[1]=-4550;p[4]=1;break;
    case 55:p[4]=1;break;
    case 56:p[1]=-3640;break;
    case 57:p[1]=5460;break;
    case 58:p[0]=-5460;p[1]=-2730;break;
    case 59:p[0]=-8190;p[4]=1;break;
    case 60:p[0]=5460;p[1]=-2730;break;
    case 61:p[1]=-8190;break;
    case 65:if(h->health>0)p[1]=-4004;break;
    case 70:p[0]=12740;break;
    case 80:case 81:case 84:case 85:case 86:if(h->health>0)p[1]=-4186;break;
    case 75:p[1]=-10920;break;
    case 76:case 77:case 78:case 82:case 83:if(h->health>0)p[1]=1820;break;
    default:break;
    }
    if(h->level->home_world){
        int extra=((HomeWorld *)h->level->home_world)->shiva_lara_extra;
        if(extra==1){p[0]=30940;p[1]=-4550;p[4]=1;}
        else if(extra==2){p[0]=14560;p[1]=-4550;p[4]=0;}
    }
    h->camera_control_valid=1;
}
static Sector camera_sector(const Tr3Home *h,HomeCameraPoint p){
    Tr3Home query=*h;query.room=p.room;
    return actor_sector(&query,p.x,p.y,p.z);
}
static int camera_space(Sector s){return s.room>=0 && s.floor!=-32512 && s.ceiling!=-32512 && s.ceiling<s.floor;}
static int camera_clear(Sector s,int y){return camera_space(s) && y>=s.ceiling && y<=s.floor;}
static int camera_ray(const Tr3Home *h,HomeCameraPoint from,HomeCameraPoint *to,int push){
    int dx=(to->x-from.x)>>3,dy=(to->y-from.y)>>3,dz=(to->z-from.z)>>3;
    HomeCameraPoint p=from;int clear=0,blocked=0,previous=p.room,step;
    for(step=0;step<8;step++){
        previous=p.room;Sector s=camera_sector(h,p);
        if(s.room>=0)p.room=s.room;
        if(s.room>=0 && (h->level->rooms[s.room].flags&128)){blocked=1;break;}
        if(!camera_space(s)){
            if(clear){blocked=1;break;}
        }else{
            if(p.y>s.floor){if(p.y-s.floor>=push){blocked=1;break;}p.y=s.floor;}
            if(p.y<s.ceiling){if(s.ceiling-p.y>=push){blocked=1;break;}p.y=s.ceiling;}
            clear=1;
        }
        p.x+=dx;p.y+=dy;p.z+=dz;
    }
    if(step){p.x-=dx;p.y-=dy;p.z-=dz;}
    p.room=previous;Sector s=camera_sector(h,p);if(s.room>=0)p.room=s.room;
    *to=p;return !blocked;
}
static void camera_vertical(const Tr3Home *h,HomeCameraPoint *p){
    Sector s=camera_sector(h,*p);
    if(!camera_space(s))return;
    if(p->y-255<s.ceiling && p->y+255>s.floor)p->y=(s.floor+s.ceiling)>>1;
    else if(p->y+255>s.floor)p->y=s.floor-255;
    else if(p->y-255<s.ceiling)p->y=s.ceiling+255;
}
static void camera_bounds(const Tr3Home *h,HomeCameraPoint *p){
    HomeCameraPoint original=*p;
    camera_vertical(h,p);
    for(int side=0;side<4;side++){
        int axis=side&1,sign=side<2?-1:1;
        HomeCameraPoint edge=*p;if(axis)edge.z+=sign*384;else edge.x+=sign*384;
        if(!camera_clear(camera_sector(h,edge),p->y)){
            int *coord=axis?&p->z:&p->x;
            *coord=sign<0?(*coord&~1023)+384:(*coord|1023)-384;
        }
    }
    Sector s=camera_sector(h,*p);
    if(!camera_clear(s,p->y)){*p=original;return;}
    if(s.room>=0)p->room=s.room;
}
static void camera_chase(Tr3Home *h,int reset){
    HomeWorld *w=h->level->home_world;
    int combat=w && w->enabled && (w->pistols.status==2 || w->pistols.status==4);
    int angle0=h->yaw+h->camera_control[0];
    HomeCameraPoint target={h->target[0],h->target[1],h->target[2],h->room};
    int elevation=(int16_t)(h->pitch+h->camera_control[1]);
    int radius=h->camera_control[2];
    if(combat){
        const Tr3Pistols *g=&w->pistols;
        angle0=h->yaw+(g->target>=0?g->yaw:h->head_yaw+h->torso_yaw);
        elevation=(int16_t)(h->pitch+(g->target>=0?g->pitch:h->head_pitch+h->torso_pitch-2730));
        target.x=h->x;target.z=h->z;
        HomeCameraPoint water=target;water.y+=256;Sector ws=camera_sector(h,water);
        if(ws.room>=0 && (h->level->rooms[ws.room].flags&128))target.y=h->level->rooms[ws.room].top-256;
    }else{if(elevation>15470)elevation=15470;if(elevation< -15470)elevation=-15470;}
    int distance=(radius*sine(elevation+16384))>>14;
    Sector s=camera_sector(h,target);if(s.room>=0)target.room=s.room;
    if(camera_space(s)){
        int margin=combat?64:16;
        if(s.ceiling+margin>s.floor-margin){target.y=(s.ceiling+s.floor)>>1;elevation=0;}
        else if(target.y>s.floor-margin){target.y=s.floor-margin;elevation=0;}
        else if(target.y<s.ceiling+margin){target.y=s.ceiling+margin;elevation=0;}
    }
    h->target[0]=target.x;h->target[1]=target.y;h->target[2]=target.z;
    HomeCameraPoint candidates[5],eye={h->eye[0],h->eye[1],h->eye[2],h->camera_room};
    if(reset)eye=(HomeCameraPoint){h->x,h->y-1024,h->z-100,h->room};
    int best=0;int64_t closest=INT32_MAX;
    for(int i=0;i<5;i++){
        int angle=i?(i-1)*16384:angle0;
        candidates[i]=(HomeCameraPoint){target.x-((distance*sine(angle))>>14),
            target.y+((radius*sine(elevation))>>14),target.z-((distance*sine(angle+16384))>>14),target.room};
        int clear=camera_ray(h,target,&candidates[i],200);
        if(clear){
            if(!i){best=0;break;}
            HomeCameraPoint check=eye;
            if(!camera_ray(h,candidates[i],&check,0))continue;
            int64_t dx=eye.x-candidates[i].x,dz=eye.z-candidates[i].z;
            if(dx*dx+dz*dz<closest){closest=dx*dx+dz*dz;best=i;}
        }else if(!i){
            int64_t dx=target.x-candidates[0].x,dz=target.z-candidates[0].z;
            if(dx*dx+dz*dz>0x90000)break;
        }
    }
    HomeCameraPoint ideal=candidates[best];camera_bounds(h,&ideal);
    int key[]={h->x,h->y,h->z,h->yaw,h->state,h->goal};
    int pose[]={combat,h->head_yaw,h->head_pitch,h->torso_yaw,h->torso_pitch};
    int pose_changed=memcmp(pose,h->camera_pose,sizeof pose);
    if(reset || pose_changed || memcmp(key,h->camera_key,sizeof key) || h->pitch!=h->camera_pitch || h->roll!=h->camera_roll){
        h->ideal[0]=ideal.x;h->ideal[1]=ideal.y;h->ideal[2]=ideal.z;h->ideal_room=ideal.room;
        memcpy(h->camera_key,key,sizeof key);h->camera_pitch=h->pitch;h->camera_roll=h->roll;
        memcpy(h->camera_pose,pose,sizeof pose);
    }
    ideal=(HomeCameraPoint){h->ideal[0],h->ideal[1],h->ideal[2],h->ideal_room};
    int snap=reset || (w && w->enabled && w->fixed_return);
    for(int i=0;i<3;i++)h->eye[i]=snap?h->ideal[i]:h->eye[i]+(h->ideal[i]-h->eye[i])/(combat?8:h->camera_control[3]);
    if(w && w->enabled && !reset){tr3_camera_bounce(h->eye,h->target,&w->camera_bounce,&w->control_random);target.x=h->target[0];target.y=h->target[1];target.z=h->target[2];}
    eye=(HomeCameraPoint){h->eye[0],h->eye[1],h->eye[2],ideal.room};
    s=camera_sector(h,eye);
    if(!camera_clear(s,eye.y)){
        camera_ray(h,target,&eye,0);
        if(abs(eye.x-ideal.x)<768 && abs(eye.y-ideal.y)<768 && abs(eye.z-ideal.z)<768){
            HomeCameraPoint check=eye;
            if(!camera_ray(h,ideal,&check,0) && ++h->camera_blocked>=8){eye=ideal;h->camera_blocked=0;}
        }
    }
    s=camera_sector(h,eye);
    if(!camera_space(s))eye=ideal; /* 417b3f: recover from an invalid sector. */
    camera_vertical(h,&eye);s=camera_sector(h,eye);
    h->eye[0]=eye.x;h->eye[1]=eye.y;h->eye[2]=eye.z;
    h->camera_room=s.room>=0?s.room:eye.room;
}
