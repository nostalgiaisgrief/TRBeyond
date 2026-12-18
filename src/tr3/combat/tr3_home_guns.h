#ifndef TR3_HOME_GUNS_H
#define TR3_HOME_GUNS_H
#include "../effects/tr3_gun_smoke.h"
#include "tr3_deagle.h"
static void gun_point(const Tr3Home *h,int arm,int point[3]){
    Tr3Home pose;int hit_animation,hit_frame;if(tr3_home_hit_pose(h,&hit_animation,&hit_frame)){pose=*h;pose.animation=hit_animation;pose.frame=hit_frame;h=&pose;}
    if(tr3_home_gun_type(h)>=4){
        /* GetLaraJointPos_I 444631 translates the local muzzle before blending
           the two body poses; blending rotation first loses integer precision. */
        const uint8_t *a=anim(h),*f=tr3_home_frame(h);int rate=a[4],elapsed=h->frame-tr3_i16(a+16),fraction=rate?elapsed%rate:0;
        int remaining=tr3_i16(a+18)-elapsed+fraction;if(remaining<rate)rate=remaining;
        HomeJoint m=visual_joint_frame(h,f,arm?10:13);joint_translate(&m,point[0],point[1],point[2]);
        if(fraction && rate>0){HomeJoint n=visual_joint_frame(h,f+2*a[5],arm?10:13);joint_translate(&n,point[0],point[1],point[2]);for(int i=0;i<3;i++)m.t[i]+=(n.t[i]-m.t[i])*fraction/rate;}
        int world[]={h->x,h->y,h->z};for(int i=0;i<3;i++)point[i]=world[i]+(int)(m.t[i]>>14);return;
    }
    int m[12],in[3]={point[0],point[1],point[2]};tr3_home_visual_joint(h,arm?10:13,0,m);
    for(int i=0;i<3;i++)point[i]=(int)(((int64_t)m[i*4]*in[0]+(int64_t)m[i*4+1]*in[1]+(int64_t)m[i*4+2]*in[2]+m[i*4+3])>>14);
}
static void gun_spark(Tr3Home *h,const Tr3Spark *s){
 HomeWorld *w=h->level->home_world;if(w->impact_count<32)w->impacts[w->impact_count++]=*s;
 if(h->spark_sink)h->spark_sink(h->sound_user,s,1);
}
static void shotgun_smoke(Tr3Home *h,const int point[3],const int velocity[3],int initial,int counter){
 HomeWorld *w=h->level->home_world;Tr3Spark s;
 tr3_gun_smoke_weapon(&s,&w->control_random,point,counter,(h->level->rooms[h->room].flags&32)!=0,4,initial,velocity);gun_spark(h,&s);
}
static void shotgun_spark(Tr3Home *h,const int point[3],const int velocity[3]){
 HomeWorld *w=h->level->home_world;Tr3Spark s={0};s.on=1;s.sr=s.sg=s.dr=255;s.dg=(tr3_nav_random(&w->control_random)&127)+64;
 s.fade=3;s.fade_black=5;s.life=s.start_life=10;s.blend=2;s.dynamic=255;
 s.x=point[0]+(tr3_nav_random(&w->control_random)&7)-3;s.y=point[1]+(tr3_nav_random(&w->control_random)&7)-3;s.z=point[2]+(tr3_nav_random(&w->control_random)&7)-3;
 s.vx=(int16_t)(velocity[0]+(tr3_nav_random(&w->control_random)&511)-256);s.vy=(int16_t)(velocity[1]+(tr3_nav_random(&w->control_random)&511)-256);s.vz=(int16_t)(velocity[2]+(tr3_nav_random(&w->control_random)&511)-256);
 s.flags=2;s.scalar=2;s.sw=s.width=(tr3_nav_random(&w->control_random)&3)+4;s.sh=s.height=(tr3_nav_random(&w->control_random)&3)+4;s.dw=s.dh=1;gun_spark(h,&s);
}
static void gun_smoke(Tr3Home *h,int arm,int counter,int shell){
    HomeWorld *w=h->level->home_world;int point[]={shell?(arm?8:-12):(arm?-16:4),shell?48:128,40};if(w->gun_type==2){point[0]=shell?(arm?16:-16):(arm?-32:16);point[1]=shell?40:160;point[2]=56;}if(w->gun_type==3){point[0]=shell?(arm?8:-16):(arm?-16:8);point[1]=shell?35:140;point[2]=48;}gun_point(h,arm,point);
    Tr3Spark s;tr3_gun_smoke_weapon(&s,&w->control_random,point,counter,(h->level->rooms[h->room].flags&32)!=0,w->gun_type,0,NULL);
    if(w->impact_count<32)w->impacts[w->impact_count++]=s;
    if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
/* Pistol shell creation 42be50; the right shell also reads the left arm yaw. */
static void gun_shell(Tr3Home *h,int arm){
    HomeWorld *w=h->level->home_world;int rifle=w->gun_type==4,object=rifle?367:366,point[]={rifle?16:arm?8:-12,rifle?114:48,rifle?32:40};if(w->gun_type==2){point[0]=arm?16:-16;point[1]=40;point[2]=56;}if(w->gun_type==3){point[0]=arm?8:-16;point[1]=35;point[2]=48;}if(w->gun_type==5){point[0]=16;point[1]=2;point[2]=64;}gun_point(h,arm,point);
    if(w->gun_type==5){Tr3Spark smoke;tr3_gun_smoke_weapon(&smoke,&w->control_random,point,16,(h->level->rooms[h->room].flags&32)!=0,5,0,NULL);gun_spark(h,&smoke);}
    if(rifle)shotgun_smoke(h,point,NULL,0,24);
    int n=tr3_effect_slot_create(&w->effects);if(n<0)return;w->effects.object[n]=object;
    Tr3GunShell *s=w->shells+n;s->pitch=s->yaw=0;s->x=point[0];s->y=point[1];s->z=point[2];s->room=(int16_t)h->room;
    s->roll=(int16_t)tr3_nav_random(&w->control_random);s->speed=(tr3_nav_random(&w->control_random)&31)+16;s->fall=-48-(tr3_nav_random(&w->control_random)&7);s->object=366;
    s->object=object;const uint8_t *m=tr3_model(h->level,object);s->frame=m?tr3_u16(m+6):0;s->shade=0x4210;s->bounces=(tr3_nav_random(&w->control_random)&1)+1;
    int r=tr3_nav_random(&w->control_random)&4095;s->direction=(int16_t)(h->yaw+w->pistols.arms[0].yaw+(arm?0x4800-r:r-0x4800));w->shell_alive[n]=1;
    if(w->gun_type==5){s->direction=(int16_t)(h->yaw+w->pistols.arms[0].yaw+h->torso_yaw+0x4800-r);s->yaw=(int16_t)(h->yaw+w->pistols.arms[0].yaw+h->torso_yaw);}
    if(rifle){s->direction=(int16_t)(h->yaw+w->pistols.arms[0].yaw+h->torso_yaw+0x2800-r);s->yaw=(int16_t)(h->yaw+w->pistols.arms[0].yaw+h->torso_yaw);if(s->speed<24)s->speed+=24;}
}
static void gun_shell_tick(Tr3Home *h,int i){
    HomeWorld *w=h->level->home_world;
    if(w->shell_alive[i]){
        Tr3GunShell *s=w->shells+i;int oldx=s->x,oldy=s->y,oldz=s->z;
        s->roll+=4186;s->yaw+=s->speed*182;s->pitch+=((s->speed>>1)+7)*182;
        s->z+=(s->speed*sine(s->direction+16384))>>15;s->x+=(s->speed*sine(s->direction))>>15;s->fall+=6;s->y+=s->fall;
        Tr3Home probe=*h;probe.room=s->room;Sector sector=actor_sector(&probe,s->x,s->y,s->z);s->room=(int16_t)sector.room;
        if((unsigned)s->room>=h->level->room_count || (h->level->rooms[s->room].flags&1)){w->shell_alive[i]=0;tr3_effect_slot_kill(&w->effects,i);return;}
        if(s->y<sector.ceiling){world_sound(h,49,s->room,s->x,s->y,s->z,0);s->speed-=4;s->bounces--;if(s->bounces<0 || s->speed<8){w->shell_alive[i]=0;tr3_effect_slot_kill(&w->effects,i);return;}s->y=sector.ceiling;s->fall=-s->fall;}
        if(s->y>=sector.floor){world_sound(h,49,s->room,s->x,s->y,s->z,0);s->speed-=8;s->bounces--;if(s->bounces<0 || s->speed<8){w->shell_alive[i]=0;tr3_effect_slot_kill(&w->effects,i);return;}
            if(oldy>sector.floor){s->direction+=-32768;s->x=oldx;s->z=oldz;}else s->fall=(int16_t)(-s->fall>>1);s->y=oldy;
        }
        probe.room=s->room;sector=actor_sector(&probe,s->x,s->y,s->z);s->room=(int16_t)sector.room;
    }
}
int tr3_home_gun_shells(const Tr3Home *h,const Tr3GunShell **out,const uint8_t **alive){HomeWorld *w=h->level->home_world;*out=w?w->shells:NULL;*alive=w?w->shell_alive:NULL;return w && w->enabled?TR3_EFFECT_COUNT:0;}
int tr3_home_gun_light(const Tr3Home *h,int out[7]){HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return 0;memcpy(out,w->gun_light,sizeof w->gun_light);return out[3]!=0;}
#include "tr3_home_rifle.h"
static void world_guns(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;Tr3Pistols *g=&w->pistols;
    memset(w->gun_light,0,sizeof w->gun_light);
    if(w->flare.equipped)return;
    for(int i=0;i<2;i++){if(g->arms[i].flash>0)g->arms[i].flash--;if(w->gun_smoke[i]>0)w->gun_smoke[i]--;}
    int requested=w->gun_request?w->gun_request:w->gun_type;
    int slot=requested==2?1:requested==3?2:requested==4?0:requested==5?4:requested==6?5:requested==7?6:requested==8?3:-1;
    if((slot<0?!w->pistols_owned:!w->arsenal.owned[slot]) || world_vehicle(h)>=0 || (h->hands_busy==1 && !g->status))return;
    const uint8_t *m=tr3_model(h->level,1);if(!m)return;int base=tr3_u16(m+16);
    if(h->health<=0){g->status=h->hands_busy=0;return;}
    if(!g->status && h->state==71 && (w->gun_request>=4 || (!w->gun_request && w->gun_type>=4)))return;
    /* GunControl 449fda/44a0cc compares water-surface minus Lara Y with
       the current weapon height; drawing is strict, retaining is inclusive. */
    int distance=water_height(h)-h->y,height=w->gun_type>=4?500:650;
    int can_draw=(w->gun_request?w->gun_request:w->gun_type)==8 || !h->water || (h->water==4 && distance>-height);
    int can_hold=w->gun_type==8 || !h->water || (h->water==4 && distance>=-height);
    if(!g->status && !can_draw)return;
    if(w->gun_request && !g->status){w->gun_type=w->gun_request;w->gun_request=0;keys|=32;}
    if(!g->status && (keys&32)){g->status=2;g->arms[0].frame=g->arms[1].frame=0;}
    else if(g->status==4 && ((keys&32) || w->gun_request || !can_hold))g->status=3;
    if(w->gun_type==4 || w->gun_type==5 || w->gun_type==6 || w->gun_type==7 || w->gun_type==8){int slot=w->gun_type==5?4:w->gun_type==8?3:w->gun_type==6?5:w->gun_type==7?6:0;if(g->status==4 && (keys&TR3_ACTION) && w->arsenal.ammo[slot]<=0){w->arsenal.ammo[slot]=0;home_sound_emit(h,48,0);w->gun_request=w->pistols_owned?1:0;return;}world_rifle(h,keys);return;}
    int uzi=w->gun_type==3,deagle=w->gun_type==2;if(uzi){const uint8_t *um=tr3_model(h->level,5);if(!um)return;base=tr3_u16(um+16);if(g->status==4 && (keys&TR3_ACTION) && w->arsenal.ammo[2]<=0){home_sound_emit(h,48,0);w->gun_request=w->pistols_owned?1:0;return;}}if(deagle){const uint8_t *dm=tr3_model(h->level,4);if(!dm)return;base=tr3_u16(dm+16);if(g->status==4 && (keys&TR3_ACTION) && w->arsenal.ammo[1]<=0){home_sound_emit(h,48,0);w->gun_request=1;return;}}
    unsigned events=0;g->head_yaw=h->head_yaw;g->head_pitch=h->head_pitch;g->torso_yaw=h->torso_yaw;g->torso_pitch=h->torso_pitch;
    if(g->status==2)events=deagle?deagle_draw(g,base):pistol_draw(g,base);
    else if(g->status==3)events=deagle?deagle_holster(g,base,h->looking):pistol_holster(g,base,h->looking);
    else if(g->status==4){
        if(keys&64)gun_target_info(h);else g->target=-1;
        if(g->target<0)gun_find_target(h);
        for(int i=0;i<2;i++)pistol_aim(g->arms+i,g->yaw,g->pitch);
        if(g->arms[0].lock || g->arms[1].lock){
            if(g->arms[0].lock && g->arms[1].lock){g->torso_yaw=(g->arms[0].yaw+g->arms[1].yaw)/4;g->torso_pitch=(g->arms[0].pitch+g->arms[1].pitch)/4;}
            else {Tr3PistolArm *a=g->arms+(g->arms[0].lock?0:1);g->torso_yaw=a->yaw/2;g->torso_pitch=a->pitch/2;}
            if(!h->looking){g->head_yaw=g->torso_yaw;g->head_pitch=g->torso_pitch;}
        }
        h->head_yaw=g->head_yaw;h->head_pitch=g->head_pitch;h->torso_yaw=g->torso_yaw;h->torso_pitch=g->torso_pitch;
        for(int i=0;i<2;i++)if(w->gun_smoke[i])gun_smoke(h,i,w->gun_smoke[i],0);
        for(int i=1;i>=0;i--){
            /* Uzis use the spare rifle item_flags[2] as the original per-arm sound latch. */
            Tr3PistolArm before=g->arms[i];if(uzi){int aiming=before.lock || ((keys&64) && g->target<0),mask=1<<i;if((!aiming || (before.frame==4 && !(keys&64))) && (w->rifle.item_flags[2]&mask)){home_sound_emit(h,44,0);w->rifle.item_flags[2]&=~mask;}else if(aiming && before.frame>=24){home_sound_emit(h,43,0);w->rifle.item_flags[2]|=mask;}}if(!(deagle?deagle_cadence(g->arms+i,base,keys,g->target):pistol_cadence_rate(g->arms+i,base,keys,g->target,uzi?3:9)) || (deagle && i==1))continue;
            Tr3PistolArm after=g->arms[i];g->arms[i]=before;
            int fired=gun_fire(h,(int16_t)(h->yaw+g->arms[i].yaw),g->arms[i].pitch);if(!fired){g->arms[i]=after;continue;}int effect_arm=deagle?1:i;g->arms[effect_arm].flash=3;w->gun_smoke[effect_arm]=28;gun_smoke(h,effect_arm,16,1);gun_shell(h,effect_arm);g->arms[i]=after;g->arms[effect_arm].flash=3;
            world_sound(h,105,h->room,h->x,h->y,h->z,0x2000004);
            home_sound_emit(h,deagle?121:uzi?43:8,0);if(uzi)w->rifle.item_flags[2]|=1<<i;
        }
    }
    if(g->status==4 && (g->arms[0].flash || g->arms[1].flash)){
        int *v=w->gun_light;v[0]=(tr3_nav_random(&w->control_random)&255)-128;v[1]=(tr3_nav_random(&w->control_random)&127)-63;v[2]=(tr3_nav_random(&w->control_random)&255)-128;
        gun_point(h,!g->arms[0].flash,v);v[3]=10;v[6]=tr3_nav_random(&w->control_random)&7;v[5]=(tr3_nav_random(&w->control_random)&3)+16;v[4]=(tr3_nav_random(&w->control_random)&7)+24;
        if(h->light_sink)h->light_sink(h->sound_user,v);
    }
    if(events&TR3_PISTOL_DRAW_SOUND)home_sound_emit(h,6,0);
    if(events&TR3_PISTOL_LEFT_HOLSTER)home_sound_emit(h,7,0);
    if(events&TR3_PISTOL_RIGHT_HOLSTER)home_sound_emit(h,7,0);
    h->head_yaw=g->head_yaw;h->head_pitch=g->head_pitch;h->torso_yaw=g->torso_yaw;h->torso_pitch=g->torso_pitch;h->hands_busy=g->status;
}
int tr3_home_gun_type(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled && (w->gun_type==2 || w->gun_type==3 || w->gun_type==4 || w->gun_type==5 || w->gun_type==6 || w->gun_type==7 || w->gun_type==8)?w->gun_type:1;}
int tr3_home_weapon_ammo(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled && (w->gun_type==2 || w->gun_type==3 || w->gun_type>=4)?w->arsenal.ammo[w->gun_type==2?1:w->gun_type==3?2:w->gun_type==5?4:w->gun_type==8?3:w->gun_type==6?5:w->gun_type==7?6:0]:-1;}
int tr3_home_back_gun(const Tr3Home *h,int out[12]){
 HomeWorld *w=h->level->home_world;if(!w || !w->enabled || (!w->arsenal.owned[0] && !w->arsenal.owned[3] && !w->arsenal.owned[4] && !w->arsenal.owned[5] && !w->arsenal.owned[6]) || w->rifle_mesh)return 0;
 const uint8_t *model=tr3_model(h->level,w->gun_type==5?6:w->gun_type==8?9:w->gun_type==6?7:w->gun_type==7?8:w->arsenal.owned[0]?3:w->arsenal.owned[6]?8:w->arsenal.owned[5]?7:w->arsenal.owned[4]?6:9);if(!model)return 0;
 int joint[12];tr3_home_visual_joint(h,7,0,joint);HomeJoint m;
 for(int i=0;i<3;i++){for(int j=0;j<3;j++)m.r[i][j]=joint[4*i+j];m.t[i]=joint[4*i+3];}
 const uint8_t *bone=h->level->trees.data+4*tr3_u32(model+8)+13*16;
 joint_translate(&m,tr3_i32(bone+4),tr3_i32(bone+8),tr3_i32(bone+12));
 const uint8_t *f=h->level->frames.data+tr3_u32(model+12)+18;
 for(int i=0;i<14;i++)f+=(tr3_u16(f)&0xc000)?2:4;joint_frame(&m,&f);
 for(int i=0;i<3;i++){for(int j=0;j<3;j++)out[4*i+j]=m.r[i][j];out[4*i+3]=(int)m.t[i];}return tr3_u16(model+6)+14;
}
int tr3_home_gun_pose(const Tr3Home *h,int arm,int out[9]){
    memset(out,0,9*sizeof *out);
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled || (unsigned)arm>=2)return 0;
    const Tr3Pistols *g=&w->pistols;const Tr3PistolArm *a=g->arms+arm;
    int values[]={a->frame,a->animation,a->lock,a->yaw,a->pitch,a->roll,a->flash,w->gun_type>=4?w->rifle_mesh:g->meshes,w->pistols_owned};memcpy(out,values,sizeof values);return g->status;
}
#endif
