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
#include "../player/tr3_home_collision.h"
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
