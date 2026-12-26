#include "../../shared/controls/flare_throw.h"
/* Owned executable: CreateFlare 44bd90, draw/undraw 44bfd0/44c150,
   FlareControl 44c440 and projectile terrain response 44afb0. */
static int world_flare_light(Tr3Home *h,const int point[3],int age){
    HomeWorld *w=h->level->home_world;int light[7];int lit=tr3_flare_light(&w->control_random,point,age,light);
    if(light[3] && w->flare_light_count<32)memcpy(w->flare_lights[w->flare_light_count++],light,sizeof light);
    if(light[3] && h->light_sink)h->light_sink(h->sound_user,light);
    return lit;
}
static void world_flare_point(const Tr3Home *h,int point[3]){
    int m[12],v[]={point[0],point[1],point[2]};tr3_home_visual_joint(h,13,0,m);
    for(int i=0;i<3;i++)point[i]=(int)(((int64_t)m[i*4]*v[0]+(int64_t)m[i*4+1]*v[1]+(int64_t)m[i*4+2]*v[2]+m[i*4+3])>>14);
}
void tr3_home_object_point(const Tr3HomeItem *item,int point[3]){
    HomeJoint m={{{16384,0,0},{0,16384,0},{0,0,16384}},{0,0,0}};
    joint_rotate(&m,1,item->yaw);joint_rotate(&m,0,item->pitch);joint_rotate(&m,2,item->roll);
    joint_translate(&m,point[0],point[1],point[2]);int origin[]={item->x,item->y,item->z};
    for(int i=0;i<3;i++)point[i]=origin[i]+(int)(m.t[i]>>14);
}
static void world_flare_burn(Tr3Home *h,int room,const int point[3]){
    HomeWorld *w=h->level->home_world;int water=h->level->rooms[room].flags&1;
    world_sound(h,12,room,point[0],point[1],point[2],water?1:0x2000004);
    if(water && tr3_nav_random(&w->control_random)<16384){
        int b[]={point[0],point[1],point[2],room};
        if(h->bubble_sink)h->bubble_sink(h->sound_user,b,1,&w->control_random);
        if(h->bubble_events<4)memcpy(h->bubble_points[h->bubble_events++],b,sizeof b);
    }
}
static void world_flare_held(Tr3Home *h){
    HomeWorld *w=h->level->home_world;Tr3Flare *f=&w->flare;
    int point[]={11,32,41};world_flare_point(h,point);f->lit=world_flare_light(h,point,f->age);
    if(f->age<900){f->age++;int at[]={h->x,h->y,h->z};world_flare_burn(h,h->room,at);}
    /* 44bbb3 tests Lara's shared gun/hand status, not only the flare's
       arm state. Let the interaction release her hands before discarding. */
    else if(!f->status && !h->hands_busy)f->status=3;
}
static void world_flare_spawn(Tr3Home *h,int thrown){
    HomeWorld *w=h->level->home_world;unsigned n=h->level->items.count;
    while(n<w->count && w->items[n].status!=3)n++;
    if(n==w->count){if(w->count>=world_capacity(h->level))return;w->count++;}
    Tr3HomeItem *p=w->items+n;memset(p,0,sizeof *p);p->object=179;p->health=256;p->other_room=-1;p->linked_room=-1;
    int point[]={-16,32,42};world_flare_point(h,point);
    Sector at=actor_sector(h,point[0],point[1],point[2]);p->room=at.room;
    p->x=point[0];p->y=point[1];p->z=point[2];p->yaw=(int16_t)(h->yaw-(thrown?0:8192));
    if(at.floor<point[1]){p->x=h->x;p->z=h->z;p->yaw=h->yaw;p->room=h->room;}
    p->speed=(int16_t)(h->speed+(thrown?50:10));p->fall=(int16_t)(h->fall+(thrown?-50:50));
    const uint8_t *model=tr3_model(h->level,179);p->animation=model?tr3_u16(model+16):0;p->frame=tr3_u16(h->level->animations.data+32*p->animation+16);
    p->age=w->flare.age;int pos[]={p->x,p->y,p->z};p->visual_active=world_flare_light(h,pos,p->age);
    world_activate(w,p);world_link_room(w,p);
}
static void world_flare_bounce(Tr3Home *h,Tr3HomeItem *p,int ox,int oy,int oz){
    Tr3Home q=*h;q.room=p->room;Sector old=actor_sector(&q,ox,oy,oz),at=actor_sector(&q,p->x,p->y,p->z);
    int xc=(ox>>10)!=(p->x>>10),zc=(oz>>10)!=(p->z>>10);
    if(p->y>=at.floor){
        int slope=at.type==2 || at.type==3,tx=at.tilt_x,tz=at.tilt_z,yaw=(uint16_t)p->yaw;
        int uphill=slope && old.floor<at.floor && ((tx<0 && yaw>=32768) || (tx>0 && yaw<=32768) || (tz<0 && yaw>=16384 && yaw<=49152) || (tz>0 && (yaw<=16384 || yaw>=49152)));
        if(oy>at.floor+32 && !uphill && (xc || zc)){
            int xface=xc && (!zc || abs(ox-p->x)<abs(oz-p->z));
            p->yaw=(int16_t)(xface?-p->yaw:32768-p->yaw);p->speed>>=1;p->x=ox;p->y=oy;p->z=oz;
        }else if(!slope){
            if(p->fall>16){if(p->object==311)p->fall=(p->fall>>1)-p->fall;else{p->fall=-(p->fall>>2);if(p->fall< -100)p->fall=-100;}}
            else if(p->fall>0){p->fall=0;p->speed-=p->object==311?1:3;if(p->object==311){p->required=1;p->pitch=0;}if(p->speed<0)p->speed=0;}
            p->y=at.floor;
        }else{
            p->speed-=p->speed>>2;
            int target=0,reflect=0,amount=0,reflected=0;
            if(abs(tx)-abs(tz)>=2){target=tx<0?16384:49152;reflect=tx<0?yaw>32768:yaw<32768;amount=2*abs(tx);reflected=65535-yaw;}
            else if(abs(tz)-abs(tx)>=2){target=tz<0?0:32768;reflect=tz<0?(yaw>16384 && yaw<49152):(yaw<16384 || yaw>49152);amount=2*abs(tz);reflected=32767-yaw;}
            else if(tx && tz){
                target=tx<0?(tz<0?8192:24576):(tz<0?57344:40960);amount=abs(tx)+abs(tz);
                if(tx<0 && tz<0)reflect=yaw>24576 && yaw<57344;
                else if(tx<0)reflect=yaw<8192 || yaw>40960;
                else if(tz>0)reflect=yaw<24576 || yaw>57344;
                else reflect=yaw>8192 && yaw<40960;
                reflected=(tx<0)==(tz<0)?49151-yaw:16383-yaw;
            }
            if(reflect){p->yaw=(int16_t)reflected;if(p->fall>0)p->fall=-(p->fall>>1);}
            else{
                if(p->speed<32){p->speed+=amount;int diff=(int16_t)(target-yaw);p->yaw=(int16_t)(abs(diff)<4096?target:yaw+(diff>0?4096:diff<0?-4096:0));}
                p->fall=p->fall>0?-(p->fall>>1):0;
            }
            p->x=ox;p->y=oy;p->z=oz;
        }
    }else if(p->y<at.ceiling){
        if(oy<at.ceiling && (xc || zc)){p->yaw=(int16_t)(xc?-p->yaw:32768-p->yaw);p->speed>>=1;p->x=ox;p->y=oy;p->z=oz;}
        else p->y=at.ceiling;
        if(p->fall<0)p->fall=-p->fall;
    }
    at=actor_sector(&q,p->x,p->y,p->z);if(at.room>=0)p->room=at.room;world_link_room(h->level->home_world,p);
}
static void world_flare_control(Tr3Home *h,Tr3HomeItem *p){
    if(h->level->rooms[p->room].flags&128){world_deactivate(h->level->home_world,p);p->status=3;return;}
    if(p->fall){p->pitch=(int16_t)(p->pitch+546);p->roll=(int16_t)(p->roll+910);}else p->pitch=p->roll=0;
    int ox=p->x,oy=p->y,oz=p->z;
    p->x+=(p->speed*sine(p->yaw))>>14;p->z+=(p->speed*sine(p->yaw+16384))>>14;
    if(h->level->rooms[p->room].flags&1){p->fall+=(5-p->fall)/2;p->speed+=(5-p->speed)/2;}else p->fall=(int16_t)(p->fall+6);
    p->y+=p->fall;world_flare_bounce(h,p,ox,oy,oz);
    if(p->age>=900 && !p->fall && !p->speed){p->status=3;world_deactivate(h->level->home_world,p);return;}
    if(p->age<900)p->age++;int point[]={p->x,p->y,p->z};p->visual_active=world_flare_light(h,point,p->age);
    if(p->visual_active)world_flare_burn(h,p->room,point);
}
static int world_flare_arm(const Tr3Home *h){
    static const int states[]={0,2,4,6,7,16,20,22,21,65,39,40,41,71};
    for(unsigned i=0;i<sizeof states/sizeof *states;i++)if(h->state==states[i])return 1;
    return world_vehicle(h)>=0;
}
static void world_flares(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;Tr3Flare *f=&w->flare;
    if((keys&TR3_FLARE) && w->flare_count && !f->equipped && w->pistols.status==4){f->pending=1;w->pistols.status=3;}
    if(!f->equipped && ((keys&TR3_FLARE) || f->pending) && !h->hands_busy && !w->pistols.status && w->flare_count && h->health>0){f->equipped=1;f->status=2;f->frame=0;f->pending=0;}
    if(!f->equipped || f->status || h->hands_busy || h->health<=0 || world_vehicle(h)>=0)f->throw_pending=0;
    if(!f->equipped)return;
    if(((keys&32) || w->gun_request) && !f->status && !h->hands_busy && w->pistols_owned && !(h->state==71 && w->gun_request>=4)){world_flare_spawn(h,0);memset(f,0,sizeof *f);return;}
    if(h->health<=0){f->status=0;return;}
    if(!f->status && !h->hands_busy && world_vehicle(h)<0 &&
       tomb_flare_throw(&f->throw_pending,keys&TR3_FLARE,f->frame))f->status=3;
    if(f->status==2 || f->status==5){
        if(h->state==67 || h->state==39){world_flare_held(h);f->control=0;f->frame=93;}
        else{
            f->control=1;f->frame++;
            if(f->frame<33 || f->frame>94)f->frame=33;
            else if(f->frame==46){f->mesh=1;if(w->flare_count>0)w->flare_count--;}
            else if(f->frame>=72 && f->frame<=93){if(f->frame==72){f->age=0;world_sound(h,11,h->room,h->x,h->y,h->z,(h->level->rooms[h->room].flags&1)?1:0);}world_flare_held(h);}
            else if(f->frame==94){f->status=0;f->frame=0;world_flare_held(h);}
        }
    }else if(f->status==3){
        f->control=1;
        if(h->goal==2 && world_vehicle(h)<0){
            if(h->animation==103){int state=h->state;set_anim(h,189,tr3_i16(h->level->animations.data+32*189+16)+f->frame);h->state=state;f->body_frame=h->frame;}
            if(h->animation==189){f->control=0;if(f->body_frame>=tr3_i16(h->level->animations.data+32*189+16)+31){memset(f,0,sizeof *f);set_anim(h,11,-1);h->goal=2;h->hands_busy=0;return;}f->body_frame++;}
        }else if(h->state==2 && world_vehicle(h)<0)set_anim(h,11,-1);
        if(!f->frame)f->frame=1;
        else if(f->frame>=72 && f->frame<95){if(++f->frame==94)f->frame=1;}
        else if(f->frame>=1 && f->frame<33){
            f->frame++;if(f->frame==21){world_flare_spawn(h,1);f->mesh=0;}
            else if(f->frame==33){memset(f,0,sizeof *f);h->hands_busy=0;return;}
        }else if(f->frame>=95 && f->frame<110){if(++f->frame==110)f->frame=1;}
        if(f->frame>=1 && f->frame<21)world_flare_held(h);
    }else{
        int control=world_flare_arm(h);
        /* Keep counting down even if Lara starts running again. */
        if(f->throw_pending){f->control=control;f->frame=(f->frame==109)?0:f->frame+1;}
        else if(!control)f->control=0;
        else if(!f->control){f->control=1;f->frame=95;}
        else if(f->frame && ++f->frame==110)f->frame=0;
        world_flare_held(h);
    }
    if(!h->hands_busy || h->hands_busy==2 || h->hands_busy==3 || h->hands_busy==5)h->hands_busy=f->status;
}
int tr3_home_flare_pose(const Tr3Home *h,int out[4]){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled || !w->flare.equipped)return 0;
    const uint8_t *m=tr3_model(h->level,10);if(!m)return 0;
    out[0]=w->flare.frame;out[1]=tr3_flare_animation(tr3_u16(m+16),out[0]);out[2]=w->flare.control;out[3]=w->flare.mesh;return 1;
}
int tr3_home_flare_lights(const Tr3Home *h,const int (**out)[7]){HomeWorld *w=h->level->home_world;*out=w?w->flare_lights:NULL;return w && w->enabled?w->flare_light_count:0;}
unsigned tr3_home_item_count(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled?w->count:h->level->items.count;}
int tr3_home_flare_burning(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w && w->enabled && w->flare.equipped && w->flare.mesh && w->flare.lit;}
