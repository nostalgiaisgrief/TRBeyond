/* Lara movement and animation dispatch for Home.
   PC functions: above-water driver 43e800, animation dispatcher 44d2a0,
   chase target 4198fc and camera orbit 417ca3. Units are original game units. */
#include "tr3_home.h"
#include "tr3_cold.h"
#include "tr3_poison.h"
#include "tr3_death.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static void home_sound_emit(Tr3Home *h,int id,unsigned flags){
    Tr3HomeSound event={id,h->room,h->x,h->y,h->z,flags};
    if(h->sound_sink)h->sound_sink(h->sound_user,&event,tr3_home_sound_random(h));
    if(h->sound_count<16){h->sound_flags[h->sound_count]=flags;h->sounds[h->sound_count++]=id;}
}

static int sine(int angle){
    unsigned a=(unsigned)angle&65535;
    unsigned phase=a&32767;
    if(phase>16384)phase=32768-phase;
    int value=(int)lround(sin((phase&~15u)*0.00009587379924285257)*16384);
    return a>=32768?-value:value;
}
static const uint8_t *anim(const Tr3Home *h){
    return h->level->animations.data+32*h->animation;
}
static void set_anim(Tr3Home *h,int id,int frame){
    if((unsigned)id>=h->level->animations.count)return;
    h->animation=id;
    const uint8_t *a=anim(h);
    h->frame=frame<0?tr3_u16(a+16):frame;
    h->state=tr3_u16(a+6);
}
static void end_commands(Tr3Home *h,const uint8_t *a){
    unsigned at=tr3_u16(a+30);
    static const int args[]={0,3,2,0,0,2,2};
    for(unsigned n=0;n<tr3_u16(a+28) && at<h->level->commands.count;n++){
        const uint8_t *p=h->level->commands.data+2*at;
        unsigned op=tr3_u16(p);
        if(op>=sizeof args/sizeof *args || at+1+args[op]>h->level->commands.count)return;
        if(op==2){h->fall=h->jump_velocity?h->jump_velocity:tr3_i16(p+2);h->jump_velocity=0;h->speed=tr3_i16(p+4);h->gravity=1;}
        if(op==3)h->hands_busy=0;
        if(op==1){
            int x=tr3_i16(p+2),z=tr3_i16(p+6);
            h->x+=(x*sine(h->yaw+16384)+z*sine(h->yaw))>>14;
            h->z+=(z*sine(h->yaw+16384)-x*sine(h->yaw))>>14;
            h->y+=tr3_i16(p+4);
        }
        at+=1+args[op];
    }
}
static int water_height(const Tr3Home *h);
static void animation_sounds(Tr3Home *h){
    const uint8_t *a=anim(h);unsigned at=tr3_u16(a+30);
    static const int words[]={0,3,2,0,0,2,2};
    for(unsigned n=0;n<tr3_u16(a+28) && at<h->level->commands.count;n++){
        unsigned op=tr3_u16(h->level->commands.data+2*at++);
        if(op>=7 || at+words[op]>h->level->commands.count)return;
        const uint8_t *p=h->level->commands.data+2*at;at+=words[op];
        if(op==6 && tr3_u16(p)==h->frame && (tr3_u16(p+2)&0x3fff)==32 && h->frame_sink)
            h->frame_sink(h->sound_user,h,TR3_FRAME_FOOTPRINT,tr3_u16(p+2)&0xc000,tr3_home_draw_random(h));
        if(op==6 && tr3_u16(p)==h->frame && (tr3_u16(p+2)&0x3fff)==12)h->hands_busy=0;
        if(op==6 && tr3_u16(p)==h->frame && (tr3_u16(p+2)&0x3fff)==0){
            /* Turn180 effect, original 42ece0. */
            h->yaw=(int16_t)(h->yaw+32768);h->pitch=-h->pitch;
        }
        if(op==6 && tr3_u16(p)==h->frame && (tr3_u16(p+2)&0x3fff)==3 && h->bubble_events<4){
            int m[12],*point=h->bubble_points[h->bubble_events++];tr3_home_visual_joint(h,14,0,m);
            for(int i=0;i<3;i++)point[i]=(int)(((int64_t)m[i*4+1]*-4+(int64_t)m[i*4+2]*64+m[i*4+3])>>14);
            point[3]=h->room;home_sound_emit(h,37,1);
            uint32_t *seed=tr3_home_sound_random(h);*seed=*seed*0x41c64e6du+12345u;
            int count=((*seed>>10)&3)+2;
            if(h->bubble_sink)h->bubble_sink(h->sound_user,point,count,seed);
        }
        if(op==5 && tr3_u16(p)==h->frame){
            unsigned sound=tr3_u16(p+2),condition=sound&0xc000;
            int surface=water_height(h),submerged=surface!=-32512 && surface<h->y;
            if(condition==0x4000 && submerged)continue;
            if(condition==0x8000 && (!submerged || (h->level->rooms[h->room].flags&128)))continue;
            home_sound_emit(h,sound&0x3fff,2);
        }
    }
}
static void advance(Tr3Home *h){
    const uint8_t *a=anim(h);
    h->frame++;
    unsigned first=tr3_u16(a+26),count=tr3_u16(a+24);
    if(h->state!=h->goal && first+count<=h->level->changes.count){
        for(unsigned i=0;i<count;i++){
            const uint8_t *change=h->level->changes.data+(first+i)*6;
            if(tr3_u16(change)!=h->goal)continue;
            unsigned n=tr3_u16(change+2),base=tr3_u16(change+4);
            for(unsigned j=0;j<n && base+j<h->level->ranges.count;j++){
                const uint8_t *r=h->level->ranges.data+(base+j)*8;
                if(h->frame>=tr3_i16(r) && h->frame<=tr3_i16(r+2)){
                    set_anim(h,tr3_u16(r+4),tr3_u16(r+6));animation_sounds(h);return;
                }
            }
        }
    }
    if(h->frame>tr3_u16(a+18)){
        end_commands(h,a);set_anim(h,tr3_u16(a+20),tr3_u16(a+22));
    }
    animation_sounds(h);
}
#include "tr3_home_world.h"
typedef struct {int room,floor,ceiling;unsigned pit,sky;int tilt_x,tilt_z,climb,monkey,base_floor,base_ceiling,pit_split,sky_split,type;} Sector;
static Sector sector_read(const Tr3Level *l,int room,int x,int z,int horizontal){
    for(unsigned hops=0;hops<l->room_count && (unsigned)room<l->room_count;hops++){
        const Tr3Room *r=l->rooms+room;
        int sx=(x-r->x)>>10,sz=(z-r->z)>>10;
        if(r->nx<3 || r->nz<3)break;
        /* GetFloor 420a9d clamps border sectors before following wall portals. */
        if(!horizontal){if((unsigned)sx>=r->nx || (unsigned)sz>=r->nz)break;}
        else if(sz<=0 || sz>=r->nz-1){
            sz=sz<=0?0:r->nz-1;if(sx<1)sx=1;if(sx>r->nx-2)sx=r->nx-2;
        }else{if(sx<0)sx=0;if(sx>=r->nx)sx=r->nx-1;}
        const uint8_t *s=r->sectors.data+(sx*r->nz+sz)*8;
        if(world_closed(l,s))return (Sector){room,-32512,-32512,255,255,0,0,0,0,-32512,-32512,0,0,0};
        int base_floor=world_block_floor(l,s,(int8_t)s[5]*256);
        int floor=base_floor,ceiling=(int8_t)s[7]*256,next=-1;
        int death_height=l->home_world?tr3_death_height(((HomeWorld *)l->home_world)->campaign_level):0;
        /* GetHeight 420ea1 substitutes a deep floor for the authored void. */
        floor=tr3_death_floor(floor,death_height);
        int tx=0,tz=0,climb=0,monkey=0,pit_split=0,sky_split=0,type=0;
        unsigned index=tr3_u16(s);
        while(index && index<l->floors.count){
            unsigned cmd=tr3_u16(l->floors.data+2*index++),kind=cmd&31;
            if(kind==6 || kind==19){if(kind==6)climb=(cmd>>8)&15;else monkey=1;if(cmd&32768)break;continue;}
            if(index>=l->floors.count)break;
            int arg=tr3_u16(l->floors.data+2*index);
            if(kind==1){if(horizontal){next=arg;break;}index++;}
            if(kind==2 || kind==3 || (kind>=7 && kind<=18)){
                index++;
                if(kind==2){
                    tx=(int8_t)arg;tz=(int8_t)(arg>>8);
                    type=floor==-32512?0:(abs(tx)>2 || abs(tz)>2?2:1);
                    if(floor!=-32512){
                        floor+=tx<0?-(tx*(x&1023)>>2):(tx*(1023-(x&1023))>>2);
                        floor+=tz<0?-(tz*(z&1023)>>2):(tz*(1023-(z&1023))>>2);
                    }
                }else if(kind==3){
                    int cx=(int8_t)arg,cz=(int8_t)(arg>>8);
                    if(ceiling!=-32512){
                        ceiling+=cz<0?(cz*(z&1023)>>2):-(cz*(1023-(z&1023))>>2);
                        ceiling+=cx<0?(cx*(1023-(x&1023))>>2):-(cx*(x&1023)>>2);
                    }
                }else{
                    /* Original 420f25 / 421f37: two planes, signed five-bit
                       height offsets and four corner nibbles. */
                    int is_floor=kind==7 || kind==8 || (kind>=11 && kind<=14);
                    int diagonal=kind==7 || kind==9 || kind==11 || kind==12 || kind==15 || kind==16;
                    int first=diagonal?(x&1023)<=1024-(z&1023):(x&1023)<=(z&1023);
                    int offset=(cmd>>(first?10:5))&31;if(offset&16)offset-=32;
                    int a=arg&15,b=(arg>>4)&15,c=(arg>>8)&15,d=(arg>>12)&15,cx,cz;
                    if(is_floor){
                        if(diagonal){cz=first?c-b:d-a;cx=first?a-b:d-c;}
                        else{cz=first?c-b:d-a;cx=first?d-c:a-b;}
                        tx=cx;tz=cz;
                        type=floor==-32512?0:(abs(tx)>2 || abs(tz)>2?3:4);
                        if(floor!=-32512){
                            floor+=offset*256;
                            floor+=cx<0?-(cx*(x&1023)>>2):(cx*(1023-(x&1023))>>2);
                            floor+=cz<0?-(cz*(z&1023)>>2):(cz*(1023-(z&1023))>>2);
                        }
                        if(kind>=11)pit_split=(first==(kind==11 || kind==13))?-1:1;
                    }else{
                        a=-a;b=-b;c=-c;d=-d;
                        if(diagonal){cz=first?c-b:d-a;cx=first?d-c:a-b;}
                        else{cz=first?c-b:d-a;cx=first?a-b:d-c;}
                        if(ceiling!=-32512){
                            ceiling+=offset*256;
                            ceiling+=cz<0?(cz*(z&1023)>>2):-(cz*(1023-(z&1023))>>2);
                            ceiling+=cx<0?(cx*(1023-(x&1023))>>2):-(cx*(x&1023)>>2);
                        }
                        if(kind>=15)sky_split=(first==(kind==15 || kind==17))?-1:1;
                    }
                }
            }else if(kind==4){
                index++;
                if(((cmd>>8)&63)==2 || ((cmd>>8)&63)==3 || ((cmd>>8)&63)==4)index++;
                while(index<l->floors.count){
                    unsigned action=tr3_u16(l->floors.data+2*index++);
                    if(((action>>10)&31)==1 && index<l->floors.count)action=tr3_u16(l->floors.data+2*index++);
                    if(action&32768)break;
                }
            }
            if(cmd&32768)break;
        }
        if(next<0)return (Sector){room,floor,ceiling,s[4],s[6],tx,tz,climb,monkey,base_floor,(int8_t)s[7]*256,pit_split,sky_split,type};
        room=next;
    }
    return (Sector){-1,-32512,-32512,255,255,0,0,0,0,-32512,-32512,0,0,0};
}
static Sector sector(const Tr3Level *l,int room,int x,int z){return sector_read(l,room,x,z,1);}
/* PC GetFloor selects the actor's room by height. GetHeight and GetCeiling
   can still find the actual surface several rooms below or above that room. */
