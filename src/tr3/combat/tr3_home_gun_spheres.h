#ifndef TR3_HOME_GUN_SPHERES_H
#define TR3_HOME_GUN_SPHERES_H
#include "../ai/actors/tr3_winston_impact.h"
static int bullet_smash(Tr3Home *h,const int from[4],const int to[4]);
/* ShotLaraHit calls generic GetJointAbsPosition, not Lara's armed pose.
   The owned random choice includes joints 15..25 past Lara's mesh count. */
static HomeJoint bullet_lara_frame(const Tr3Home *h,const uint8_t *f,int joint){
 const uint8_t *model=tr3_model(h->level,0);HomeJoint m={{{16384,0,0},{0,16384,0},{0,0,16384}},{0,0,0}},stack[32];int depth=0;
 joint_rotate(&m,1,h->yaw);joint_rotate(&m,0,h->pitch);joint_rotate(&m,2,h->roll);joint_translate(&m,tr3_i16(f+12),tr3_i16(f+14),tr3_i16(f+16));f+=18;joint_frame(&m,&f);
 for(int i=0;i<joint;i++){const uint8_t *b=h->level->trees.data+4*(tr3_u32(model+8)+4*i);unsigned flags=tr3_u32(b);if((flags&1) && depth)m=stack[--depth];if((flags&2) && depth<32)stack[depth++]=m;joint_translate(&m,tr3_i32(b+4),tr3_i32(b+8),tr3_i32(b+12));joint_frame(&m,&f);}
 return m;
}
static void bullet_lara_point(const Tr3Home *h,int joint,int out[3]){
 const uint8_t *a=h->level->animations.data+32*h->animation;int rate=a[4]?a[4]:1,elapsed=h->frame-tr3_i16(a+16),sample=elapsed/rate,fraction=elapsed%rate;
 const uint8_t *f=h->level->frames.data+tr3_u32(a)+sample*a[5]*2;int remaining=tr3_i16(a+18)-sample*rate;if(remaining<rate)rate=remaining;
 HomeJoint m=bullet_lara_frame(h,f,joint);if(fraction && rate>0){HomeJoint n=bullet_lara_frame(h,f+2*a[5],joint);for(int k=0;k<3;k++)m.t[k]+=(n.t[k]-m.t[k])*fraction/rate;}
 out[0]=h->x+(int)(m.t[0]>>14);out[1]=h->y+(int)(m.t[1]>>14);out[2]=h->z+(int)(m.t[2]>>14);
}
static void coastal_joint_pose(const Tr3Level *l,const Tr3HomeItem *p,int joint,HomeJoint *m){
 HomeWorld *w=l->home_world;HomeCreature *c=w?monkey_creature(w,(int)(p-w->items)):NULL;if(!c)return;
 if((p->object==20 && (joint==7 || joint==14)) || (p->object==32 && joint==8))joint_rotate(m,1,c->head);
 if((p->object==22 || p->object==41) && joint==3){joint_rotate(m,1,p->item_flags[0]);joint_rotate(m,0,p->item_flags[1]);}
 if(p->object==23 && joint==4)joint_rotate(m,1,c->head);
 if(p->object==35 && (joint==2 || joint==10))joint_rotate(m,1,joint==2?p->item_flags[0]:c->head);
 if(p->object==36){if(joint==5)joint_rotate(m,1,p->item_flags[0]);if(joint==8){joint_rotate(m,1,p->item_flags[1]);joint_rotate(m,0,p->item_flags[2]);}}
 if(p->object==288 && (joint==21 || joint==22 || joint==24 || joint==26))joint_rotate(m,1,joint<24?c->head:p->item_flags[0]);
 if(p->object==40 || p->object==37 || (p->object==51 || p->object==63)){if(joint==1){joint_rotate(m,1,p->item_flags[0]);joint_rotate(m,0,p->item_flags[1]);}if(joint==8)joint_rotate(m,1,p->item_flags[2]);}
 if(p->object==42){if(joint==9){joint_rotate(m,0,p->item_flags[0]);joint_rotate(m,2,p->item_flags[1]);}if(joint==10)joint_rotate(m,1,p->item_flags[2]);}
 if(p->object==50){if(joint==1){joint_rotate(m,1,p->item_flags[0]);joint_rotate(m,0,p->item_flags[1]);}if(joint==8)joint_rotate(m,1,p->item_flags[2]);}
 if(p->object==46 || p->object==45){if(joint==1){joint_rotate(m,0,p->item_flags[0]);joint_rotate(m,2,p->item_flags[1]);}if(joint==8)joint_rotate(m,1,p->item_flags[2]);}
 if(p->object==64){if(joint==1)joint_rotate(m,1,p->item_flags[1]);if(joint==2)joint_rotate(m,0,p->item_flags[2]);}
 if(((p->object==56 || p->object==39) || p->object==61) || (p->object==53 || (p->object==65 || (p->object==62 || p->object==60)))){if(joint==7){joint_rotate(m,1,p->item_flags[0]);joint_rotate(m,0,p->item_flags[1]);}if(joint==14)joint_rotate(m,1,p->item_flags[2]);}
 if(p->object==57){if(joint==7){joint_rotate(m,1,p->age);joint_rotate(m,0,p->open);}if(joint==14)joint_rotate(m,1,c->head);}
 if(p->object==34 && (joint==2 || joint==3))joint_rotate(m,1,joint==2?c->head:p->item_flags[2]);
 if(p->object==21 && (joint==7 || joint==14)){int k=joint==7?0:2;joint_rotate(m,1,p->item_flags[k]);joint_rotate(m,0,p->item_flags[k+1]);}
}
void tr3_home_coastal_pose(const Tr3Home *h,unsigned index,int out[4]){
 memset(out,0,4*sizeof *out);HomeWorld *w=h->level->home_world;if(!w || index>=w->count)return;Tr3HomeItem *p=w->items+index;HomeCreature *c=monkey_creature(w,(int)index);if(!c)return;
 if(p->object==57){out[0]=p->age;out[1]=p->open;out[2]=c->head;}
 else if(p->object==44 || p->object==45 || p->object==46 || p->object==42 || p->object==50 || (p->object==53 || (p->object==65 || (p->object==62 || p->object==60))) || (p->object==22 || p->object==41) || p->object==36 || p->object==21 || p->object==40 || p->object==37 || (p->object==51 || p->object==63) || ((p->object==56 || p->object==39) || (p->object==61 || p->object==64)))memcpy(out,p->item_flags,4*sizeof *out);else {out[0]=out[2]=c->head;if(p->object==35){out[0]=p->item_flags[0];out[2]=c->head;}if(p->object==34)out[2]=p->item_flags[2];if(p->object==288)out[2]=p->item_flags[0];}
}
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
        joint_frame(&m,&f);coastal_joint_pose(l,p,i,&m);if(p->object==73){HomeWorld *w=l->home_world;HomeCreature *tc=monkey_creature(w,(int)(p-w->items));if(tc && i==7){joint_rotate(&m,1,tc->head);joint_rotate(&m,0,tc->flags);}if(i==14)joint_rotate(&m,1,p->age);}if(p->object==70 && (i==7 || i==26)){int k=i==7?0:2;joint_rotate(&m,1,p->item_flags[k]);joint_rotate(&m,0,p->item_flags[k+1]);}
        if((p->object==71 && i==1) || (p->object==28 && i==22)){HomeWorld *w=l->home_world;HomeCreature *c=w?monkey_creature(w,(int)(p-w->items)):NULL;if(c)joint_rotate(&m,p->object==28?1:2,c->head);}
        unsigned mesh=tr3_u16(model+6)+(unsigned)i;const uint8_t *data=l->mesh_data.data+tr3_u32(l->mesh_offsets.data+4*mesh);HomeJoint center=m;
        joint_translate(&center,tr3_i16(data),tr3_i16(data+2),tr3_i16(data+4));for(int k=0;k<3;k++)out[i][k]=(int)(center.t[k]>>14);out[i][3]=tr3_i16(data+6);
    }
    return count;
}
static HomeJoint creature_frame_point(Tr3Home *h,const Tr3HomeItem *p,const uint8_t *f,int joint,int x,int y,int z){
    HomeWorld *w=h->level->home_world;const uint8_t *model=tr3_model(h->level,(unsigned)p->object);
    HomeJoint m={{{16384,0,0},{0,16384,0},{0,0,16384}},{0,0,0}},stack[32];int depth=0;
    joint_translate(&m,p->x,p->y,p->z);joint_rotate(&m,1,p->yaw);joint_rotate(&m,0,p->pitch);joint_rotate(&m,2,p->roll);
    joint_translate(&m,tr3_i16(f+12),tr3_i16(f+14),tr3_i16(f+16));f+=18;
    HomeCreature *c=monkey_creature(w,(int)(p-w->items));
    for(int i=0;i<=joint;i++){
        if(i){const uint8_t *b=h->level->trees.data+4*(tr3_u32(model+8)+(i-1)*4);unsigned flags=tr3_u32(b);if((flags&1) && depth)m=stack[--depth];if(flags&2)stack[depth++]=m;joint_translate(&m,tr3_i32(b+4),tr3_i32(b+8),tr3_i32(b+12));}
        joint_frame(&m,&f);coastal_joint_pose(h->level,p,i,&m);if(p->object==73){HomeCreature *tc=monkey_creature(w,(int)(p-w->items));if(tc && i==7){joint_rotate(&m,1,tc->head);joint_rotate(&m,0,tc->flags);}if(i==14)joint_rotate(&m,1,p->age);}if(p->object==70 && (i==7 || i==26)){int k=i==7?0:2;joint_rotate(&m,1,p->item_flags[k]);joint_rotate(&m,0,p->item_flags[k+1]);}if(c && ((p->object==71 && i==1) || (p->object==28 && i==22)))joint_rotate(&m,p->object==28?1:2,c->head);
    }
    joint_translate(&m,x,y,z);return m;
}
static void creature_point(Tr3Home *h,const Tr3HomeItem *p,int joint,int x,int y,int z,int point[3]){
    const uint8_t *f=world_item_frame(h->level,p);int fraction=0,rate=0;
    if((p->object==53 || (p->object==65 || (p->object==62 || p->object==60))) || p->object==19 || p->object==15 || p->object==31 || p->object==39 || p->object==44 || p->object==45 || p->object==46 || p->object==42 || p->object==50){const uint8_t *a=h->level->animations.data+32*p->animation;rate=a[4]?a[4]:1;int elapsed=p->frame-tr3_i16(a+16),sample=elapsed/rate;fraction=elapsed%rate;f=h->level->frames.data+tr3_u32(a)+sample*a[5]*2;int remaining=tr3_i16(a+18)-sample*rate;if(remaining<rate)rate=remaining;}
    HomeJoint m=creature_frame_point(h,p,f,joint,x,y,z);
    if(fraction && rate>0){const uint8_t *a=h->level->animations.data+32*p->animation;HomeJoint n=creature_frame_point(h,p,f+2*a[5],joint,x,y,z);
        /* GetJointAbsPosition 468250 and InterpolateMatrix 4296c0. */
        for(int k=0;k<3;k++)m.t[k]=rate==2 || (fraction==2 && rate==4)?(m.t[k]+n.t[k])>>1:fraction==1?m.t[k]+((n.t[k]-m.t[k])>>2):n.t[k]-((n.t[k]-m.t[k])>>2);
    }
    for(int k=0;k<3;k++)point[k]=(int)(m.t[k]>>14);
}
static void creature_blood_point(Tr3Home *h,int room,const int point[3],int yaw){
    HomeWorld *w=h->level->home_world;
    if((unsigned)room<h->level->room_count && (h->level->rooms[room].flags&1)){
        Tr3Home at=*h;at.x=point[0];at.y=point[1];at.z=point[2];at.room=room;
        if(at.water_sink)at.water_sink(at.sound_user,&at,2,&w->control_random);return;
    }
    Tr3Spark sparks[13];int count=winston_blood(sparks,&w->control_random,point,yaw);
    if(w->impact_count+count<=32){memcpy(w->impacts+w->impact_count,sparks,(size_t)count*sizeof *sparks);w->impact_count+=count;}
    if(h->spark_sink)h->spark_sink(h->sound_user,sparks,count);
}
static void creature_blood(Tr3Home *h,const Tr3HomeItem *p,int joint,int x,int y,int z){
    int point[3];creature_point(h,p,joint,x,y,z,point);creature_blood_point(h,p->room,point,p->yaw);
}
static void monkey_blood(Tr3Home *h,const Tr3HomeItem *p){creature_blood(h,p,13,10,10,11);}
static int gun_fire(Tr3Home *h,int yaw,int pitch){
    HomeWorld *w=h->level->home_world;Tr3Pistols *g=&w->pistols;
    int rifle=w->gun_type==4,accuracy=w->gun_type==5?(h->speed?2184:728):rifle?0:w->gun_type==2?728:1456,damage=w->gun_type==5?(h->speed?1:3):rifle?3:w->gun_type==2?21:1;
    if(rifle){if(w->arsenal.ammo[0]<=0)return 0;w->arsenal.ammo[0]--;}
    if(w->gun_type==2 || w->gun_type==3 || w->gun_type==5){int slot=w->gun_type==5?4:w->gun_type==2?1:2;if(w->arsenal.ammo[slot]<=0)return 0;w->arsenal.ammo[slot]--;}
    w->statistics.shots++;
    pitch=(int16_t)(pitch+((tr3_nav_random(&w->control_random)-16384)*accuracy)/65536);
    yaw=(int16_t)(yaw+((tr3_nav_random(&w->control_random)-16384)*accuracy)/65536);
    Tr3HomeItem *p=g->target>=0 && (unsigned)g->target<w->count?w->items+g->target:NULL;
    int origin[]={h->x,h->y-(w->gun_type>=4?500:650),h->z},spheres[32][4],count=gun_spheres(h->level,p,origin,yaw,pitch,spheres),nearest=INT32_MAX,hit=-1;
    for(int i=0;i<count;i++){
        int *s=spheres[i],radius=s[3];if(abs(s[0])>=radius || abs(s[1])>=radius || s[2]<=radius)continue;
        if(s[0]*s[0]+s[1]*s[1]>radius*radius || s[2]-radius>=nearest)continue;
        nearest=s[2]-radius;hit=i;
    }
    if(hit<0){
        HomeJoint view=gun_view(yaw,pitch);int from[]={origin[0],origin[1],origin[2],h->room},to[4];
        for(int k=0;k<3;k++)to[k]=origin[k]+((view.r[2][k]*8192)>>14);to[3]=h->room;
        int clear=gun_clip(h,from,to);if(bullet_smash(h,from,to))return -1;
        if(!clear){
            Tr3Spark sparks[2];int angle=((int16_t)-tr3_angle(to[2]-h->z,to[0]-h->x)>>4)&4095;winston_ricochet(sparks,&w->control_random,to,angle);
            if(w->impact_count+2<=32){memcpy(w->impacts+w->impact_count,sparks,sizeof sparks);w->impact_count+=2;}
            if(h->spark_sink)h->spark_sink(h->sound_user,sparks,2);
            world_sound(h,10,to[3],to[0],to[1],to[2],0);
        }
        return -1;
    }
    {HomeJoint view=gun_view(yaw,pitch);int from[]={origin[0],origin[1],origin[2],h->room},to[4],clip[4];for(int k=0;k<3;k++)to[k]=origin[k]+((view.r[2][k]*nearest)>>14);to[3]=p->room;memcpy(clip,to,sizeof clip);gun_clip(h,from,clip);bullet_smash(h,from,to);}
    if(p->object==70 && p->state>1 && p->state<5){int angle=(int16_t)(tr3_angle(p->z-h->z,p->x-h->x)+32768-p->yaw);if(angle> -16384 && angle<16384){p->hit=1;HomeJoint view=gun_view(yaw,pitch);int point[3];for(int k=0;k<3;k++)point[k]=origin[k]+((view.r[2][k]*nearest)>>14);Tr3Spark sparks[2];winston_ricochet(sparks,&w->control_random,point,((int16_t)-tr3_angle(p->z-h->z,p->x-h->x)>>4)&4095);if(h->spark_sink)h->spark_sink(h->sound_user,sparks,2);world_sound(h,10,p->room,p->x,p->y,p->z,0);return 1;}}
    if(p->object==36 && w->puna.shield){HomeJoint view=gun_view(yaw,pitch);int point[3];for(int k=0;k<3;k++)point[k]=origin[k]+((view.r[2][k]*nearest)>>14);world_puna_shield_hit(h,p,point);return 1;}
    w->statistics.hits++;if(p->health>0 && p->health<=damage)w->statistics.kills++;
    p->health=(int16_t)(p->health-damage);p->hit=1;
    HomeCreature *hurt=monkey_creature(w,(int)(p-w->items));if(hurt)hurt->hurt=1;
    if(p->object==49 || p->object==40 || p->object==44 || p->object==45 || p->object==46 || p->object==42 || p->object==50 || p->object==57 || ((p->object==56 || p->object==39) || (p->object==61 || p->object==64)) || (p->object==51 || p->object==63) || (p->object==53 || (p->object==65 || (p->object==62 || p->object==60))) || (p->object==22 || p->object==41) || p->object==23 || p->object==27 || p->object==20 || p->object==21 || p->object==26 || p->object==32 || p->object==35 || p->object==36 || p->object==34 || p->object==288 || p->object==40 || p->object==37 || p->object==287 || p->object==73 || p->object==29 || p->object==70 || p->object==69 || p->object==28 || p->object==71 || p->object==360 || p->object==361){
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

#include "../effects/tr3_corpse_blood.h"
void tr3_home_corpse_blood(Tr3Home *h,unsigned index){
 HomeWorld *w=h->level->home_world;if(!w || index>=w->count)return;Tr3HomeItem *p=w->items+index;int yaw;
 if(!tr3_corpse_blood_step(&p->after_death,&w->draw_random,&yaw))return;
 int point[3];point[2]=p->z+256-((tr3_nav_random(&w->draw_random)*512)>>15);point[1]=p->y-64;point[0]=p->x+256-((tr3_nav_random(&w->draw_random)*512)>>15);
 if((unsigned)p->room<h->level->room_count && (h->level->rooms[p->room].flags&1)){
  Tr3Home at=*h;at.x=point[0];at.y=point[1]+64;at.z=point[2];at.room=p->room;if(h->water_sink)h->water_sink(h->sound_user,&at,2,&w->draw_random);
 }else{Tr3Spark sparks[13];int count=(tr3_nav_random(&w->draw_random)&7)+6;winston_blood_count(sparks,&w->draw_random,point,yaw,count,0);if(h->spark_sink)h->spark_sink(h->sound_user,sparks,count);}
}
