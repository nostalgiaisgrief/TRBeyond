#ifndef TR3_EFFECT_HELPERS_INCLUDED
#include "tr3_effect_slots.h"
#include "tr3_water_effects.h"
#include "tr3_particles.h"
#include "tr3_light_objects.h"
#include "tr3_fire_particles.h"
#include "tr3_flare_particles.h"
#else
#include "tr3_effect_slots.h"
#endif
#include "tr3_steam.h"
static int home_effects_restoring;
static Tr3Spark home_sparks[192];static unsigned home_spark_cursor;
static void home_spark_event(void *user,const Tr3Spark *sparks,int count){(void)user;for(int i=0;i<count;i++)*tr3_spark_allocate(home_sparks,&home_spark_cursor)=sparks[i];}
static int home_water_sprite=-1,home_splash_cooldown;
static int home_light_phase[1024];
static void home_light_event(void *user,const int v[7]){
    (void)user;if(tr3_dynamic_count<32)tr3_dynamic_lights[tr3_dynamic_count++]=(Tr3DynamicLight){v[0],v[1],v[2],(uint16_t)(v[3]*256),0,1,(uint8_t)v[4],(uint8_t)v[5],(uint8_t)v[6]};
}
static Tr3Ripple home_ripples[16];static Tr3Splash home_splashes[4];
static void home_before_camera(void *user){(void)user;home_hair_update();}
static void home_water_event(void *user,const Tr3Home *at,int entry,uint32_t *random){
    if(entry==2){tr3_water_blood(home_ripples,random,at->x,at->y,at->z);return;}
    (void)user;tr3_water_event(home_splashes,home_ripples,at,entry,visual_tick,&home_splash_cooldown,random);
}
static Tr3Bubble home_bubbles_fallback[TR3_EFFECT_COUNT],*home_bubbles;
_Static_assert(sizeof(Tr3Bubble)==sizeof(Tr3GunShell),"Original FX records share one 40-byte layout");
static Tr3EffectSlots home_fx_fallback,*home_fx_ptr;
#define home_fx (*home_fx_ptr)
static int home_fire_fx[1024];
static void home_fx_kill(int i){
    Tr3Bubble *b=home_bubbles+i;
    for(int j=0;j<192;j++){Tr3Spark *s=home_sparks+j;if(s->on && (s->flags&64) && s->fx==i){if(s->flags&1024)s->on=0;else{s->x+=b->x;s->y+=b->y;s->z+=b->z;s->flags&=~64;}}}
    tr3_effect_slot_kill(&home_fx,i);
}
/* LaraBurn 46fae0: only set the flag after obtaining a shared FX slot. */
static void home_lara_burn(Tr3Home *at){
    if(at->burning)return;int id=tr3_effect_slot_create(&home_fx);if(id<0)return;
    Tr3Bubble *b=home_bubbles+id;home_fx.object[id]=b->object=329;b->room=at->room;b->frame=1;b->shade=-1;b->flags=0x4210;at->burning=1;
}
static int home_fire_contact(const Tr3Home *at,const Tr3Bubble *b){
    int dx=b->x-at->x,dy=b->y-at->y,dz=b->z-at->z;
    if(abs(dx)>600 || abs(dz)>600 || abs(dy)>3072 || dx*dx+dz*dz>360000)return 0;
    return dy>=tr3_home_frame_bound(at,4) && dy<=tr3_home_frame_bound(at,6)+100;
}
/* Owned FlameCollision 46f1e0: directional jet, including its weak tail. */
static int home_jet_contact(const Tr3Home *at,const Tr3Bubble *b,int length){
    int x=b->x,z=b->z,x0=0,x1=0,z0=0,z1=0;
    if(abs(at->x-x)>20480 || abs(at->z-z)>20480)return 0;
    switch(b->yaw){case -32768:z-=512;x0=-256;x1=256;z1=length;break;case -16384:x-=512;x1=length;z0=-256;z1=256;break;case 16384:x+=512;x0=-length;z0=-256;z1=256;break;case 0:z+=512;x0=-256;x1=256;z0=-length;break;}
    return at->x>=x+x0 && at->x<=x+x1 && at->z>=z+z0 && at->z<=z+z1 && at->y+tr3_home_frame_bound(at,4)<=b->y+128 && at->y+tr3_home_frame_bound(at,6)>=b->y-384;
}
static void home_frame_event(void *user,Tr3Home *at,int phase,int index,uint32_t *random){
    (void)user;Tr3Hair rng={0};rng.random=*random;
    if(phase==TR3_FRAME_CLEANUP){for(int i=home_fx.active.head,next;i>=0;i=next){next=home_fx.active.next[i];Tr3Bubble *b=home_bubbles+i;if(b->object!=329 || b->shade>=0)home_fx_kill(i);}for(int i=0;i<1024;i++)home_fire_fx[i]=-1;return;}
    if(phase==TR3_FRAME_BEGIN){tr3_dynamic_count=0;at->hit=0;return;}
    if(phase==TR3_FRAME_BEFORE_LARA){if(home_splash_cooldown>0)--home_splash_cooldown;return;}
    if(phase==TR3_FRAME_ITEM){
        const Tr3HomeItem *p=tr3_home_item(at,(unsigned)index);if(!p)return;
        if(p->object==305){
            if(abs(at->x-p->x)>16384 || abs(at->y-p->y)>16384 || abs(at->z-p->z)>16384)return;
            unsigned a=((unsigned)p->yaw>>3)&8190;
            if(!((visual_tick*4)&12))tr3_waterfall_mist(home_sparks,&home_spark_cursor,&rng,p->x+(tr3_visual_trig[a]*544>>12),p->y,p->z+(tr3_visual_trig[a+1]*544>>12),p->yaw>>4,home_water_sprite);
            *random=rng.random;Tr3HomeSound sound={79,p->room,p->x,p->y,p->z,0};if(at->sound_sink)at->sound_sink(at->sound_user,&sound,random);return;
        }
        if(p->object==336){
            if(p->visual_active && !((visual_tick*4)&31) && abs(at->x-p->x)<=16384 && abs(at->z-p->z)<=16384)
                tr3_steam_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,p->x,p->y,p->z,home_water_sprite);
            *random=rng.random;return;
        }
        if(p->object==319){
            int rgb[3];if(tr3_flicker_light(home_light_phase+index,p->visual_active,visual_tick*4,&rng,rgb) && tr3_dynamic_count<32)
                tr3_dynamic_lights[tr3_dynamic_count++]=(Tr3DynamicLight){p->x,p->y,p->z,4096,0,1,(uint8_t)rgb[0],(uint8_t)rgb[1],(uint8_t)rgb[2]};
            *random=rng.random;return;
        }
        int id=home_fire_fx[index];
        if(!p->visual_active){if(id>=0){home_fx_kill(id);home_fire_fx[index]=-1;}return;}
        if(id<0){id=tr3_effect_slot_create(&home_fx);if(id<0)return;home_fire_fx[index]=id;home_fx.object[id]=329;Tr3Bubble *b=home_bubbles+id;b->x=p->x;b->y=p->y;b->z=p->z;b->room=(int16_t)p->room;b->yaw=(int16_t)p->yaw;b->object=329;b->frame=(int16_t)(p->object==333?3:p->object==331);b->shade=b->counter=b->flag=0;b->flags=0x4210;}
        return;
    }
    if(phase==TR3_FRAME_EFFECTS){
        if(index>=0){
            int i=index;Tr3Bubble *b=home_bubbles+i;
            if(b->object==297){if(!tr3_bubble_tick(b,at,home_ripples,&rng))home_fx_kill(i);}
            else if(b->object==329){
                if(b->frame==1 && b->shade<0){
                    int first=tr3_hair_random(&rng);
                    if(!((visual_tick*4)&12))for(int joint=14;joint>=0;joint--){
                        int m[12];tr3_home_visual_joint(at,joint,0,m);b->x=m[3]>>14;b->y=m[7]>>14;b->z=m[11]>>14;
                        tr3_flame_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,b->x,b->y,b->z,-1,255,home_water_sprite);
                    }
                    int light[]={at->x,at->y,at->z,13,(first&7)+24,((first>>4)&3)+12,0};home_light_event(NULL,light);
                    b->room=at->room;Tr3Home point=*at;point.x=b->x;point.y=b->y;point.z=b->z;
                    int water=tr3_home_water_height(&point);
                    if(water!=-32512 && b->y>water){b->shade=0;home_fx_kill(i);at->burning=0;*random=rng.random;return;}
                    *random=rng.random;Tr3HomeSound sound={150,b->room,b->x,b->y,b->z,0};
                    if(at->sound_sink)at->sound_sink(at->sound_user,&sound,random);
                    at->health=(int16_t)(at->health-7);at->hit=1;return;
                }
                int jet_length=0;
                if(b->frame==3)jet_length=tr3_flame_jet(home_sparks,&home_spark_cursor,&rng,b,visual_tick*4,at->x,at->z,home_water_sprite,start_level);
                else tr3_fire_emitter(home_sparks,&home_spark_cursor,&rng,b->x,b->y,b->z,b->yaw,b->frame,visual_tick*4,at->x,at->z,home_water_sprite);
                /* 46fa0c: the sound follows particle/light randomness. */
                *random=rng.random;Tr3HomeSound sound={150,b->room,b->x,b->y,b->z,0};
                if(at->sound_sink)at->sound_sink(at->sound_user,&sound,random);rng.random=*random;
                if(b->shade)--b->shade;
                else if(b->frame==3){if(!at->burning && jet_length && home_jet_contact(at,b,jet_length)){if(b->counter<18){at->health=(int16_t)(at->health-5);at->hit=1;}else home_lara_burn(at);}}
                else if(b->frame!=1 && home_fire_contact(at,b)){
                    at->health=(int16_t)(at->health-5);at->hit=1;
                    int dx=at->x-b->x,dz=at->z-b->z;
                    if(dx*dx+dz*dz<202500){b->shade=100;home_lara_burn(at);}
                }
            }
        }
        *random=rng.random;
    }
}
/* LaraBubbles 42e5c0 creates effects immediately after its sound request. */
static void home_bubble_event(void *user,const int p[4],int count,uint32_t *random){
    (void)user;Tr3Home at=home;at.room=p[3];
    int room=tr3_home_visual_room(&at,p[0],p[1],p[2]);if(room<0 || !(level->rooms[room].flags&1))return;
    Tr3Hair rng={0};rng.random=*random;
    while(count-->0){
        int id=tr3_effect_slot_create(&home_fx);if(id<0)break;home_fx.object[id]=297;
        Tr3Bubble *b=home_bubbles+id;b->x=p[0];b->y=p[1];b->z=p[2];b->room=(int16_t)p[3];b->object=297;
        b->speed=(tr3_hair_random(&rng)&255)+64;b->counter=(tr3_hair_random(&rng)&31)+32;b->flag=b->frame=0;b->flags=0x4210;
        Tr3Spark *spark=tr3_spark_allocate(home_sparks,&home_spark_cursor);int sprite=-1;
        for(unsigned k=0;k<level->sequences.count;k++){const uint8_t *s=level->sequences.data+8*k;if(tr3_u32(s)==297)sprite=tr3_i16(s+6);}
        tr3_bubble_spark(spark,&rng,8,8,id,sprite);
    }
    *random=rng.random;
}
static void home_effects_init(void){
    home_fx_ptr=tr3_home_effect_slots(&home);if(!home_fx_ptr)home_fx_ptr=&home_fx_fallback;
    home_bubbles=tr3_home_effect_records(&home);if(!home_bubbles)home_bubbles=home_bubbles_fallback;
    memset(home_light_phase,0,sizeof home_light_phase);tr3_dynamic_count=0;home_spark_cursor=0;
    memset(home_ripples,0,sizeof home_ripples);memset(home_splashes,0,sizeof home_splashes);home_water_sprite=-1;home_splash_cooldown=0;
    if(!home_effects_restoring){memset(home_bubbles,0,TR3_EFFECT_COUNT*sizeof *home_bubbles);tr3_effect_slots_init(&home_fx);}for(int i=0;i<1024;i++)home_fire_fx[i]=-1;memset(home_sparks,0,sizeof home_sparks);
    for(unsigned i=0;i<level->sequences.count;i++){const uint8_t *p=level->sequences.data+8*i;if(tr3_u32(p)==296)home_water_sprite=tr3_i16(p+6);}
}
static void home_spark_extras(void *user,Tr3Spark *s){
    Tr3Home *at=user;int n=s->extras&7;for(int i=0;i<n;i++){tr3_home_shiva_explosion(at,s->x,s->y,s->z,n-1,(int8_t)s->dynamic);s->dynamic=255;}
}
static void home_effects_tick(void){
    int wind[2]={(tr3_visual_trig[home_hair.wind_angle]*home_hair.wind)>>12,(tr3_visual_trig[home_hair.wind_angle+1]*home_hair.wind)>>12};
    for(int i=0;i<192;i++)tr3_spark_tick_extra(home_sparks+i,wind,home_water_sprite,home_spark_extras,&home);
    tr3_splash_tick(home_splashes);tr3_ripple_tick(home_ripples);
}
static void home_flare_draw(int index){
    uint32_t *random=tr3_home_draw_random(&home);Tr3Hair rng={0};rng.random=*random;
    /* DrawLara 42926c and DrawFlare 44bc91: called only by the draw pass.
       Index -1 is Lara's held flare; other indices are visible room items. */
    do{
        int p[3],v[3],m[12];
        if(index<0){
            if(!tr3_home_flare_burning(&home))continue;
            tr3_home_visual_joint(&home,13,0,m);int length=(tr3_hair_random(&rng)&255)+1024;
            for(int j=0;j<3;j++){p[j]=(int)(((int64_t)m[j*4]*8+(int64_t)m[j*4+1]*36+(int64_t)m[j*4+2]*32+m[j*4+3])>>14);v[j]=(int)(((int64_t)m[j*4]*8+(int64_t)m[j*4+1]*36+(int64_t)m[j*4+2]*length+m[j*4+3])>>14)-p[j];}
        }else{
            const Tr3HomeItem *item=tr3_home_item(&home,(unsigned)index);if(!item || item->object!=179 || item->status>=2 || !item->visual_active)continue;
            /* Flare model local offset (-6,6,32); velocity is another local
               translation, transformed by its pitch/yaw/roll. */
            int raw[3];raw[2]=(tr3_hair_random(&rng)&511)+512;raw[1]=(tr3_hair_random(&rng)&127)-64;raw[0]=(tr3_hair_random(&rng)&127)-64;
            p[0]=-6;p[1]=6;p[2]=32;tr3_home_object_point(item,p);tr3_home_object_point(item,raw);
            v[0]=raw[0]-item->x;v[1]=raw[1]-item->y;v[2]=raw[2]-item->z;
        }
        for(int j=0;j<(tr3_hair_random(&rng)&3)+4;j++){
            /* TriggerFlareSparks rejects distant emissions, but DrawFlare
               still reevaluates its random loop bound after each call. */
            if(abs(p[0]-home.x)>16384 || abs(p[2]-home.z)>16384)continue;
            Tr3Spark *spark=tr3_spark_allocate(home_sparks,&home_spark_cursor),*smoke=j>=4?tr3_spark_allocate(home_sparks,&home_spark_cursor):NULL;
            tr3_flare_spark(spark,smoke,&rng,p,v,home_water_sprite);
        }
    }while(0);
    *random=rng.random;
}
