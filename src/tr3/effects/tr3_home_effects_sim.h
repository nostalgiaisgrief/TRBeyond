#ifndef TR3_EFFECT_HELPERS_INCLUDED
#include "tr3_effect_slots.h"
#include "tr3_water_effects.h"
#include "tr3_particles.h"
#include "../world/tr3_light_objects.h"
#include "tr3_fire_particles.h"
#include "tr3_flare_particles.h"
#else
#include "tr3_effect_slots.h"
#endif
#include "tr3_steam.h"
#include "tr3_diver_particles.h"
#include "tr3_luds_particles.h"
#include "tr3_rain.h"
#include "tr3_snow.h"
#include "tr3_ps1_extra_effects.h"
static Tr3Footprint home_footprints[32];
static unsigned home_footprint_cursor;
static Tr3RainDrop home_water_debris[256];
static int home_debris_room;
static Tr3RainDrop home_snow[256];
static int home_snow_room;
static Tr3RainDrop home_rain[256];
static int home_rain_room;
static void home_ps1_effects_clear(void){
 memset(home_footprints,0,sizeof home_footprints);home_footprint_cursor=0;
 memset(home_water_debris,0,sizeof home_water_debris);home_debris_room=0;
 if(tr3_ps1_extra_rain_level(start_level)){memset(home_rain,0,sizeof home_rain);home_rain_room=0;}
}
static int home_effects_restoring;
static Tr3Spark home_sparks[192];static unsigned home_spark_cursor;
static void home_spark_event(void *user,const Tr3Spark *sparks,int count){
 (void)user;for(int i=0;i<count;i++){
  Tr3Spark s=sparks[i];
  if(s.pad[0]==0xa5 && s.pad[1]<96){int slot=s.pad[1];s.pad[0]=s.pad[1]=0;home_sparks[slot]=s;continue;}
  if(s.dynamic==254){unsigned used=0;for(int j=0;j<192;j++)if(home_sparks[j].on && home_sparks[j].dynamic<32 && home_sparks[j].pad[1])used|=1u<<home_sparks[j].dynamic;
   s.dynamic=255;for(int j=0;j<32;j++)if(!(used&(1u<<j))){s.dynamic=(uint8_t)j;s.pad[0]=4;s.pad[1]=(s.flags&2048)?2:1;break;}
  }else if(s.dynamic<32){for(int j=0;j<192;j++)if(home_sparks[j].on && home_sparks[j].dynamic==s.dynamic && home_sparks[j].pad[1]){memcpy(s.pad,home_sparks[j].pad,2);break;}}
  *tr3_spark_allocate(home_sparks,&home_spark_cursor)=s;
 }
}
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
#include "tr3_home_quad_effects.h"
#include "tr3_home_tony_effects.h"
/* LaraBurn 46fae0: only set the flag after obtaining a shared FX slot. */
static void home_lara_burn(Tr3Home *at){
    if(at->burning&1)return;int id=tr3_effect_slot_create(&home_fx);if(id<0)return;
    Tr3Bubble *b=home_bubbles+id;home_fx.object[id]=b->object=329;b->room=at->room;b->frame=1;b->shade=-1;b->flags=0x4210;at->burning=(at->burning&2)|1;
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
    if(phase==TR3_FRAME_FOOTPRINT){int point[3];if(detail_ps1_effects && tr3_home_footprint(at,index,point))tr3_ps1_footprint_add(home_footprints,&home_footprint_cursor,point,at->yaw);return;}
    if(phase==TR3_FRAME_DIVER_TRAIL){
        /* Copy the source: creating a bubble may reuse a just-killed bolt slot. */
        Tr3Bubble source=home_bubbles[index];
        if(!((visual_tick*4)&15)){
            int id=tr3_effect_slot_create(&home_fx);
            if(id>=0){
                home_fx.object[id]=297;Tr3Bubble *b=home_bubbles+id;
                b->x=source.x;b->y=source.y;b->z=source.z;b->room=source.room;b->object=297;
                b->speed=(tr3_hair_random(&rng)&255)+64;b->counter=(tr3_hair_random(&rng)&31)+32;b->flag=b->frame=0;b->flags=0x4210;
                int sprite=-1;for(unsigned k=0;k<level->sequences.count;k++){const uint8_t *s=level->sequences.data+8*k;if(tr3_u32(s)==297)sprite=tr3_i16(s+6);}
                tr3_bubble_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,8,8,id,sprite);
            }
        }
        *random=rng.random;tr3_diver_mist(tr3_spark_allocate(home_sparks,&home_spark_cursor),random,source.x,source.y,source.z,home_water_sprite);return;
    }
    if(phase==TR3_FRAME_UPV_BUBBLE || phase==TR3_FRAME_BOAT_BUBBLE){
        int id=tr3_effect_slot_create(&home_fx);if(id<0)return;home_fx.object[id]=297;Tr3Bubble *b=home_bubbles+id;
        b->x=at->x;b->y=at->y;b->z=at->z;b->room=at->room;b->object=297;b->speed=(tr3_hair_random(&rng)&255)+64;b->counter=(tr3_hair_random(&rng)&31)+32;b->flag=b->frame=0;b->flags=0x4210;
        int sprite=-1;for(unsigned k=0;k<level->sequences.count;k++){const uint8_t *s=level->sequences.data+8*k;if(tr3_u32(s)==297)sprite=tr3_i16(s+6);}
        tr3_bubble_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,phase==TR3_FRAME_BOAT_BUBBLE?16:4,8,id,sprite);*random=rng.random;return;
    }
    if(phase==TR3_FRAME_MINES_BURN){if(!((visual_tick*4)&4))for(int j=9;j<17;j++){int point[3];tr3_home_tony_point(at,index,j,point);tr3_flame_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,point[0],point[1],point[2],-1,255,home_water_sprite);}*random=rng.random;return;}
    if(phase==TR3_FRAME_LARA_BURN || phase==TR3_FRAME_LARA_GREEN_BURN){home_lara_burn(at);if(phase==TR3_FRAME_LARA_GREEN_BURN)at->burning|=2;return;}
    if(phase==TR3_FRAME_GAS_REMOVE){home_fx_kill(index);return;}
    if(phase==TR3_FRAME_KAYAK_PADDLE){tr3_ripple_create(home_ripples,&rng,at->x,at->y,at->z,index,0);*random=rng.random;return;}
    if(phase==TR3_FRAME_BOAT_SPLASH){int16_t rings[]={64,48,-384,160,(int16_t)(-128*at->fall),128,7,96,96,-256,224,(int16_t)(-64*at->fall),72,8,128,128,272,9};uint8_t setup[48]={0};int xyz[]={at->x,at->y,at->z};memcpy(setup,xyz,12);memcpy(setup+12,rings,sizeof rings);tr3_splash_create(home_splashes,setup);home_splash_cooldown=16;return;}
    if(phase==TR3_FRAME_KAYAK_SPLASH){int16_t rings[]={128,48,-384,160,(int16_t)(-32*at->fall),128,7,192,96,-256,224,(int16_t)(-16*at->fall),72,8,256,128,272,-9};uint8_t setup[48]={0};int xyz[]={at->x,at->y,at->z};memcpy(setup,xyz,12);memcpy(setup+12,rings,sizeof rings);tr3_splash_create(home_splashes,setup);home_splash_cooldown=16;return;}
    if(phase==TR3_FRAME_QUAD_EXPLOSION){home_quad_explosion(at,index,random);return;}
    if(phase==TR3_FRAME_PROJECTILE_REMOVE){
        const Tr3HomeItem *p=tr3_home_item(at,(unsigned)index);if(!p)return;
        for(int i=0;i<192;i++){Tr3Spark *s=home_sparks+i;if(s->on && (s->flags&128) && s->fx==index){s->x+=p->x;s->y+=p->y;s->z+=p->z;s->flags&=~128;}}return;
    }
    if(phase==TR3_FRAME_ROCKET_WATER){
        const Tr3HomeItem *p=tr3_home_item(at,(unsigned)index);if(!p)return;
        int16_t rings[]={16,12,-96,160,-16384,128,7,24,24,-64,224,-8192,72,8,32,32,272,9};
        uint8_t setup[48]={0};int xyz[]={p->x,at->level->rooms[p->room].top,p->z};memcpy(setup,xyz,12);memcpy(setup+12,rings,sizeof rings);tr3_splash_create(home_splashes,setup);return;
    }
    if(phase==TR3_FRAME_CARCASS_WATER){
        const Tr3HomeItem *p=tr3_home_item(at,(unsigned)index);if(!p)return;
        int16_t rings[]={16,16,-96,160,(int16_t)(-72*p->fall),128,7,24,32,-64,224,(int16_t)(-36*p->fall),72,8,32,32,272,9};
        uint8_t setup[48]={0};int xyz[]={p->x,at->level->rooms[p->room].top,p->z};memcpy(setup,xyz,12);memcpy(setup+12,rings,sizeof rings);tr3_splash_create(home_splashes,setup);return;
    }
    if(phase==TR3_FRAME_HARPOON_WATER || phase==TR3_FRAME_ROCKET_BUBBLE){
        int rocket=phase==TR3_FRAME_ROCKET_BUBBLE;
        if(!rocket && ((visual_tick*4)&15))return;const Tr3HomeItem *p=tr3_home_item(at,(unsigned)index);if(!p)return;
        int point[]={0,0,rocket?-128:0};tr3_home_object_point(p,point);
        Tr3Home probe=*at;probe.room=p->room;int room=tr3_home_visual_room(&probe,point[0],point[1],point[2]);if(room<0 || !(at->level->rooms[room].flags&1))return;
        int id=tr3_effect_slot_create(&home_fx);if(id<0)return;home_fx.object[id]=297;
        Tr3Bubble *b=home_bubbles+id;b->x=point[0];b->y=point[1];b->z=point[2];b->room=(int16_t)p->room;b->object=297;
        b->speed=(tr3_hair_random(&rng)&255)+64;b->counter=(tr3_hair_random(&rng)&31)+32;b->flag=b->frame=0;b->flags=0x4210;
        int sprite=-1;for(unsigned k=0;k<level->sequences.count;k++){const uint8_t *s=level->sequences.data+8*k;if(tr3_u32(s)==297)sprite=tr3_i16(s+6);}
        tr3_bubble_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,rocket?4:2,8,id,sprite);*random=rng.random;return;
    }
    if(phase==TR3_FRAME_GRENADE_WATER){
        const Tr3HomeItem *p=tr3_home_item(at,(unsigned)index);if(!p)return;
        int16_t rings[]={16,12,-96,160,(int16_t)(-2048-p->fall*32),128,7,24,24,-64,224,(int16_t)(-1024-p->fall*16),72,8,32,32,272,9};
        uint8_t setup[48]={0};int xyz[]={p->x,at->level->rooms[p->room].top,p->z};memcpy(setup,xyz,12);memcpy(setup+12,rings,sizeof rings);tr3_splash_create(home_splashes,setup);return;
    }
    if(phase==TR3_FRAME_CLEANUP){for(int i=home_fx.active.head,next;i>=0;i=next){next=home_fx.active.next[i];Tr3Bubble *b=home_bubbles+i;if(b->object!=329 || b->shade>=0)home_fx_kill(i);}for(int i=0;i<1024;i++)home_fire_fx[i]=-1;return;}
    if(phase==TR3_FRAME_BEGIN){Tr3Tony *tony=tr3_home_tony(at);if(tony)tony->phase=visual_tick*4;tr3_dynamic_count=0;at->hit=0;return;}
    if(phase==TR3_FRAME_BEFORE_LARA){home_death_frame(at);if(home_splash_cooldown>0)--home_splash_cooldown;return;}
    if(phase==TR3_FRAME_ITEM){
        const Tr3HomeItem *p=tr3_home_item(at,(unsigned)index);if(!p)return;
        if(p->object==337){
            if(p->visual_active && !((visual_tick*4)&15) && abs(at->x-p->x)<=16384 && abs(at->z-p->z)<=16384)
                tr3_luds_mist(tr3_spark_allocate(home_sparks,&home_spark_cursor),random,p->x,p->y,p->z,home_water_sprite);
            return;
        }
        if(p->object==305){
            if(abs(at->x-p->x)>16384 || abs(at->y-p->y)>16384 || abs(at->z-p->z)>16384)return;
            unsigned a=((unsigned)p->yaw>>3)&8190;
            if(!((visual_tick*4)&12))tr3_waterfall_mist(home_sparks,&home_spark_cursor,&rng,p->x+(tr3_visual_trig[a]*544>>12),p->y,p->z+(tr3_visual_trig[a+1]*544>>12),p->yaw>>4,home_water_sprite);
            *random=rng.random;Tr3HomeSound sound={79,p->room,p->x,p->y,p->z,0};if(at->sound_sink)at->sound_sink(at->sound_user,&sound,random);return;
        }
        if(p->object==335 || p->object==336){
            if(p->visual_active && !((visual_tick*4)&(p->object==335?12:31)) && abs(at->x-p->x)<=16384 && abs(at->z-p->z)<=16384)
                tr3_smoke_emitter_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,p->x,p->y,p->z,home_water_sprite,p->object);
            *random=rng.random;return;
        }
        if(p->object==319){
            int rgb[3];if(tr3_flicker_light(home_light_phase+index,p->visual_active,visual_tick*4,&rng,rgb) && tr3_dynamic_count<32)
                tr3_dynamic_lights[tr3_dynamic_count++]=(Tr3DynamicLight){p->x,p->y,p->z,4096,0,1,(uint8_t)rgb[0],(uint8_t)rgb[1],(uint8_t)rgb[2]};
            *random=rng.random;return;
        }
        int id=home_fire_fx[index];
        if(!p->visual_active){if(id>=0){home_fx_kill(id);home_fire_fx[index]=-1;}return;}
        if(id<0){id=tr3_effect_slot_create(&home_fx);if(id<0)return;home_fire_fx[index]=id;home_fx.object[id]=329;Tr3Bubble *b=home_bubbles+id;b->x=p->x;b->y=p->y;b->z=p->z;b->room=(int16_t)p->room;b->yaw=(int16_t)p->yaw;b->object=329;b->frame=(int16_t)(p->object==333?3:p->object==332?2:p->object==331);b->shade=b->counter=b->flag=0;b->flags=0x4210;if(p->object==332)b->flag=(int16_t)(tr3_hair_random(&rng)&63);*random=rng.random;}
        return;
    }
    if(phase==TR3_FRAME_EFFECTS){
        if(index>=0){
            int i=index;Tr3Bubble *b=home_bubbles+i;
            if(b->object==283){home_tony_fire_tick(at,index,random);return;}
            if(b->object==303){home_debris_tick(at,i,&rng);}
            else if(b->object==297){if(!tr3_bubble_tick(b,at,home_ripples,&rng))home_fx_kill(i);}
            else if(b->object==329){
                if(b->frame==1 && b->shade<0){
                    int first=tr3_hair_random(&rng);
                    if(!((visual_tick*4)&12))for(int joint=14;joint>=0;joint--){
                        int m[12];tr3_home_visual_joint(at,joint,0,m);b->x=m[3]>>14;b->y=m[7]>>14;b->z=m[11]>>14;
                        tr3_flame_spark(tr3_spark_allocate(home_sparks,&home_spark_cursor),&rng,b->x,b->y,b->z,-1,(at->burning&2)?254:255,home_water_sprite);
                    }
                    int light[]={at->x,at->y,at->z,13,(first&7)+24,((first>>4)&3)+12,0};if(at->burning&2){light[4]=(first>>2)&7;light[5]=(first&7)+24;light[6]=((first>>4)&3)+12;}home_light_event(NULL,light);
                    b->room=at->room;Tr3Home point=*at;point.x=b->x;point.y=b->y;point.z=b->z;
                    int water=tr3_home_water_height(&point);
                    if(water!=-32512 && b->y>water && !((at->level->rooms[b->room].flags&128) && (start_level==4 || start_level==18 || start_level==19))){b->shade=0;home_fx_kill(i);at->burning=0;*random=rng.random;return;}
                    *random=rng.random;Tr3HomeSound sound={150,b->room,b->x,b->y,b->z,0};
                    if(at->sound_sink)at->sound_sink(at->sound_user,&sound,random);
                    at->health=(int16_t)(at->health-7);at->hit=1;return;
                }
                int jet_length=0;
                if(b->frame==3)jet_length=tr3_flame_jet(home_sparks,&home_spark_cursor,&rng,b,visual_tick*4,at->x,at->z,home_water_sprite,start_level);
                else if(b->frame==2)tr3_flame_moving(home_sparks,&home_spark_cursor,&rng,b,visual_tick*4,at->x,at->z,home_water_sprite);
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
    home_ps1_effects_clear();
    memset(home_rain,0,sizeof home_rain);home_rain_room=0;
    memset(home_snow,0,sizeof home_snow);home_snow_room=0;
    home_fx_ptr=tr3_home_effect_slots(&home);if(!home_fx_ptr)home_fx_ptr=&home_fx_fallback;
    home_bubbles=tr3_home_effect_records(&home);if(!home_bubbles)home_bubbles=home_bubbles_fallback;
    memset(home_light_phase,0,sizeof home_light_phase);tr3_dynamic_count=0;home_spark_cursor=0;
    memset(home_ripples,0,sizeof home_ripples);memset(home_splashes,0,sizeof home_splashes);home_water_sprite=-1;home_splash_cooldown=0;
    if(!home_effects_restoring){memset(home_bubbles,0,TR3_EFFECT_COUNT*sizeof *home_bubbles);tr3_effect_slots_init(&home_fx);}for(int i=0;i<1024;i++)home_fire_fx[i]=-1;memset(home_sparks,0,sizeof home_sparks);
    for(unsigned i=0;i<level->sequences.count;i++){const uint8_t *p=level->sequences.data+8*i;if(tr3_u32(p)==296)home_water_sprite=tr3_i16(p+6);}
}
static void home_spark_extras(void *user,Tr3Spark *s){
    Tr3Home *at=user;int n=s->extras&7;for(int i=0;i<n;i++){tr3_home_explosion(at,s->x,s->y,s->z,n-1,(int8_t)s->dynamic,(s->flags&2048)?1:(s->flags&8192)?2:0,s->node);s->dynamic=255;}if(s->flags&2048)home_explosion_bubbles(at,s->x,s->y,s->z,s->node,tr3_home_sound_random(at));
}
static void home_effects_tick(void){
    if(detail_ps1_effects){
        tr3_ps1_footprints_tick(home_footprints);
        if(tr3_ps1_debris_level(start_level)){
            int lara[3]={home.x,home.y,home.z};tr3_ps1_debris_tick(home_water_debris,tr3_home_draw_random(&home),lara,tr3_home_ps1_outside,&home,&home_debris_room);
            double dx=home.target[0]-home.eye[0],dy=home.target[1]-home.eye[1],dz=home.target[2]-home.eye[2],length=sqrt(dx*dx+dy*dy+dz*dz);
            if(length>0)for(int i=0;i<256;i++){Tr3RainDrop *p=home_water_debris+i;if(p->x && p->life>16 && ((p->x-home.eye[0])*dx+((p->y>>2)-home.eye[1])*dy+(p->z-home.eye[2])*dz)<32*length)p->life=16;}
        }
    }
    int wind[2]={(tr3_visual_trig[home_hair.wind_angle]*home_hair.wind)>>12,(tr3_visual_trig[home_hair.wind_angle+1]*home_hair.wind)>>12};
    if(start_level==16 || start_level==19){int lara[3]={home.x,home.y,home.z};tr3_snow_tick(home_snow,tr3_home_draw_random(&home),lara,home.eye,wind,tr3_home_rain_outside,&home,&home_snow_room);
        /* 47b269: near-plane flakes finish fading; keep mutation on simulation clock. */
        double dx=home.target[0]-home.eye[0],dy=home.target[1]-home.eye[1],dz=home.target[2]-home.eye[2],length=sqrt(dx*dx+dy*dy+dz*dz);
        if(length>0)for(int i=0;i<256;i++){Tr3RainDrop *p=home_snow+i;if(p->x && p->life>16 && ((p->x-home.eye[0])*dx+((p->y>>2)-home.eye[1])*dy+(p->z-home.eye[2])*dz)<128*length)p->life=16;}
    }
    if(start_level==1 || start_level==9){int lara[3]={home.x,home.y,home.z};tr3_rain_tick(home_rain,tr3_home_draw_random(&home),lara,home.eye,wind,tr3_home_rain_outside,&home,&home_rain_room);}
    else if(detail_ps1_effects && tr3_ps1_extra_rain_level(start_level)){int lara[3]={home.x,home.y,home.z};tr3_ps1_rain_tick(home_rain,tr3_home_draw_random(&home),lara,home.eye,wind,tr3_home_ps1_outside,&home,&home_rain_room);}
    for(int i=0;i<192;i++)tr3_spark_tick_extra(home_sparks+i,wind,home_water_sprite,home_spark_extras,&home);
    home_explosion_lights(&home);tr3_splash_tick(home_splashes);tr3_ripple_tick(home_ripples);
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
