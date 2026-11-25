#ifndef TR3_HOME_GUNS_H
#define TR3_HOME_GUNS_H
#include "tr3_gun_smoke.h"
static void gun_point(const Tr3Home *h,int arm,int point[3]){
    int m[12],in[3]={point[0],point[1],point[2]};tr3_home_visual_joint(h,arm?10:13,0,m);
    for(int i=0;i<3;i++)point[i]=(int)(((int64_t)m[i*4]*in[0]+(int64_t)m[i*4+1]*in[1]+(int64_t)m[i*4+2]*in[2]+m[i*4+3])>>14);
}
static void gun_smoke(Tr3Home *h,int arm,int counter,int shell){
    HomeWorld *w=h->level->home_world;int point[]={shell?(arm?8:-12):(arm?-16:4),shell?48:128,40};gun_point(h,arm,point);
    Tr3Spark s;tr3_gun_smoke(&s,&w->control_random,point,counter,(h->level->rooms[h->room].flags&32)!=0);
    if(w->impact_count<32)w->impacts[w->impact_count++]=s;
    if(h->spark_sink)h->spark_sink(h->sound_user,&s,1);
}
/* Pistol shell creation 42be50; the right shell also reads the left arm yaw. */
static void gun_shell(Tr3Home *h,int arm){
    HomeWorld *w=h->level->home_world;int n=tr3_effect_slot_create(&w->effects);if(n<0)return;w->effects.object[n]=366;
    Tr3GunShell *s=w->shells+n;s->pitch=s->yaw=0;int point[]={arm?8:-12,48,40};gun_point(h,arm,point);s->x=point[0];s->y=point[1];s->z=point[2];s->room=(int16_t)h->room;
    s->roll=(int16_t)tr3_nav_random(&w->control_random);s->speed=(tr3_nav_random(&w->control_random)&31)+16;s->fall=-48-(tr3_nav_random(&w->control_random)&7);s->object=366;
    const uint8_t *m=tr3_model(h->level,366);s->frame=m?tr3_u16(m+6):0;s->shade=0x4210;s->bounces=(tr3_nav_random(&w->control_random)&1)+1;
    int r=tr3_nav_random(&w->control_random)&4095;s->direction=(int16_t)(h->yaw+w->pistols.arms[0].yaw+(arm?0x4800-r:r-0x4800));w->shell_alive[n]=1;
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
static void world_guns(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;Tr3Pistols *g=&w->pistols;
    memset(w->gun_light,0,sizeof w->gun_light);
    if(w->flare.equipped)return;
    for(int i=0;i<2;i++){if(g->arms[i].flash>0)g->arms[i].flash--;if(w->gun_smoke[i]>0)w->gun_smoke[i]--;}
    if(!w->pistols_owned || world_vehicle(h)>=0 || (h->hands_busy==1 && !g->status))return;
    const uint8_t *m=tr3_model(h->level,1);if(!m)return;int base=tr3_u16(m+16);
    if(h->health<=0){g->status=h->hands_busy=0;return;}
    if(!g->status && (keys&32) && (!h->water || h->water==4)){g->status=2;g->arms[0].frame=g->arms[1].frame=0;}
    else if(g->status==4 && ((keys&32) || (h->water && h->water!=4)))g->status=3;
    unsigned events=0;g->head_yaw=h->head_yaw;g->head_pitch=h->head_pitch;g->torso_yaw=h->torso_yaw;g->torso_pitch=h->torso_pitch;
    if(g->status==2)events=pistol_draw(g,base);
    else if(g->status==3)events=pistol_holster(g,base,h->looking);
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
            Tr3PistolArm before=g->arms[i];if(!pistol_cadence(g->arms+i,base,keys,g->target))continue;
            Tr3PistolArm after=g->arms[i];g->arms[i]=before;
            gun_fire(h,(int16_t)(h->yaw+g->arms[i].yaw),g->arms[i].pitch);g->arms[i].flash=3;w->gun_smoke[i]=28;gun_smoke(h,i,16,1);gun_shell(h,i);g->arms[i]=after;g->arms[i].flash=3;
            world_sound(h,105,h->room,h->x,h->y,h->z,0x2000004);
            home_sound_emit(h,8,0);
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
int tr3_home_gun_pose(const Tr3Home *h,int arm,int out[9]){
    memset(out,0,9*sizeof *out);
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled || (unsigned)arm>=2)return 0;
    const Tr3Pistols *g=&w->pistols;const Tr3PistolArm *a=g->arms+arm;
    int values[]={a->frame,a->animation,a->lock,a->yaw,a->pitch,a->roll,a->flash,g->meshes,w->pistols_owned};memcpy(out,values,sizeof values);return g->status;
}
#endif
