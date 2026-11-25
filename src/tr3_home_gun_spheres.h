#ifndef TR3_HOME_GUN_SPHERES_H
#define TR3_HOME_GUN_SPHERES_H
#include "tr3_winston_impact.h"
/* FireWeapon's zero-roll view matrix (401000) and GetSpheres 467f70. */
static HomeJoint gun_view(int yaw,int pitch){
    int sy=sine(yaw),cy=sine(yaw+16384),sp=sine(pitch),cp=sine(pitch+16384);
    HomeJoint m={{{cy,0,-sy},{(sy*sp)>>14,cp,(cy*sp)>>14},{(sy*cp)>>14,-sp,(cy*cp)>>14}},{0,0,0}};return m;
}
static int gun_spheres(const Tr3Level *l,const Tr3HomeItem *p,const int origin[3],int yaw,int pitch,int out[32][4]){
    if(!p)return 0;const uint8_t *model=tr3_model(l,(unsigned)p->object);if(!model)return 0;
    int count=tr3_i16(model+4);if(count>32)return 0;
    HomeJoint m=gun_view(yaw,pitch),stack[32];int depth=0;
    joint_translate(&m,p->x-origin[0],p->y-origin[1],p->z-origin[2]);
    joint_rotate(&m,1,p->yaw);joint_rotate(&m,0,p->pitch);joint_rotate(&m,2,p->roll);
    const uint8_t *f=world_item_frame(l,p);joint_translate(&m,tr3_i16(f+12),tr3_i16(f+14),tr3_i16(f+16));f+=18;
    for(int i=0;i<count;i++){
        if(i){const uint8_t *bone=l->trees.data+4*(tr3_u32(model+8)+(i-1)*4);unsigned flags=tr3_u32(bone);
            if((flags&1) && depth)m=stack[--depth];if((flags&2) && depth<32)stack[depth++]=m;
            joint_translate(&m,tr3_i32(bone+4),tr3_i32(bone+8),tr3_i32(bone+12));}
        joint_frame(&m,&f);
        unsigned mesh=tr3_u16(model+6)+(unsigned)i;const uint8_t *data=l->mesh_data.data+tr3_u32(l->mesh_offsets.data+4*mesh);HomeJoint center=m;
        joint_translate(&center,tr3_i16(data),tr3_i16(data+2),tr3_i16(data+4));for(int k=0;k<3;k++)out[i][k]=(int)(center.t[k]>>14);out[i][3]=tr3_i16(data+6);
    }
    return count;
}
static int gun_fire(Tr3Home *h,int yaw,int pitch){
    HomeWorld *w=h->level->home_world;Tr3Pistols *g=&w->pistols;
    pitch=(int16_t)(pitch+((tr3_nav_random(&w->control_random)-16384)*1456)/65536);
    yaw=(int16_t)(yaw+((tr3_nav_random(&w->control_random)-16384)*1456)/65536);
    Tr3HomeItem *p=g->target>=0 && (unsigned)g->target<w->count?w->items+g->target:NULL;
    int origin[]={h->x,h->y-650,h->z},spheres[32][4],count=gun_spheres(h->level,p,origin,yaw,pitch,spheres),nearest=INT32_MAX,hit=-1;
    for(int i=0;i<count;i++){
        int *s=spheres[i],radius=s[3];if(abs(s[0])>=radius || abs(s[1])>=radius || s[2]<=radius)continue;
        if(s[0]*s[0]+s[1]*s[1]>radius*radius || s[2]-radius>=nearest)continue;
        nearest=s[2]-radius;hit=i;
    }
    if(hit<0){
        HomeJoint view=gun_view(yaw,pitch);int from[]={origin[0],origin[1],origin[2],h->room},to[4];
        for(int k=0;k<3;k++)to[k]=origin[k]+((view.r[2][k]*8192)>>14);to[3]=h->room;
        if(!gun_clip(h,from,to)){
            Tr3Spark sparks[2];int angle=((int16_t)-tr3_angle(to[2]-h->z,to[0]-h->x)>>4)&4095;winston_ricochet(sparks,&w->control_random,to,angle);
            if(w->impact_count+2<=32){memcpy(w->impacts+w->impact_count,sparks,sizeof sparks);w->impact_count+=2;}
            if(h->spark_sink)h->spark_sink(h->sound_user,sparks,2);
            world_sound(h,10,to[3],to[0],to[1],to[2],0);
        }
        return -1;
    }
    p->health=(int16_t)(p->health-1);p->hit=1;
    if(p->object==360 || p->object==361){
        HomeJoint view=gun_view(yaw,pitch);int point[3];for(int k=0;k<3;k++)point[k]=origin[k]+((view.r[2][k]*nearest)>>14);
        Tr3Spark sparks[13];int count;
        if(p->object==361){int angle=((int16_t)-tr3_angle(p->z-h->z,p->x-h->x)>>4)&4095;winston_ricochet(sparks,&w->control_random,point,angle);count=2;}
        else count=winston_blood(sparks,&w->control_random,point,p->yaw);
        if(w->impact_count+count<=32){memcpy(w->impacts+w->impact_count,sparks,(size_t)count*sizeof *sparks);w->impact_count+=count;}
        if(h->spark_sink)h->spark_sink(h->sound_user,sparks,count);
        if(p->object==361)world_sound(h,10,p->room,p->x,p->y,p->z,0);
    }
    return 1;
}
int tr3_home_impact_sparks(const Tr3Home *h,const Tr3Spark **out){HomeWorld *w=h->level->home_world;*out=w?w->impacts:NULL;return w && w->enabled?w->impact_count:0;}
#endif