static Sector actor_sector(const Tr3Home *h,int x,int y,int z){
    Sector at=sector(h->level,h->room,x,z);
    for(unsigned i=0;i<h->level->room_count && at.room>=0;i++){
        const Tr3Room *r=h->level->rooms+at.room;
        unsigned link=255;
        if(y>=at.base_floor){
            if(at.pit_split!=1 && (at.pit_split!=-1 || y>=r->bottom))link=at.pit;
        }
        else if(y<at.base_ceiling && at.sky_split!=1 && (at.sky_split!=-1 || y<r->top))link=at.sky;
        if(link==255)break;
        at=sector_read(h->level,link,x,z,0);
    }
    Sector low=at,high=at;
    for(unsigned i=0;i<h->level->room_count && low.pit!=255 && low.pit_split!=1;i++)low=sector_read(h->level,low.pit,x,z,0);
    /* 421e0e keeps testing the initial sector's ceiling split while following
       sky links; testing each intermediate split changes stacked-room heights. */
    for(unsigned i=0;i<h->level->room_count && high.sky!=255 && at.sky_split!=1;i++)high=sector_read(h->level,high.sky,x,z,0);
    at.climb=low.climb;at.monkey=low.monkey;at.floor=low.floor;at.ceiling=high.ceiling;at.tilt_x=low.tilt_x;at.tilt_z=low.tilt_z;at.type=low.type;
    world_object_heights(h,low.room,x,y,z,&at.floor,&at.ceiling,&at.type,NULL);
    return at;
}
#include "tr3_home_collision.h"
/* IsRoomOutside 4233b0, using the room order of the 4666c0 spatial lists. */
static int home_weather_outside(void *user,int x,int y,int z,int *last_room,int ps1){
    const Tr3Home *h=user;int candidate=-1,count=0;
    if(x<0 || z<0 || x>=108*1024 || z>=108*1024)return -2;
    int cx=(x>>12)*4096,cz=(z>>12)*4096;
    for(unsigned i=0;i<h->level->room_count && i<255;i++){
        const Tr3Room *r=h->level->rooms+i;
        if(cx+4096<=r->x+1024 || cx>=r->x+((int)r->nx-1)*1024 || cz+4096<=r->z+1024 || cz>=r->z+((int)r->nz-1)*1024)continue;
        if(count++>=64)break;
        if(candidate<0 && y>r->top && y<r->bottom && x>r->x+1024 && x<r->x+((int)r->nx-1)*1024 && z>r->z+1024 && z<r->z+((int)r->nz-1)*1024)candidate=(int)i;
    }
    /* The owned lookup reads a single-room encoded entry as an offset into
       the FF-filled table. Preserve that rejection (verified on both maps). */
    if(candidate<0 || (!ps1 && count==1))return -2;
    Tr3Home query=*h;query.room=candidate;Sector at=actor_sector(&query,x,y,z);
    if(at.floor==-32512 || y>at.floor || y<at.ceiling)return -2;
    int flags=h->level->rooms[candidate].flags;
    if(!(flags&33))return (unsigned)*last_room<h->level->room_count && (h->level->rooms[*last_room].flags&1)?-4:-3;
    *last_room=candidate;return flags&1?2:1;
}
int tr3_home_rain_outside(void *user,int x,int y,int z,int *last_room){return home_weather_outside(user,x,y,z,last_room,0);}
int tr3_home_ps1_outside(void *user,int x,int y,int z,int *last_room){return home_weather_outside(user,x,y,z,last_room,1);}
int tr3_home_footprint(const Tr3Home *h,int foot,int point[3]){
    /* PS1 GetLaraJointPos 18648 takes semantic joint IDs: ID 5 walks
       bone offsets 04/14/24 (mesh 3), ID 6 walks 34/44/54 (mesh 6).
       These are not the draw-skeleton mesh indices used by this API. */
    int m[12];tr3_home_visual_joint(h,foot==0x4000?3:6,0,m);
    for(int i=0;i<3;i++)point[i]=m[i*4+3]>>14;
    Sector at=actor_sector(h,point[0],point[1],point[2]);
    const uint8_t *s=world_sector(h->level,at.room,point[0],point[2]);
    if(!s || (tr3_u16(s+2)&15)>=5 || at.floor==-32512)return 0;
    Sector low=sector(h->level,at.room,point[0],point[2]);
    for(unsigned i=0;i<h->level->room_count && low.pit!=255 && low.pit_split!=1;i++)low=sector_read(h->level,low.pit,point[0],point[2],0);
    int support=0;world_object_heights(h,low.room,point[0],point[1],point[2],&low.floor,&low.ceiling,&low.type,&support);
    if(support)return 0;point[1]=at.floor;return 1;
}
int tr3_home_floor(const Tr3Home *h,int x,int y,int z){return actor_sector(h,x,y,z).floor;}
int tr3_home_ceiling(const Tr3Home *h,int x,int y,int z){return actor_sector(h,x,y,z).ceiling;}
int tr3_home_visual_room(const Tr3Home *h,int x,int y,int z){return actor_sector(h,x,y,z).room;}
int tr3_home_water_height(const Tr3Home *h){return water_height(h);}
static int static_contact(const Tr3Home *h,int room_id,int x,int z,int height,int *shift_x,int *shift_z){
    if(room_id<0)return 0;
    const Tr3Room *room=h->level->rooms+room_id;
    for(unsigned i=0;i<room->statics.count;i++){
        const uint8_t *p=room->statics.data+i*20;
        for(unsigned j=0;j<h->level->statics.count;j++){
            const uint8_t *m=h->level->statics.data+32*j;
            if(tr3_u32(m)!=tr3_u16(p+18) || (tr3_u16(m+30)&1))continue;
            int dx=x-tr3_i32(p),dz=z-tr3_i32(p+8),yaw=tr3_u16(p+12);
            int lx=(dx*sine(yaw+16384)-dz*sine(yaw))>>14;
            int lz=(dz*sine(yaw+16384)+dx*sine(yaw))>>14;
            int y=h->y-tr3_i32(p+4);
            if(lx>tr3_i16(m+18)-100 && lx<tr3_i16(m+20)+100 &&
               lz>tr3_i16(m+26)-100 && lz<tr3_i16(m+28)+100 &&
               y>tr3_i16(m+22) && y-height<tr3_i16(m+24)){
                int shifts[]={tr3_i16(m+18)-100-lx,tr3_i16(m+20)+100-lx,
                              tr3_i16(m+26)-100-lz,tr3_i16(m+28)+100-lz};
                int best=0;
                for(int k=1;k<4;k++)if(abs(shifts[k])<abs(shifts[best]))best=k;
                int a=yaw+(best<2?16384:0);
                *shift_x=(shifts[best]*sine(a))>>14;*shift_z=(shifts[best]*sine(a+16384))>>14;
                return 1;
            }
            break;
        }
    }
    return 0;
}
static int open_ground(const Tr3Home *h,int x,int z,int check_statics){
    Sector s=actor_sector(h,x,h->y-381,z);
    int dx,dz;
    int may_fall=h->state==1 || h->state==5 || h->state==23 || h->state==45 || h->state==73;
    int height=h->state==71 || (h->state>=80 && h->state<=86)?400:762;
    return s.room>=0 && s.floor!=-32512 && s.floor-h->y>=-384 && (may_fall || s.floor-h->y<=384) && s.floor-s.ceiling>=height &&
           (!check_statics || !static_contact(h,s.room,x,z,height,&dx,&dz));
}
const uint8_t *tr3_home_frame(const Tr3Home *h){
    const uint8_t *a=anim(h);
    if(!a[4] || h->frame<tr3_u16(a+16))return NULL;
    size_t off=tr3_u32(a)+(size_t)((h->frame-tr3_u16(a+16))/a[4])*a[5]*2;
    return off+18<=h->level->frames.count*2u?h->level->frames.data+off:NULL;
}
#include "tr3_home_camera.h"
#include "tr3_home_look.h"
#include "tr3_home_fixed_camera.h"
static void camera(Tr3Home *h,int reset){
    if(!h->camera_control_valid)camera_control(h);
    if(reset){int initial[]={0,-1820,1536,10,0};memcpy(h->camera_control,initial,sizeof initial);}
    HomeWorld *w=h->level->home_world;
    if(w && w->enabled && w->camera_defer && !reset)return;
    /* ControlPhase 4203b8: hair precedes CalculateCamera. */
    if(!reset && h->before_camera)h->before_camera(h->sound_user);
    /* CalculateCamera 419961: non-positional underwater loop, old camera room. */
    if(!reset && h->sound_sink && (unsigned)h->camera_room<h->level->room_count && (h->level->rooms[h->camera_room].flags&1)){
        Tr3HomeSound event={60,-1,0,0,0,2};h->sound_sink(h->sound_user,&event,tr3_home_sound_random(h));
    }
    if(!reset && home_fixed_camera(h))return;
    int fixed_return=w && w->enabled && w->fixed_return;
    if(fixed_return)h->camera_key[0]=INT_MIN;
    const uint8_t *f=tr3_home_frame(h);
    int top=f?tr3_i16(f+4):-775,bottom=f?tr3_i16(f+6):0;
    int near=f?tr3_i16(f+8):0,far=f?tr3_i16(f+10):0;
    const uint8_t *a=anim(h);
    int rate=a[4],elapsed=h->frame-tr3_u16(a+16),fraction=rate?elapsed%rate:0;
    if(f && fraction){
        const uint8_t *next=f+a[5]*2;
        int remaining=tr3_u16(a+18)-elapsed+fraction;
        if(remaining<rate)rate=remaining;
        if(rate>0 && next+18<=h->level->frames.data+h->level->frames.count*2){
            top+=(tr3_i16(next+4)-top)*fraction/rate;
            bottom+=(tr3_i16(next+6)-bottom)*fraction/rate;
            near+=(tr3_i16(next+8)-near)*fraction/rate;
            far+=(tr3_i16(next+10)-far)*fraction/rate;
        }
    }
    int target[]={h->x,h->y+bottom+((3*(top-bottom))>>2),h->z};
    if(h->looking){h->target[1]+=(target[1]-256-h->target[1])>>2;camera_look(h);h->camera_last_look=1;return;}
    h->look_cached=0;
    if(w && w->enabled && (w->pistols.status==2 || w->pistols.status==4))target[1]-=256;
    if(h->camera_control[4]==1 && f){
        int center=(near+far)/2;
        target[0]+=(center*sine(h->yaw))>>14;target[2]+=(center*sine(h->yaw+16384))>>14;
    }
    for(int i=0;i<3;i++)h->target[i]=(reset || fixed_return || h->camera_last_look)?target[i]:h->target[i]+((target[i]-h->target[i])>>2);
    if(h->camera_last_look)h->camera_key[0]=INT_MIN;
    camera_chase(h,reset);
    h->camera_last_look=0;
    if(w)w->fixed_return=0;
}
int tr3_home_init(Tr3Home *h,Tr3Level *l){
    if(l && l->home_world){HomeWorld *w=l->home_world;if(w->flipped){Tr3Home restore={.level=l};world_flip(&restore);}w->enabled=0;if(w->original_boxes)l->boxes.data=w->original_boxes;}
    if(!l || l->lara<0 || l->animations.count<=103 || !tr3_model(l,315))return 0;
    memset(h,0,sizeof *h);h->level=l;h->sprint_energy=120;
    h->air=1800;h->health=1000;h->run_jump=1;h->sound_random=h->draw_random=0xd371f947u;
    const uint8_t *p=l->items.data+24*l->lara;
    h->room=tr3_u16(p+2);h->x=tr3_i32(p+4);h->y=tr3_i32(p+8);h->z=tr3_i32(p+12);h->yaw=tr3_i16(p+16);
    set_anim(h,11,-1);h->goal=h->state;camera(h,1);return 1;
}
void tr3_home_reset_camera(Tr3Home *h){camera(h,1);}
/* The grid shift leaves one unit between the collision radius and a solid
   sector. Walking and running stop on different animation frames (441f90,
   442140), according to which foot was on the ground at impact. */
