#ifndef TR3_HOME_QUAD_H
#define TR3_HOME_QUAD_H
#include "tr3_home_quad_dynamics.h"
#include "tr3_quad_rider.h"
static void world_quad_destroy(Tr3Home *h,Tr3HomeItem *bike);
static void world_quad_rider_explode(Tr3Home *h);
static void quad_rider_copy(Tr3Home *h,Tr3HomeItem *r,int to_item){
    if(to_item){*r=(Tr3HomeItem){.x=h->x,.y=h->y,.z=h->z,.room=h->room,.yaw=h->yaw,.state=h->state,.goal=h->goal,.animation=h->animation,.frame=h->frame,.speed=h->speed,.fall=h->fall,.gravity=h->gravity,.status=1};}
    else {h->x=r->x;h->y=r->y;h->z=r->z;h->yaw=r->yaw;h->state=r->state;h->goal=r->goal;h->animation=r->animation;h->frame=r->frame;h->speed=r->speed;h->fall=r->fall;h->gravity=r->gravity;}
}
static void world_quad_mount(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->quad_index<0 || w->course.vehicle>=0 || h->health<0)return;
    Tr3HomeItem *p=w->items+w->quad_index;if(p->status==2 || (unsigned)p->room>=h->level->room_count)return;Tr3Home probe=*h;probe.room=p->room;Sector s=actor_sector(&probe,p->x,p->y,p->z);
    if(!tr3_quad_mount(keys,p->flags,h->hands_busy,h->gravity,h->x-p->x,h->y-p->y,h->z-p->z,h->yaw,p->yaw,s.floor))return;
    const uint8_t *m=tr3_model(h->level,11);if(!m)return;
    int side=(int16_t)(tr3_angle(p->z-h->z,p->x-h->x)-p->yaw),state=side> -8190 && side<24570?23:9;
    w->course.vehicle=w->quad_index;h->hands_busy=1;set_anim(h,tr3_u16(m+16)+state,-1);h->state=h->goal=state;
    h->x=p->x;h->y=p->y;h->z=p->z;h->yaw=p->yaw;p->health=1;
    h->head_pitch=h->head_yaw=h->torso_pitch=h->torso_yaw=0;
    Tr3HomeItem r;quad_rider_copy(h,&r,1);world_animate(h->level,&r);quad_rider_copy(h,&r,0);w->quad.charge=0;p->floor=s.floor;
}
static int world_quad_step(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled || w->course.vehicle<0)return 0;
    Tr3HomeItem *p=w->items+w->course.vehicle;if(p->object!=16)return 0;Tr3Quad *q=&w->quad;
    Tr3VehiclePose v={p->x,p->y,p->z,p->pitch,p->yaw,p->roll,p->room};int slide,damage;
    int hit=quad_dynamics(h,&v,q,keys,p->speed,p->floor,&slide,&damage);h->health-=damage;
    int left[3],right[3],lf=tr3_quad_height(h,&v,550,-260,left),rf=tr3_quad_height(h,&v,550,260,right);
    Tr3Home probe=*h;probe.room=v.room;Sector sector=actor_sector(&probe,v.x,v.y,v.z);int dead=h->health<=0;
    if(dead)keys&=~15u;
    int mounting=h->state==9 || h->state==10 || h->state==23 || h->state==24;
    if(q->flags || mounting)hit=0;
    else tr3_quad_input(q,&w->quad_input,keys,v.y,sector.floor,v.yaw,&p->speed);
    q->unused34=q->velocity || q->charge?q->engine:0;
    if(q->unused34< -32768)q->unused34=-32768;else if(q->unused34>40960)q->unused34=40960;
    /* QuadBikeControl 45efa2..45f00c, before suspension and rider motion. */
    if(q->velocity || q->charge)world_sound(h,155,p->room,v.x,v.y,v.z,((uint32_t)q->unused34<<8)+0x1000004u);
    else if(!mounting || q->flags)world_sound(h,153,p->room,v.x,v.y,v.z,0);
    int16_t wheels[2];memcpy(wheels,&q->unused4,4);wheels[0]=(int16_t)(wheels[0]-(q->velocity>>2));wheels[1]=(int16_t)(wheels[1]-(q->charge>>3)-(q->velocity>>2));memcpy(&q->unused4,wheels,4);
    q->unused22=tr3_quad_suspension(lf,q->unused22,left+1);q->unused26=tr3_quad_suspension(rf,q->unused26,right+1);p->fall=(int16_t)tr3_quad_suspension(sector.floor,p->fall,&v.y);
    int average=(left[1]+right[1])>>1;
    v.pitch=(int16_t)(v.pitch+(((int16_t)tr3_angle(550,v.y-average)-(int16_t)v.pitch)>>1));
    v.roll=(int16_t)(v.roll+(((int16_t)tr3_angle(260,average-left[1])-(int16_t)v.roll)>>1));
    p->x=v.x;p->y=v.y;p->z=v.z;p->pitch=v.pitch;p->yaw=v.yaw;p->roll=v.roll;p->floor=sector.floor;
    if(!(q->flags&128)){
        p->room=h->room=sector.room;h->x=v.x;h->y=v.y;h->z=v.z;h->yaw=v.yaw;h->pitch=v.pitch;h->roll=v.roll;
        const uint8_t *m=tr3_model(h->level,11),*bike=tr3_model(h->level,16);if(!m || !bike)return 1;int base=tr3_u16(m+16);
        Tr3QuadRider r={h->state,h->goal,h->animation,h->frame,h->health,w->quad_exhaust};
        unsigned events=tr3_quad_rider(h->level,&r,q,base,keys,v.y,p->floor,p->fall,hit,dead,slide,w->quad_input.charging,tr3_quad_can_exit(h,&v,-1),tr3_quad_can_exit(h,&v,1),w->campaign_level,h->level->rooms[p->room].flags);
        h->state=r.state;h->goal=r.goal;h->animation=r.animation;h->frame=r.frame;h->health=r.health;w->quad_exhaust=r.exhaust;
        if(events&TR3_QUAD_CRASH_SOUND)home_sound_emit(h,202,0);
        if(events&TR3_QUAD_EXPLODE)world_quad_destroy(h,p);
        Tr3HomeItem rider;quad_rider_copy(h,&rider,1);world_animate(h->level,&rider);quad_rider_copy(h,&rider,0);
        p->animation=h->animation+tr3_u16(bike+16)-base;
        p->frame=h->frame+tr3_i16(h->level->animations.data+32*p->animation+16)-tr3_i16(h->level->animations.data+32*h->animation+16);
        /* 45f195: vehicle elevation; rider state IDs are not on-foot states. */
        int vehicle_camera[]={0,-5460,1536,10,0};memcpy(h->camera_control,vehicle_camera,sizeof vehicle_camera);h->camera_control_valid=1;
    }
    if((q->flags&64) && p->y==p->floor && w->course.vehicle>=0){world_quad_rider_explode(h);world_quad_destroy(h,p);return 0;}
    if((h->state==10 || h->state==24) && h->frame==tr3_i16(anim(h)+18)){
        h->yaw=(int16_t)(h->yaw+(h->state==24?16384:-16384));set_anim(h,11,-1);h->state=h->goal=2;
        h->x-=(512*sine(h->yaw))>>14;h->z-=(512*sine(h->yaw+16384))>>14;h->pitch=h->roll=h->hands_busy=0;w->course.vehicle=-1;
    }
    if(w->course.vehicle>=0)world_triggers(h,p->room);return 1;
}
#endif