static void solid_wall(Tr3Home *h,int x,int z,int front_x,int front_z){
    if((front_x>>10)!=(h->x>>10))h->x=front_x>h->x?(front_x&~1023)-101:(front_x|1023)+102;
    else h->x=x;
    if((front_z>>10)!=(h->z>>10))h->z=front_z>h->z?(front_z&~1023)-101:(front_z|1023)+102;
    else h->z=z;
    int stop=11,state=2;
    if(h->state==0 && h->frame>=22 && h->frame<=57)stop=h->frame>=29 && h->frame<=47?3:2;
    if(h->state==1 && h->animation==0){stop=h->frame<=9?53:54;state=12;h->roll=0;}
    set_anim(h,stop,-1);h->state=state;h->goal=2;h->speed=0;
}
/* 429e50 interpolates Lara's collision bounds between the level keyframes. */
static int frame_bound(const Tr3Home *h,int offset){
    const uint8_t *f=tr3_home_frame(h),*a=anim(h);
    if(!f)return 0;
    int v=tr3_i16(f+offset),rate=a[4],fraction=(h->frame-tr3_u16(a+16))%rate;
    if(!fraction)return v;
    int remaining=tr3_u16(a+18)-(h->frame-tr3_u16(a+16))+fraction;
    if(remaining<rate)rate=remaining;
    const uint8_t *next=f+2*a[5];
    if(rate && next+18<=h->level->frames.data+h->level->frames.count*2)
        v+=(tr3_i16(next+offset)-v)*fraction/rate;
    return v;
}
int tr3_home_frame_bound(const Tr3Home *h,int offset){return frame_bound(h,offset);}
static int animation_speed(const Tr3Home *h){
    const uint8_t *a=anim(h);
    return (tr3_i32(a+8)+(int64_t)tr3_i32(a+12)*(h->frame-tr3_u16(a+16)))>>16;
}
/* 43d980 handles two- and three-click vaults when walking or running into a
   face with Action held. Both hands must fit on the same clear ledge. */
static int ground_vault_contact(Tr3Home *h,int x,int z,const HomeContact *previous){
    if(h->hands_busy)return 0;
    int facing=(int16_t)((h->yaw+8192)&0xc000);
    if(abs((int16_t)(h->yaw-facing))>0x1554)return 0;
    HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-384;c.flags=1;c.facing=(int16_t)h->yaw;
    /* Wading stop control 440817 temporarily widens the vault query to 102.
       At a bath rim, the normal 100-unit body query can miss this contact. */
    if(!previous && h->water==4 && h->state==2)c.radius=102;
    c.old[0]=h->x;c.old[1]=h->y;c.old[2]=h->z;
    home_contact(h,&c,x,h->y,z,h->room,762);
    if(previous)c=*previous;
    int rise=-c.front.floor;
    if(c.type!=1 || rise<384 || rise>1920 || abs(c.left2.floor-c.right2.floor)>=60)return 0;
    if(rise<=896 && (c.front.floor<c.front.ceiling || c.left2.floor<c.left2.ceiling || c.right2.floor<c.right2.ceiling))return 0;
    h->x=x+c.shift[0];h->z=z+c.shift[2];
    h->yaw=facing;
    if(rise>896){
        set_anim(h,11,-1);h->goal=28;h->jump_velocity=-3-(int)sqrt(12*rise-9600);
        advance(h);return 1;
    }
    h->y+=c.front.floor+(rise<=640?512:768);
    set_anim(h,rise<=640?50:42,-1);h->state=19;h->goal=2;h->hands_busy=1;
    return 1;
}
static int ground_vault(Tr3Home *h,int x,int z){return ground_vault_contact(h,x,z,NULL);}
#include "tr3_home_traversal.h"
#include "tr3_home_creature.h"
#include "tr3_home_monkey.h"
#include "tr3_home_tiger.h"
#include "tr3_home_axe.h"
#include "tr3_home_croc.h"
#include "tr3_home_compy.h"
#include "tr3_home_raptor.h"
#include "tr3_home_raptor_emitter.h"
#include "tr3_home_vulture.h"

#include "tr3_home_cobra.h"
#include "tr3_home_quad.h"
#include "tr3_home_targeting.h"
#include "tr3_home_gun_spheres.h"
#include "tr3_home_debris.h"
#include "tr3_home_shiva.h"
#include "tr3_home_tony.h"
#include "tr3_home_trex.h"
#include "tr3_home_creature_contact.h"
#include "tr3_home_blowpipe.h"
#include "tr3_home_rat.h"
#include "tr3_home_dog.h"
#include "tr3_home_lizard.h"
#include "tr3_home_antarctica.h"
#include "tr3_home_puna.h"
#include "tr3_home_kayak.h"
#include "tr3_home_jungle_hazards.h"
#include "tr3_home_temple_traps.h"
#include "tr3_home_luds_objects.h"
#include "tr3_home_guns.h"
#include "tr3_home_city_objects.h"
#include "tr3_home_security_laser.h"
#include "tr3_home_area51.h"
#include "tr3_home_orca.h"
#include "tr3_home_diver.h"
#include "tr3_home_upv.h"
#include "tr3_home_boat.h"
#include "tr3_home_minecart.h"
#include "tr3_home_mercenary.h"
#include "tr3_home_london_gunman.h"
#include "tr3_home_thug.h"
#include "tr3_home_baton.h"
#include "tr3_home_prisoner.h"
#include "tr3_home_compound_baton.h"
#include "tr3_home_london_guard.h"
#include "tr3_home_mines_creatures.h"
#include "tr3_home_tinnos.h"
#include "tr3_home_willard.h"
#include "tr3_home_compound_gunman.h"
#include "tr3_home_security_gun.h"
#include "tr3_home_pickups.h"
#include "tr3_home_water_switch.h"
#include "tr3_home_keys.h"
#include "tr3_home_zipline.h"
#include "tr3_home_blocks.h"
#include "tr3_home_flares.h"
#include "tr3_home_grenade.h"
#include "tr3_home_train.h"
#include "tr3_home_bullet_objects.h"
#include "tr3_home_harpoon.h"
#include "tr3_home_rocket.h"
#include "tr3_home_sophia.h"
#include "tr3_home_biggun.h"
#include "tr3_home_crash_objects.h"
#include "tr3_home_london_objects.h"
/* Landing damage, original 444c20: quadratic over the final 14 speed units. */
static int land_damage(Tr3Home *h){
    int excess=h->fall-140;
    if(excess<=0)return 0;
    if(excess>14)h->health=-1;
    else if(excess>0)h->health-=1000*excess*excess/196;
    return h->health<=0;
}
/* LaraTestHangJump / JumpUp and EdgeCatch: 43e4e0, 440b90, 444ee0. */
static int jump_catch(Tr3Home *h,HomeContact *c,unsigned keys,int vertical){
    if(!(keys&TR3_ACTION) || h->hands_busy || c->hit_static)return 0;
    Sector here=actor_sector(h,h->x,h->y,h->z);
    if(here.monkey && c->type==8){
        set_anim(h,vertical?233:150,-1);h->state=h->goal=75;
        h->speed=h->fall=h->gravity=0;h->hands_busy=1;
        if(vertical)h->y=here.ceiling+704;
        else h->head_yaw=h->head_pitch=h->torso_yaw=h->torso_pitch=0;
        return 1;
    }
    if(c->type!=1 || c->mid.ceiling> -384 || (!vertical && c->mid.floor<200))return 0;
    int top=frame_bound(h,4),distance=c->front.floor-top,hands=h->y+top;
    int crossing=(distance>=0 && distance+h->fall<=0) || (distance<=0 && distance+h->fall>=0);
    int edge=crossing?(abs(c->left2.floor-c->right2.floor)<60?1:0):
        ((hands>>8)!=((hands+h->fall)>>8)?-1:0);
    if(!edge)return 0;
    int ledge=(h->fall>0?hands+h->fall:hands)&~255;
    int face=(int16_t)((h->yaw+8192)&0xc000);
    if(edge<0){
        if(!h->can_climb || h->fall<0)return 0;
        if(face==0 || face==-32768)h->z+=c->shift[2];else h->x+=c->shift[0];
        int shift=0,height=frame_bound(h,6)-top;
        if(!ladder_test(h,100,top,height,&shift) || !ladder_test(h,-100,top,height,&shift))return 0;
        int center=ladder_test(h,0,top,height,&shift);if(!center)return 0;
        if(center!=1)h->y+=shift;
    }
    if(abs((int16_t)(h->yaw-face))>6370)return 0;
    Sector front=actor_sector(h,h->x+((256*sine(face))>>14),h->y,h->z+((256*sine(face+16384))>>14));
    int ceiling_grab=front.floor!=-32512 && front.floor>h->y && front.ceiling-h->y< -400 && h->y-front.ceiling-819> -72;
    set_anim(h,ceiling_grab?(vertical?233:150):96,-1);
    h->state=h->goal=ceiling_grab?75:10;
    if(vertical && !ceiling_grab)h->frame+=12;
    if(edge>0)h->y+=c->front.floor-frame_bound(h,4);else h->y=ledge-frame_bound(h,4);
    if(edge>0 || vertical){h->x+=c->shift[0];h->z+=c->shift[2];}
    h->ledge=h->y+frame_bound(h,4);h->yaw=face;h->hands_busy=1;
    h->speed=vertical?0:2;h->fall=h->gravity=!vertical;
    if(vertical)h->torso_yaw=h->torso_pitch=0;
    if(ceiling_grab)h->head_yaw=h->head_pitch=h->torso_yaw=h->torso_pitch=0;
    Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
    return 1;
}
static void jump_motion(Tr3Home *h,unsigned keys,int angle,int previous_x,int previous_y,int previous_z){
    int old_x=h->x,old_z=h->z;
    int forward_jump=h->state==3;
    const uint8_t *a=anim(h);
    int acceleration=tr3_i32(a+12);
    int64_t velocity=tr3_i32(a+8)+(int64_t)acceleration*(h->frame-tr3_u16(a+16));
    /* During takeoff the jump collision handler already owns movement.
       The animation's jump command enables gravity a few frames later. */
    if(h->gravity){
        h->speed+=(velocity>>16)-((velocity-acceleration)>>16);
        h->fall+=h->fall<128?6:1;h->y+=h->fall;
    }else h->speed=velocity>>16;
    int x=h->x+((h->speed*sine(angle))>>14),z=h->z+((h->speed*sine(angle+16384))>>14);
    if(h->state==11){
        h->x=x;h->z=z;h->gravity=1;
        HomeContact c={0};c.radius=100;c.positive=32512;c.negative=0;c.ceiling=192;c.facing=(int16_t)h->yaw;
        c.old[0]=previous_x;c.old[1]=previous_y;c.old[2]=previous_z;
        home_contact(h,&c,h->x,h->y,h->z,h->room,762);
        h->motion_angle=c.facing;h->motion_valid=1;
        if(jump_catch(h,&c,keys,0))return;
        /* DeflectEdgeJump 43dfc0 shifts first and preserves frontal reach. */
        h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
        if(c.type==2)h->yaw=(int16_t)(h->yaw+910);
        else if(c.type==4)h->yaw=(int16_t)(h->yaw-910);
        else if(c.type==8 || c.type==16){if(h->fall<=0)h->fall=1;}
        else if(c.type==32){
            h->x-=(100*sine(c.facing))>>14;h->z-=(100*sine(c.facing+16384))>>14;
            h->speed=0;if(h->fall<=0)h->fall=16;
        }
        home_contact(h,&c,h->x,h->y,h->z,h->room,762);
        h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
        if(h->fall>0 && c.mid.floor<=0){h->goal=land_damage(h)?8:2;h->y+=c.mid.floor;h->fall=h->gravity=0;}
        h->motion_angle=c.facing;h->motion_valid=1;
        Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
        return;
    }
    if(h->state==3 || h->state==9 || (h->state>=25 && h->state<=27) ||
       h->state==28 || h->state==52 || h->state==53 || h->state==74){
        /* Original 4422d0/442610/442fd0/443040: retain the contact's floor
           through deflection. Re-querying it after a side correction can
           incorrectly turn a wall into a landing surface. */
        int state=h->state;
        int running_jump=state==3 || state==74;
        if(state!=9)angle=(int16_t)(h->yaw+((running_jump && h->speed<0) || state==25?32768:state==26?16384:state==27?-16384:0));
        HomeContact c={0};
        c.radius=100;c.positive=32512;c.negative=-384;c.ceiling=192;
        if(state==74){c.negative=-256;c.flags=1;}
        c.old[0]=previous_x;c.old[1]=previous_y;c.old[2]=previous_z;c.facing=(int16_t)angle;
        h->x=x;h->z=z;
        if(state==9)h->gravity=1;
        if(state==28 && h->speed<0)c.facing=(int16_t)(angle-32768);
        home_contact(h,&c,x,h->y,z,h->room,state==28?870:762);
        if(state==28 && jump_catch(h,&c,keys,1))return;
        h->x+=c.shift[0];h->y+=c.shift[1];h->z+=c.shift[2];
        if(state==28){
            if(c.type==32 || c.type==8 || c.type==16 || (c.flags&64))h->fall=1;
            if(c.type)h->speed=h->speed>0?2:-2;
            else if(h->fall< -70){
                if((keys&TR3_FORWARD) && h->speed<5)h->speed++;
                else if((keys&TR3_BACK) && h->speed> -5)h->speed-=2;
            }
        }else if(c.type==2)h->yaw=(int16_t)(h->yaw+910);
        else if(c.type==4)h->yaw=(int16_t)(h->yaw-910);
        else if(c.type==32){
            h->x-=(100*sine(c.facing))>>14;h->z-=(100*sine(c.facing+16384))>>14;
            h->speed=0;c.mid.floor=0;if(h->fall<=0)h->fall=16;
        }else if(state!=9 && (c.type==1 || c.type==16)){
            if(!(h->can_climb && h->speed==2)){
                if(c.mid.floor>512){set_anim(h,32,-1);h->frame++;h->state=h->goal=9;}
                else if(c.mid.floor<=128){set_anim(h,31,-1);h->state=h->goal=14;}
                h->speed/=4;angle=(int16_t)(angle+32768);if(h->fall<=0)h->fall=1;
            }
        }else if(c.type==8 || (state==9 && c.type==16)){if(h->fall<=0)h->fall=1;}
        if(running_jump && h->speed<0)angle=h->yaw;
        if(c.mid.floor<=0 && (state==9 || h->fall>0)){
            h->goal=running_jump && (keys&TR3_FORWARD) && !(keys&TR3_WALK)?1:2;
            int dead=(state==53?h->fall>133:state==52?0:land_damage(h));
            if(dead)h->goal=8;
            h->y+=c.mid.floor;h->gravity=h->fall=0;
            if(state==9 && !dead){set_anim(h,24,-1);h->state=h->goal=2;}
            if(running_jump){
                h->speed=0;advance(h);h->speed=animation_speed(h);
                h->x+=(h->speed*sine(angle))>>14;h->z+=(h->speed*sine(angle+16384))>>14;
            }
        }
        if(state==74)h->y+=c.mid.floor;
        h->motion_angle=(int16_t)angle;h->motion_valid=1;
        Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
        return;
    }
    if(h->state==3 || h->state==52 || h->state==53)angle=h->yaw;
    Sector mid=actor_sector(h,x,h->y-381,z);
    int height=h->state==28?870:762;
    if(mid.room>=0 && mid.floor>mid.ceiling && h->y-height<mid.ceiling){
        if(mid.monkey && (keys&TR3_ACTION) && (h->state==28 || h->state==11)){
            set_anim(h,h->state==28?233:150,-1);h->state=h->goal=75;
            h->speed=h->gravity=h->fall=0;h->x=x;h->z=z;h->y=mid.ceiling+704;h->room=mid.room;return;
        }
        h->y=mid.ceiling+height;if(h->fall<=0)h->fall=1;
    }
    int facing=(int16_t)((angle+8192)&0xc000);
    int sx=sine(facing)/16384,sz=sine(facing+16384)/16384;
    int fx=x+100*sx,fz=z+100*sz;
    Sector front=actor_sector(h,fx,h->y-381,fz);
    int wall=front.floor<h->y-(h->state==11?0:384) || front.floor==front.ceiling;
    int push_x=0,push_z=0;
    int hit_static=static_contact(h,mid.room,x,z,height,&push_x,&push_z);
    Sector head=actor_sector(h,x,h->y-height,z);
    if(!hit_static && head.room!=mid.room)
        hit_static=static_contact(h,head.room,x,z,height,&push_x,&push_z);
    if(wall || hit_static){
        /* Apply the mesh separation after the sector test. A railing can
           extend farther into the hall than the sector face beneath it. */
        int separated_x=x+push_x,separated_z=z+push_z;
        if(sx && (fx>>10)!=(h->x>>10))x=sx>0?(fx&~1023)-101:(fx|1023)+102;
        if(sz && (fz>>10)!=(h->z>>10))z=sz>0?(fz&~1023)-101:(fz|1023)+102;
        if(push_x && !(wall && sx && h->state==28))x=separated_x;
        if(push_z && !(wall && sz && h->state==28))z=separated_z;
        if(h->state!=28 && h->state!=11 && h->state!=9 && !(h->can_climb && h->speed<=2)){
            if(front.floor==front.ceiling){x=old_x;z=old_z;}
            int clearance=mid.floor-h->y;
            if(clearance>512){set_anim(h,32,-1);h->frame++;h->state=h->goal=9;}
            else if(clearance<=128){
                set_anim(h,31,-1);h->state=h->goal=14;
                if(clearance<=0 && h->fall>0 && !forward_jump && (mid.tilt_x || mid.tilt_z)){
                    h->x=old_x;h->z=old_z;h->y=mid.floor;h->speed/=4;
                    h->gravity=h->fall=0;h->goal=2;return;
                }
            }
            h->speed/=4;h->fall_angle=angle+32768;if(h->fall<=0)h->fall=1;
            h->deflected=h->state==3 || h->state==52 || h->state==53;
        }
    }
    h->x=x;h->z=z;
    mid=actor_sector(h,x,h->y-381,z);
    if(mid.room>=0)h->room=mid.room;
    if(wall && h->can_climb && (keys&TR3_ACTION) && h->state==28 && h->fall>0 && abs((int16_t)(h->yaw-facing))<=6370){
        int hands=h->y+frame_bound(h,4);
        if((hands>>8)!=((hands+h->fall)>>8)){
            h->ledge=(hands+h->fall)&~255;set_anim(h,96,-1);h->frame+=12;h->goal=10;
            h->y=h->ledge-frame_bound(h,4);h->x-=2*sx;h->z-=2*sz;
            h->yaw=facing;h->gravity=h->speed=h->fall=0;return;
        }
    }
    if(wall && !hit_static && (keys&TR3_ACTION) && (h->state==11 || h->state==28) &&
       abs((int16_t)(h->yaw-facing))<=6370 && (h->state==28 || mid.floor-h->y>=200) &&
       h->y-height-mid.ceiling>=384 && front.floor!=-32512 && (h->state==28 || front.floor>front.ceiling)){
        int distance=front.floor-h->y-frame_bound(h,4);
        Sector left=actor_sector(h,fx+100*sz,h->y-381,fz-100*sx);
        Sector right=actor_sector(h,fx-100*sz,h->y-381,fz+100*sx);
        if(((distance>=0 && distance+h->fall<=0) || (distance<=0 && distance+h->fall>=0))
           && abs(left.floor-right.floor)<60){
            int vertical=h->state==28;
            set_anim(h,96,-1);if(vertical)h->frame+=12;
            h->goal=10;h->yaw=facing;h->ledge=front.floor;h->y=h->ledge-frame_bound(h,4);
            h->gravity=!vertical;h->speed=vertical?0:2;h->fall=!vertical;return;
        }
    }
    /* 440af9: a vertical jump touching geometry keeps only two units of
       lateral speed; a static frame contact also prevents air steering. */
    if(h->state==28 && (wall || hit_static))h->speed=h->speed>0?2:-2;
    else if(h->state==28 && h->fall< -70){
        if((keys&TR3_FORWARD) && h->speed<5)h->speed++;
        else if((keys&TR3_BACK) && h->speed> -5)h->speed-=2;
    }
    if(mid.floor>mid.ceiling && h->fall>0 && h->y>=mid.floor){
        if(h->state==11){h->x=old_x;h->z=old_z;}
        int lethal_dive=h->state==53 && h->fall>133;
        h->y=mid.floor;h->gravity=h->fall=0;
        h->goal=forward_jump && (keys&TR3_FORWARD) && !(keys&TR3_WALK)?1:2;
        if(lethal_dive)h->goal=8;
        if(forward_jump){
            advance(h);h->speed=animation_speed(h);
            h->x+=(h->speed*sine(angle))>>14;h->z+=(h->speed*sine(angle+16384))>>14;
        }
        if(h->state==9){set_anim(h,24,-1);h->goal=2;}
    }
}
#include "tr3_home_ground.h"
static int crawl_collision(Tr3Home *h,int angle,int old_x,int old_y,int old_z){
    int state=h->state;if(state!=71 && state!=72 && state!=81 && state!=86 && state!=84 && state!=85)return 0;
    h->speed=animation_speed(h);h->x+=(h->speed*sine(angle))>>14;h->z+=(h->speed*sine(angle+16384))>>14;
    if(state==84 || state==85)return 1;
    h->gravity=h->fall=0;
    HomeContact c={0};c.radius=state==86?250:200;c.positive=state==71 || state==72?384:255;c.negative=-c.positive;c.ceiling=state==71 || state==72?0:400;c.flags=state==71 || state==72?1:5;
    c.facing=(int16_t)(h->yaw+(state==86?32768:0));c.old[0]=old_x;c.old[1]=old_y;c.old[2]=old_z;
    home_contact(h,&c,h->x,h->y,h->z,h->room,400);
    h->motion_angle=c.facing;h->motion_valid=1;
    if(state!=71 && state!=72){
        if(c.type==1 || c.type==16){
            ground_shift(h,&c);h->speed=0;h->state=h->goal=80;
            if(h->animation!=263)set_anim(h,263,-1);
            return 1;
        }
        if(c.type==2 || c.type==4){ground_shift(h,&c);h->yaw=(int16_t)(h->yaw+(c.type==2?364:-364));}
    }
    if(ground_fall(h,c.mid.floor,384,0) || ground_slide(h,&c)){h->hands_busy=0;return 1;}
    ground_shift(h,&c);h->y+=c.mid.floor;
    if(state==86)h->motion_angle=h->yaw;
    return 1;
}
static void move_lara(Tr3Home *h,unsigned keys){
    if(h->level->home_world && ((HomeWorld *)h->level->home_world)->shiva_lara_extra){
        HomeWorld *w=h->level->home_world;camera_control(h);
        if(w->shiva_lara_extra>=2 && h->state==0){
            /* extra state 0, 441ca0: restore standing and release the hands. */
            set_anim(h,103,-1);h->state=h->goal=2;h->hands_busy=0;
            w->shiva_lara_extra=0;w->pistols.status=0;
        }
        advance(h);if(w->shiva_lara_extra==1)h->health=h->air=-1;camera(h,0);return;
    }
    int old_x=h->x,old_y=h->y,old_z=h->z;
    int death_height=h->level->home_world?tr3_death_height(((HomeWorld *)h->level->home_world)->campaign_level):0;
    if(death_height && h->y>=death_height)h->health=-1;
    if(h->health<=0)h->health=-1; /* LaraControl 44cd3a. */
    if((keys&3)==3)keys|=TR3_ROLL;
    if((keys&12)==12)keys&=~12u;
    if((keys&TR3_WALK) && !(keys&(TR3_FORWARD|TR3_BACK))){
        if(keys&TR3_LEFT)keys=(keys&~TR3_LEFT)|TR3_STEP_LEFT;
        else if(keys&TR3_RIGHT)keys=(keys&~TR3_RIGHT)|TR3_STEP_RIGHT;
    }
    if(water_step(h,keys)){h->motion_valid=0;camera(h,0);return;}
    if(climb_step(h,keys)){if(h->state!=3)h->motion_valid=0;camera(h,0);return;}
    int direction=((keys&TR3_RIGHT)!=0)-((keys&TR3_LEFT)!=0);
    int forward=keys&TR3_FORWARD,walk=keys&TR3_WALK;
    int goal=2,turn=direction,limit=728,lean=0;
    int backward=keys&TR3_BACK;
    if(h->state!=73 && h->sprint_energy<120)h->sprint_energy++;
    if((keys&TR3_ROLL) && (h->state==1 || h->state==2)){
        set_anim(h,146,-1);h->frame+=2;h->goal=2;
    }
    /* State handlers run before the common 364-unit turn damping in 43e800.
       The active animation state governs steering even during a gait change. */
    switch(h->state){
    case 65:
        goal=forward?(h->water==4?65:1):2;lean=direction;limit=1456;break;
    case 0: case 1:
        goal=forward?(walk?0:1):2;
        if(h->state==1 && h->health<=0){goal=8;turn=0;break;}
        if(h->state==1){
            limit=1456;lean=direction;
            if(h->animation==6)h->run_jump=0;
            else if(h->animation!=0 || h->frame==4)h->run_jump=1;
            if((keys&TR3_JUMP) && h->run_jump)goal=3;
            if((keys&TR3_CROUCH))goal=2;
            if((keys&TR3_SPRINT) && h->sprint_energy==120)goal=73;
        }
        break;
    case 73:
        if(!h->sprint_energy || !(keys&TR3_SPRINT)){turn=0;goal=1;break;}
        h->sprint_energy--;
        lean=direction;
        goal=keys&TR3_CROUCH?2:keys&TR3_JUMP?74:forward?(walk?0:73):direction?h->goal:2;
        break;
    case 24: case 32:
        turn=0;goal=h->goal;
        if((keys&TR3_JUMP) && (h->state==24?!backward:!forward))goal=h->state==24?3:25;
        break;
    case 5:
        limit=1092;break;
    case 16:
        goal=backward && (walk || h->water==4)?16:2;break;
    case 21: case 22:
        goal=h->health>0 && (keys&(h->state==21?TR3_STEP_RIGHT:TR3_STEP_LEFT))?h->goal:2;
        break;
    case 6: case 7:
        /* 441100 / 4411a0 keep turns slow in wading water and resume
           wading, not running, when Forward interrupts the turn. */
        turn=h->state==6?1:-1;limit=walk || h->water==4?728:32767;
        if(forward)goal=h->water==4?65:walk?0:1;
        else if(direction==turn)goal=!walk && h->water!=4 && (h->turn+turn*409)*turn>728?20:h->state;
        break;
    case 20:
        turn=h->turn<0?-1:1;
        h->turn=turn*1456;goal=direction==turn?20:2;turn=0;
        break;
    case 2:
        if(h->health<=0){goal=8;turn=0;break;}
        if((keys&TR3_CROUCH) && h->water!=4){goal=71;turn=0;}
        else if(keys&TR3_JUMP){goal=15;turn=0;}
        else if(keys&(TR3_STEP_LEFT|TR3_STEP_RIGHT)){
            int left=keys&TR3_STEP_LEFT,a=h->yaw+(left?-16384:16384);
            Sector next=actor_sector(h,h->x+((148*sine(a))>>14),h->y-381,h->z+((148*sine(a+16384))>>14));
            if(abs(next.floor-h->y)<128 && h->y-next.ceiling>=762 && next.type!=2)goal=left?22:21;
            turn=0;
        }
        else if(forward){
            int x=h->x+((104*sine(h->yaw))>>14),z=h->z+((104*sine(h->yaw+16384))>>14);
            Sector next=actor_sector(h,x,h->y-762,z);
            if((next.type==2 && next.floor<h->y) || next.ceiling>h->y-762 || (h->water==4 && abs(next.floor-h->y)>=383)){
                goal=2;turn=0;
                if(h->water==4 && (keys&TR3_ACTION) && ground_vault(h,h->x,h->z))goal=h->goal;
            }
            else{goal=h->water==4?65:walk?0:((keys&TR3_SPRINT) && h->sprint_energy==120)?73:1;if(!walk){limit=1456;lean=direction;}}
        }else if(backward){
            int x=h->x+((104*sine(h->yaw+32768))>>14),z=h->z+((104*sine(h->yaw+49152))>>14);
            Sector next=actor_sector(h,x,h->y-762,z);int difference=next.floor==-32512?-32512:next.floor-h->y;
            goal=walk || h->water==4?(difference> -383 && difference<383 && next.type!=2?16:2):(difference> -383?5:2);
            if(!walk)turn=0;
        }
        else{goal=direction>0?6:direction<0?7:2;turn=0;}
        break;
    case 15:{
        turn=0;goal=h->goal;
        const unsigned inputs[]={TR3_FORWARD,TR3_LEFT,TR3_RIGHT,TR3_BACK};
        const int offsets[]={0,-16384,16384,32768},states[]={3,27,26,25};
        for(int i=0;i<4;i++)if(keys&inputs[i]){
            int a=h->yaw+offsets[i];
            Sector test=actor_sector(h,h->x+((256*sine(a))>>14),h->y-381,h->z+((256*sine(a+16384))>>14));
            if(test.floor-h->y>=-384){goal=states[i];break;}
        }
        break;
    }
    case 3:
        limit=546;goal=h->goal;
        if(goal==52 || goal==11)goal=3;
        if(goal!=8 && goal!=2 && goal!=1){
            if((keys&TR3_ACTION) && !h->hands_busy)goal=11;
            if((keys&TR3_ROLL) || backward)goal=68;
            if(walk && !h->hands_busy)goal=52;
            if(h->fall>131)goal=9;
        }
        break;
    case 52:
        turn=0;goal=h->fall>131 && h->goal!=35?53:h->goal;break;
    case 53:
        turn=0;goal=(keys&TR3_ROLL) && h->goal==53?68:h->goal;
        h->speed=h->speed*95/100;break;
    case 71: case 72:
        turn=0;goal=h->goal;
        if(!h->hands_busy && (forward || backward) && h->frame>tr3_u16(h->level->animations.data+222*32+16)+10)goal=80;
        break;
    case 29:
        /* 441730: falling backwards can request reach while Action is held. */
        turn=0;goal=h->fall>131?9:h->goal;
        if((keys&TR3_ACTION) && !h->hands_busy)goal=11;
        break;
    case 80:
        if(h->animation==258)h->hands_busy=1;
        turn=0;goal=h->goal;break;
    case 74:
        turn=0;goal=h->goal;break;
    case 81: case 86:
        limit=546;
        {int continuing=h->state==81?(((keys&TR3_CROUCH) || h->keep_crouched) && forward):backward;
        goal=continuing?h->goal:80;
        if(!continuing)turn=0;
        else if(h->state==86)turn=-turn;
        break;}
    case 84: case 85:{
        int sign=h->state==84?-1:1;
        h->yaw=(int16_t)(h->yaw+sign*273);
        goal=direction==sign?h->goal:80;turn=0;break;
    }
    case 9:
        h->speed=h->speed*95/100;turn=0;goal=h->goal;break;
    case 11:
        turn=0;goal=h->fall>131?9:h->goal;break;
    case 14: /* Original splat control is a no-op; preserve the landing goal. */
    case 39: /* Pickup control 441870 preserves its return goal. */
        turn=0;goal=h->goal;break;
    case 25: case 26: case 27:
        turn=0;goal=h->goal;
        if(h->fall>131)goal=9;
        else if(h->state==25 && goal==1)goal=2;
        else if(goal!=2 && (keys&(h->state==25?(TR3_FORWARD|TR3_ROLL):h->state==26?TR3_LEFT:TR3_RIGHT)))goal=68;
        break;
    case 28:
        turn=0;goal=h->fall>131?9:h->goal;break;
    case 36: case 37: case 42: case 43: case 46: case 67:
    case 8: case 87: case 88:
    case 19: case 54:
        turn=0;goal=h->goal;break;
    case 10:
        goal=h->goal;turn=0;
        if(direction<0 || (keys&TR3_STEP_LEFT))goal=30;
        else if(direction>0 || (keys&TR3_STEP_RIGHT))goal=31;
        break;
    case 38:
        turn=0;goal=keys&TR3_ACTION?h->goal:2;break;
    case 70:
        turn=0;goal=h->goal;
        if(!(keys&TR3_ACTION)){h->goal=3;advance(h);h->gravity=1;h->speed=100;h->fall=40;goal=h->goal;}
        break;
    case 30: case 31:
        turn=0;
        goal=(keys&(h->state==30?(TR3_LEFT|TR3_STEP_LEFT):(TR3_RIGHT|TR3_STEP_RIGHT)))?h->state:10;
        break;
    default:
        turn=0;break;
    }
    if(turn){
        h->turn+=turn*409;
        if(turn>0 && h->turn>limit)h->turn=limit;
        if(turn<0 && h->turn< -limit)h->turn=-limit;
    }
    if(abs(h->turn)<=364)h->turn=0;
    else h->turn+=h->turn>0?-364:364;
    h->roll+=lean*273;
    int max_roll=h->state==73?2912:2002;
    if(h->roll>max_roll)h->roll=max_roll;
    if(h->roll< -max_roll)h->roll=-max_roll;
    if(abs(h->roll)<=182)h->roll=0;
    else h->roll+=h->roll>0?-182:182;
    int offset=h->state==5 || h->state==16?32768:h->state==21?16384:h->state==22?-16384:0;
    int jump_state=h->state==15?goal:h->state;
    if(jump_state==25)offset=32768;
    if(jump_state==26)offset=16384;
    if(jump_state==27)offset=-16384;
    int travel_angle=h->yaw+offset;
    if(h->state==28 && h->drop_angle)travel_angle+=h->drop_angle;
    h->drop_angle=0;
    if(h->state==23 || h->state==29 || h->state==32)travel_angle=h->yaw+32768;
    if(h->state==30)travel_angle=h->yaw-16384;
    if(h->state==31)travel_angle=h->yaw+16384;
    if(h->state==9 || h->deflected)travel_angle=h->fall_angle;
    if(h->motion_valid)travel_angle=h->motion_angle;
    h->motion_valid=0;
    h->deflected=0;
    h->yaw=(int16_t)(h->yaw+h->turn);
    int old_state=h->state,old_animation=h->animation,old_frame=h->frame;
    h->goal=goal;advance(h);
    if(h->state==9 && old_state!=9)h->fall_angle=travel_angle;
    int crawl_idle_collision=h->state==80;
    if(crawl_idle_collision){
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(travel_angle))>>14;h->z+=(h->speed*sine(travel_angle+16384))>>14;
    }
    if(h->state==71 || h->state==72 || (h->state==80 && h->goal!=88)){
        HomeContact crouch={0};crouch.radius=200;crouch.positive=h->state!=80?384:255;crouch.negative=-crouch.positive;crouch.ceiling=h->state!=80?0:400;crouch.flags=h->state!=80?1:5;crouch.facing=(int16_t)h->yaw;
        crouch.old[0]=old_x;crouch.old[1]=old_y;crouch.old[2]=old_z;
        home_contact(h,&crouch,h->x,h->y,h->z,h->room,400);
        if(crawl_idle_collision){
            h->gravity=h->fall=0;h->motion_angle=h->yaw;h->motion_valid=1;
            if(ground_fall(h,crouch.mid.floor,384,0)){h->hands_busy=0;camera(h,0);return;}
            ground_shift(h,&crouch);h->y+=crouch.mid.floor;
        }
        h->keep_crouched=crouch.mid.ceiling>=-362;
        int duck=((keys&TR3_CROUCH) && h->water!=4) || h->keep_crouched;
        if(!duck && (h->state==80 || h->animation==222))h->goal=h->state==80?71:2;
        else if(h->state==80 && (h->animation==263 || h->animation==264)){
            int distance=backward?-300:256;
            Sector next=actor_sector(h,h->x+((distance*sine(h->yaw))>>14),h->y-200,
                                     h->z+((distance*sine(h->yaw+16384))>>14));
            if((forward || backward) && abs(next.floor-h->y)<255 && next.floor-next.ceiling>=400)
                h->goal=forward?81:86;
            else if(backward && (keys&TR3_ACTION) && next.floor-h->y>768){
                int bx=h->x-((300*sine(h->yaw))>>14),bz=h->z-((300*sine(h->yaw+16384))>>14),dx,dz;
                Sector ceiling=actor_sector(h,bx,h->y-762,bz);
                if(ceiling.ceiling-(h->y-762)<=256 && !static_contact(h,ceiling.room,bx,bz,512,&dx,&dz)){
                    int face=(int16_t)((h->yaw+8192)&0xc000);
                    h->yaw=face;h->goal=88;
                    if(face==0)h->z=(h->z&~1023)+225;
                    else if(face==-32768)h->z=(h->z|1023)-225;
                    else if(face==16384)h->x=(h->x&~1023)+225;
                    else h->x=(h->x|1023)-225;
                }
            }
            else if(direction && !(forward || backward)){
                set_anim(h,direction<0?269:270,-1);h->goal=h->state;
            }
        }
    }
    if(crawl_idle_collision){Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;camera(h,0);return;}
    if(h->state==88){
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(travel_angle))>>14;h->z+=(h->speed*sine(travel_angle+16384))>>14;
        if(h->animation==302){
            h->fall=512;h->y|=255;
            HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-384;c.ceiling=192;c.facing=(int16_t)h->yaw;
            c.old[0]=old_x;c.old[1]=old_y;c.old[2]=old_z;
            home_contact(h,&c,h->x,h->y,h->z,h->room,870);
            int distance=c.front.floor-frame_bound(h,4);
            int catches=((distance>=0 && distance+h->fall<=0) || (distance<=0 && distance+h->fall>=0)) && abs(c.left2.floor-c.right2.floor)<60;
            int face=(int16_t)((h->yaw+8192)&0xc000);
            if(catches && abs((int16_t)(h->yaw-face))<=6370){
                int ledge=h->y+c.front.floor;
                set_anim(h,96,-1);h->goal=10;h->y=ledge-frame_bound(h,4);h->ledge=ledge;
                h->x+=c.shift[0];h->z+=c.shift[2];h->yaw=face;h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=1;
            }
        }
        Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
        camera(h,0);return;
    }
    if(h->state==8){
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(travel_angle))>>14;h->z+=(h->speed*sine(travel_angle+16384))>>14;
        HomeContact death={0};death.radius=400;death.positive=384;death.negative=-384;
        death.old[0]=old_x;death.old[1]=old_y;death.old[2]=old_z;death.facing=(int16_t)h->yaw;
        home_contact(h,&death,h->x,h->y,h->z,h->room,762);
        h->x+=death.shift[0];h->y+=death.shift[1]+death.mid.floor;h->z+=death.shift[2];
        h->health=h->air=-1;camera(h,0);return;
    }
    if(h->state==19 || h->state==54 || h->state==87 || h->state==70){
        /* 442e40 samples collision during a climb. Animation commands own the root. */
        h->speed=animation_speed(h);
        h->x+=(h->speed*sine(travel_angle))>>14;h->z+=(h->speed*sine(travel_angle+16384))>>14;
        if(h->state==87){Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;}
        camera(h,0);return;
    }
    if((old_state==19 || old_state==54) && h->state==2){
        Sector shelf=actor_sector(h,h->x,h->y-381,h->z);
        if(shelf.floor>shelf.ceiling){h->y=shelf.floor;h->room=shelf.room;}
    }
    if(h->state==10 || h->state==30 || h->state==31){
        int speed=animation_speed(h);
        if(h->can_climb){
            /* The first hang frame after a running catch still integrates
               AnimateLara's gravity before HangCollision clears it. */
            if(h->gravity){speed=h->speed;h->fall+=h->fall<128?6:1;h->y+=h->fall;}
            h->x+=(speed*sine(travel_angle))>>14;h->z+=(speed*sine(travel_angle+16384))>>14;
            int face=(int16_t)((h->yaw+8192)&0xc000);
            h->x+=(4*sine(face))>>14;h->z+=(4*sine(face+16384))>>14;
            HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-384;c.facing=(int16_t)h->yaw;
            home_contact(h,&c,h->x,h->y,h->z,h->room,762);
            if(!(keys&TR3_ACTION) || h->health<=0){
                set_anim(h,34,-1);h->goal=3;h->y+=256;h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=0;
                h->motion_angle=(int16_t)(h->yaw+(h->state==30?-16384:h->state==31?16384:0));h->motion_valid=1;
                camera(h,0);return;
            }
            if(face==0 || face==-32768)h->z+=c.shift[2];else h->x+=c.shift[0];
            int shift=0,top=frame_bound(h,4),height=frame_bound(h,6)-top;
            int valid=ladder_test(h,100,top,height,&shift) && ladder_test(h,-100,top,height,&shift);
            int center=valid?ladder_test(h,0,top,height,&shift):0;
            if(!center){h->x=old_x;h->y=old_y;h->z=old_z;set_anim(h,96,-1);h->frame+=21;h->goal=10;}
            else{
                if(center!=1)h->y+=shift;
                if(h->animation==96 && h->frame==tr3_u16(anim(h)+16)+21 && ladder_stance(h))h->goal=56;
            }
            /* HangCollision 4426b0: pull onto a shelf, or reposition the
               hands upward/downward before trying the climb stance again. */
            if(h->state==10 && h->goal==10){
                int shelf=c.front.floor> -850 && c.front.floor< -650 && !c.hit_static;
                if(forward && shelf && c.front.floor>=c.front.ceiling && c.left2.floor>=c.left2.ceiling && c.right2.floor>=c.right2.ceiling)h->goal=walk?54:19;
                else if(forward && h->animation==96 && h->frame==tr3_u16(anim(h)+16)+21 && c.mid.ceiling<=-256){set_anim(h,187,-1);h->goal=10;}
                else if((keys&(TR3_FORWARD|TR3_CROUCH)) && shelf && c.front.floor-c.front.ceiling>=-256 && c.left2.floor-c.left2.ceiling>=-256 && c.right2.floor-c.right2.ceiling>=-256)h->goal=87;
                else if(h->animation==96 && h->frame==tr3_u16(anim(h)+16)+21){
                    if(backward){set_anim(h,188,-1);h->goal=10;}
                }
            }
            h->ledge=h->y+frame_bound(h,4);h->speed=speed;h->gravity=h->fall=0;
            h->motion_angle=(int16_t)(h->yaw+(h->state==30?-16384:h->state==31?16384:0));h->motion_valid=1;
            h->ladder_side=(int16_t)(h->motion_angle-h->yaw);
            camera(h,0);return;
        }
        if((h->state==30 || h->state==31) && !h->can_climb){
            int shimmy_side=h->state==30?-16384:16384;
            h->x+=(speed*sine(travel_angle))>>14;h->z+=(speed*sine(travel_angle+16384))>>14;
            HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-32512;
            c.old[0]=old_x;c.old[1]=old_y;c.old[2]=old_z;
            c.facing=(int16_t)(h->yaw+(h->state==30?-16384:16384));
            home_contact(h,&c,h->x,h->y,h->z,h->room,762);
            int blocked=c.front.floor<200;
            int face=(int16_t)((h->yaw+8192)&0xc000);
            h->x+=(4*sine(face))>>14;h->z+=(4*sine(face+16384))>>14;
            c.facing=(int16_t)h->yaw;c.negative=-384;
            home_contact(h,&c,h->x,h->y,h->z,h->room,762);
            if(!(keys&TR3_ACTION) || h->health<=0 || c.front.floor>0){
                set_anim(h,28,-1);h->frame+=9;h->goal=28;h->y+=frame_bound(h,6);
                h->x+=c.shift[0];h->z+=c.shift[2];h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=0;
                h->motion_angle=(int16_t)(h->yaw+shimmy_side);h->motion_valid=1;camera(h,0);return;
            }
            int dy=c.front.floor-frame_bound(h,4);
            if(abs(c.left2.floor-c.right2.floor)>=60 || c.mid.ceiling>=0 || c.type!=1 || blocked || c.hit_static || abs(dy)>60){
                h->x=old_x;h->y=old_y;h->z=old_z;
                set_anim(h,96,-1);h->frame+=21;h->goal=10;
            }else{
                if(face==0 || face==-32768)h->z+=c.shift[2];else h->x+=c.shift[0];
                h->y+=dy;h->ledge=h->y+frame_bound(h,4);
            }
            h->motion_angle=(int16_t)(h->yaw+shimmy_side);h->motion_valid=1;
            h->speed=speed;h->gravity=h->fall=0;camera(h,0);return;
        }
        if(!(keys&TR3_ACTION)){
            set_anim(h,28,-1);h->frame+=9;h->goal=28;h->y+=frame_bound(h,6);
            h->gravity=1;h->speed=2;h->fall=1;h->hands_busy=0;
        }else{
            Sector head=actor_sector(h,h->x,h->y-762,h->z);
            int dx,dz;
            int obstructed=static_contact(h,head.room,h->x,h->z,762,&dx,&dz);
            if(h->can_climb && h->state==10){
                int facing=(int16_t)((h->yaw+8192)&0xc000);
                int sx=sine(facing)/16384,sz=sine(facing+16384)/16384;
                if(sx)h->x=(h->x&~1023)+(sx>0?923:101);
                if(sz)h->z=(h->z&~1023)+(sz>0?923:101);
            }else if(!h->gravity && !obstructed)h->y=h->ledge-frame_bound(h,4);
            h->speed=h->gravity?2:speed;h->gravity=h->fall=0;
            if(h->state==10 && h->can_climb && h->animation==96 && h->frame==tr3_u16(anim(h)+16)+21 && ladder_stance(h))h->goal=56;
            /* A climbable wall owns the hang-to-ladder transition. Its sector
               floor is not a ledge Lara may pull through (gym's middle frame). */
            if(h->state==10 && !h->can_climb && h->goal==10 && forward && !obstructed && h->ledge-h->y> -850 && h->ledge-h->y< -650){
                int facing=(h->yaw+8192)&0xc000;
                Sector shelf=actor_sector(h,h->x+((256*sine(facing))>>14),h->y-381,
                                    h->z+((256*sine(facing+16384))>>14));
                if(shelf.floor-shelf.ceiling>=762)h->goal=walk?54:19;
            }
            /* HangCollision 442787: a 512-high opening admits the crouched
               pull-up (87), with clearance checked at all three front probes. */
            if(h->state==10 && h->goal==10 && (keys&(TR3_FORWARD|TR3_CROUCH)) && !obstructed){
                HomeContact c={0};c.radius=100;c.positive=32512;c.negative=-384;c.facing=(int16_t)h->yaw;
                int facing=(int16_t)((h->yaw+8192)&0xc000);
                home_contact(h,&c,h->x+((4*sine(facing))>>14),h->y,h->z+((4*sine(facing+16384))>>14),h->room,762);
                if(c.front.floor> -850 && c.front.floor< -650 && !c.hit_static &&
                   c.front.floor-c.front.ceiling>=-256 && c.left2.floor-c.left2.ceiling>=-256 && c.right2.floor-c.right2.ceiling>=-256)h->goal=87;
            }
        }
        camera(h,0);return;
    }
    if((h->gravity && h->state!=14) || h->state==3 || h->state==11 || h->state==74 || (h->state>=25 && h->state<=28)){
        jump_motion(h,keys,travel_angle,old_x,old_y,old_z);camera(h,0);return;
    }
    if(crawl_collision(h,travel_angle,old_x,old_y,old_z) || ground_collision(h,keys,travel_angle,old_x,old_y,old_z,old_state,old_animation,old_frame)){
        Sector room=actor_sector(h,h->x,h->y-381,h->z);if(room.room>=0)h->room=room.room;
        camera(h,0);return;
    }
    int speed=h->speed=animation_speed(h);
    int dx=(speed*sine(travel_angle))>>14,dz=(speed*sine(travel_angle+16384))>>14;
    if(dx || dz){
        int x=h->x+dx,z=h->z+dz;
        int fx=x+((100*sine(travel_angle))>>14),fz=z+((100*sine(travel_angle+16384))>>14);
        Sector front=actor_sector(h,fx,h->y-381,fz);
        if((keys&TR3_ACTION) && (h->state==0 || h->state==1 || h->state==65) && (ground_vault(h,x,z) || ladder_mount(h,x,z))){
            camera(h,0);return;
        }
        if((!h->can_climb && (keys&TR3_ACTION) && ladder_face(h,x,h->y-381,z) && front.floor<h->y-384) ||
           (front.floor==-32512 && (h->state==0 || h->state==1)) ||
           (h->state==0 && front.floor-h->y>384)){
            solid_wall(h,x,z,fx,fz);
            Sector at=actor_sector(h,h->x,h->y-381,h->z);if(at.room>=0)h->room=at.room;
            if(h->animation==11 && (old_state==2 || old_state==6 || old_state==7 || old_state==20)){
                set_anim(h,old_animation,old_frame);h->state=old_state;
                h->goal=direction<0?7:direction>0?6:2;
                advance(h);
            }
        }else if(open_ground(h,x,z,1) && open_ground(h,fx,fz,0)){
            Sector s=actor_sector(h,x,h->y-381,z);
            int change=s.floor-h->y;
            if(change>384 && (h->state==1 || h->state==5 || h->state==73 || h->state==23 || h->state==45)){
                set_anim(h,h->state==5 || h->state==23?93:34,-1);
                h->goal=h->state;h->fall=0;h->gravity=1;h->x=x;h->z=z;h->room=s.room;
                camera(h,0);return;
            }
            if(change<=-128 && h->state==0)set_anim(h,h->frame>=27 && h->frame<=44?58:57,-1);
            if(change>128 && h->state==0)set_anim(h,h->frame>=28 && h->frame<=45?59:60,-1);
            /* 442abc: backward step-down chooses the original leading foot. */
            if(change>128 && change<384 && h->state==16)set_anim(h,h->frame>=964 && h->frame<=993?62:61,-1);
            if(change< -128 && h->state==1)set_anim(h,h->frame>=3 && h->frame<=14?56:55,-1);
            h->x=x;h->z=z;h->y+=h->state==1 && change>50?50:change;
            h->room=actor_sector(h,x,h->y-381,z).room;
        }else{set_anim(h,11,-1);h->goal=2;}
    }else if(h->state==1 || h->state==2 || h->state==14){
        Sector s=actor_sector(h,h->x,h->y-381,h->z);
        int change=s.floor-h->y;
        if(change>384){
            set_anim(h,34,-1);h->goal=3;h->gravity=1;h->fall=0;if(s.room>=0)h->room=s.room;
        }
        if(change>0 && change<=384)h->y+=h->state==1 && change>50?50:change;
    }
    if(h->state==0 || h->state==1 || h->state==2 || h->state==24 || h->state==32){
        Sector s=actor_sector(h,h->x,h->y-381,h->z);
        if(abs(s.tilt_x)>2 || abs(s.tilt_z)>2){
            int downhill=abs(s.tilt_z)>abs(s.tilt_x)?(s.tilt_z>0?-32768:0):(s.tilt_x>0?-16384:16384);
            int backwards=abs((int16_t)(downhill-h->yaw))>16384;
            int facing=(int16_t)(downhill+(backwards?32768:0));
            if(h->yaw!=facing || h->state!=(backwards?32:24)){
                set_anim(h,backwards?104:70,-1);h->yaw=facing;h->goal=h->state;
            }
        }else if(h->state==24 || h->state==32)h->goal=2;
    }
    camera(h,0);
}

const Tr3Bat *tr3_home_bats(const Tr3Home *h){HomeWorld *w=h->level->home_world;return w?w->bats:NULL;}
static void world_bat_sound(void *user,const Tr3Bat *b){Tr3Home *h=user;world_sound(h,157,h->room,b->x,b->y,b->z,0);}
static void world_effects(Tr3Home *h){
    HomeWorld *inventory=h->level->home_world;
    if(inventory && inventory->enabled){
        tr3_bats_tick(inventory->bats,inventory->statistics.ticks*4,&inventory->control_random,tr3_nav_random,world_bat_sound,h);
        for(int i=inventory->effects.active.head,next;i!=-1;i=next){
            next=inventory->effects.active.next[i];
            if((inventory->effects.object[i]==366 || inventory->effects.object[i]==367))gun_shell_tick(h,i);
            else if(inventory->effects.object[i]==306)world_diver_bolt(h,i);
            else if(inventory->effects.object[i]==369)world_willard_plasma(h,i);
            else if(inventory->effects.object[i]==368)world_tinnos_bolt(h,i);
            else if(inventory->effects.object[i]==372)world_sophia_fragment(h,i);
            else if(inventory->effects.object[i]==307 && inventory->shells[i].direction==1)world_lizard_gas_tick(h,i);
            else if(inventory->effects.object[i]==307)world_mines_flame_tick(h,i);
            else if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_EFFECTS,i,tr3_home_sound_random(h));
        }
    }
}
void tr3_home_step(Tr3Home *h,unsigned keys){
    int stat_x=h->x,stat_y=h->y,stat_z=h->z;
    HomeWorld *inventory=h->level->home_world;if(inventory && inventory->enabled){keys|=inventory->inventory_keys;inventory->inventory_keys=0;}
    h->bubble_events=0;
    h->sound_count=0;
    memset(h->sound_flags,0,sizeof h->sound_flags);
    if(h->frame_sink)h->frame_sink(h->sound_user,h,TR3_FRAME_BEGIN,-1,tr3_home_sound_random(h));
    world_control(h);
    world_effects(h);
    /* ControlPhase 42034b: wibble advances by four each simulation tick. */
    if(inventory && inventory->enabled)tr3_poison_tick(&h->health,&h->poison,(inventory->statistics.ticks*4)&255);
    if(h->frame_sink){
        h->frame_sink(h->sound_user,h,TR3_FRAME_BEFORE_LARA,-1,tr3_home_sound_random(h));
    }
    /* 444770 / 4446e0 / 444800: consume look directions before movement. */
    int look_horizontal=(keys&TR3_LOOK)!=0 && h->look_permitted;
    h->looking=look_horizontal;
    if(look_horizontal){
        if(keys&TR3_LEFT){keys&=~TR3_LEFT;if(h->head_yaw> -8008)h->head_yaw-=364;}
        else if(keys&TR3_RIGHT){keys&=~TR3_RIGHT;if(h->head_yaw<8008)h->head_yaw+=364;}
    }else{
        h->head_yaw=abs(h->head_yaw)<364?0:h->head_yaw-h->head_yaw/8;
        h->head_pitch=abs(h->head_pitch)<364?0:h->head_pitch-h->head_pitch/8;
    }
    int state=h->state,upv_riding=inventory && inventory->course.vehicle>=0 && inventory->items[inventory->course.vehicle].object==19;
    if(!upv_riding && (keys&TR3_LOOK) && (state==2 || state==10 || state==13 || state==56 || state==71 || state==72 || state==75 || state==80 || state==81 || state==86)){
        h->looking=1;
        if(keys&TR3_FORWARD){keys&=~TR3_FORWARD;if(h->head_pitch> -6370)h->head_pitch-=364;}
        else if(keys&TR3_BACK){keys&=~TR3_BACK;if(h->head_pitch<5460)h->head_pitch+=364;}
    }
    /* Above-water driver sets flag 8 before control; these handlers clear it
       for the following frame (sidesteps, side jumps, death and interactions). */
    h->look_permitted=1;
    if(!upv_riding)switch(h->state){case 8:case 12:case 21:case 22:case 26:case 27:case 36:case 37:case 39:case 40:case 41:case 42:case 43:case 44:case 67:h->look_permitted=0;break;}
    /* ResetLook 444800 also restores the torso with readied weapons. */
    if(h->hands_busy!=1 && world_vehicle(h)<0){h->torso_yaw=h->head_yaw;h->torso_pitch=h->head_pitch;}
    if(h->state==80 || h->state==81 || h->state==84 || h->state==85 || h->state==86)h->torso_yaw=h->torso_pitch=0;
    if(inventory && inventory->enabled)inventory->camera_defer=1;
    if(world_minecart_step(h,keys) || world_boat_step(h,keys) || world_biggun_step(h,keys) || world_quad_step(h,keys) || world_kayak_step(h,keys) || world_upv_step(h,keys)){
        if(inventory)inventory->camera_defer=0;camera(h,0);goto finish_step;
    }
    int contact_state=h->state,contact_x=h->x,contact_y=h->y,contact_z=h->z;
    move_lara(h,keys);
    world_creature_contacts(h,contact_state,contact_x,contact_y,contact_z);
    world_jungle_hazard_contacts(h,contact_state,contact_x,contact_y,contact_z);
    world_collisions(h,keys);
    world_water_switches(h,keys);
    world_pickups(h,keys);
    world_keyholes(h,keys);
    world_detonator_collision(h,contact_state,contact_x,contact_y,contact_z);
    world_zipline_mount(h,keys);
    world_blocks_collision(h,keys);
    world_boat_mount(h,keys,contact_x,contact_y,contact_z);
    world_minecart_mount(h,keys,contact_x,contact_y,contact_z);
    world_quad_mount(h,keys);
    world_kayak_collision(h,keys,contact_state,contact_x,contact_y,contact_z);
    world_biggun_mount(h,keys);
    world_upv_mount(h,keys,contact_state,contact_x,contact_y,contact_z);
    world_flares(h,keys);
    world_guns(h,keys);
    if(h->state==19){
        Sector s=actor_sector(h,h->x,h->y-381,h->z);if(s.room>=0)h->room=s.room;
    }
    h->can_climb=ladder_face(h,h->x,h->y-381,h->z);
    Sector s=actor_sector(h,h->x,h->y,h->z);
    if(s.room>=0)world_triggers(h,s.room);
    if(inventory && inventory->enabled){inventory->camera_defer=0;camera(h,0);}
finish_step:
    if(inventory && (inventory->campaign_level==16 || inventory->campaign_level==17)){int exposure=tr3_home_exposure(h);exposure=tr3_cold_step(exposure,h->water,&h->health);inventory->campaign_reserved=(inventory->campaign_reserved&0x3ffffu)|((unsigned)(exposure+2)<<18);}
    world_flood_tick(h);
    if(inventory && inventory->enabled){
        uint32_t dx=(uint32_t)(h->x-stat_x),dy=(uint32_t)(h->y-stat_y),dz=(uint32_t)(h->z-stat_z);
        inventory->statistics.distance+=(uint32_t)sqrt((double)(dx*dx+dy*dy+dz*dz));
        inventory->statistics.ticks++;
    }
}
#include "tr3_home_cinematic.h"


#include "tr3_home_save.h"


/* Presentation identity: fixed shots must cut rather than sweep. */
int tr3_home_camera_shot(const Tr3Home *h){
 const HomeWorld *w=h->level?h->level->home_world:NULL;return w && w->fixed_active?w->fixed_index+1:0;
}
