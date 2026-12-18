/* Movable blocks: owned tomb3.exe 456b50..457752. Floor overlays leave
   the imported level bytes intact and move with the settled block. */
static void world_block_floor_set(Tr3Home *h,Tr3HomeItem *p,int present){
    if(!present && p->door_sectors[0]){
        unsigned box=(tr3_u16(p->door_sectors[0]+2)>>4)&2047;
        if(box<h->level->boxes.count){uint8_t *b=(uint8_t *)h->level->boxes.data+8*box;if(b[7]&128)b[7]&=~64;}
    }
    p->door_sectors[0]=NULL;if(!present)return;
    Tr3Home query=*h;query.room=p->room;
    Sector s=actor_sector(&query,p->x,p->y,p->z);
    const uint8_t *raw=world_sector(h->level,s.room,p->x,p->z);if(!raw)return;
    int floor=(int8_t)raw[5]*256;
    if(floor==-32512)floor=s.base_ceiling;
    floor-=1024;
    if(floor==s.base_ceiling)floor=-32512;
    p->floor=floor;p->door_sectors[0]=raw;
    unsigned box=(tr3_u16(raw+2)>>4)&2047;
    if(box<h->level->boxes.count){uint8_t *b=(uint8_t *)h->level->boxes.data+8*box;if(b[7]&128)b[7]|=64;}
}
/* InitialiseMovingBlock's connected navigation-box clear, 456ba0. */
static void world_block_nav_clear(Tr3Home *h,int room,int x,int y,int z){
    Tr3Home q=*h;q.room=room;Sector at=actor_sector(&q,x,y,z);
    const uint8_t *s=world_sector(h->level,at.room,x,z);if(!s)return;
    unsigned box=(tr3_u16(s+2)>>4)&2047;if(box>=h->level->boxes.count)return;
    uint8_t *b=(uint8_t *)h->level->boxes.data+8*box;b[7]&=~64;int height=tr3_i16(b+4);
    static const int steps[4][2]={{1024,0},{-1024,0},{0,1024},{0,-1024}};
    for(int i=0;i<4;i++){
        int xx=x+steps[i][0],zz=z+steps[i][1];q.room=at.room;Sector next=actor_sector(&q,xx,y,zz);
        s=world_sector(h->level,next.room,xx,zz);if(!s)continue;box=(tr3_u16(s+2)>>4)&2047;if(box>=h->level->boxes.count)continue;
        b=(uint8_t *)h->level->boxes.data+8*box;
        if(tr3_i16(b+4)==height && (b[7]&192)==192)world_block_nav_clear(h,next.room,xx,y,zz);
    }
}
static void world_blocks_init(Tr3Home *h){
    HomeWorld *w=h->level->home_world;
    for(unsigned i=0;i<w->count;i++)if(w->items[i].object>=97 && w->items[i].object<=100){Tr3HomeItem *p=w->items+i;world_block_nav_clear(h,p->room,p->x,p->y,p->z);if(p->status!=3)world_block_floor_set(h,p,1);}
}
static int world_block_test(Tr3Home *h,Tr3HomeItem *p,int quadrant,int pull){
    Tr3Home query=*h;query.room=p->room;
    Sector at=actor_sector(&query,p->x,p->y,p->z);
    if(at.base_floor!=-32512 && at.base_floor!=p->y-1024)return 0;
    int dx=(quadrant==1?1024:quadrant==3?-1024:0)*(pull?-1:1);
    int dz=(quadrant==0?1024:quadrant==2?-1024:0)*(pull?-1:1);
    int x=p->x+dx,z=p->z+dz;
    Sector to=actor_sector(&query,x,p->y,z);
    const uint8_t *raw=world_sector(h->level,to.room,x,z);
    if(cleaner_blocked(h,raw))return 0;
    HomeContact c={0};c.radius=500;c.quadrant=(int16_t)quadrant;
    if(contact_statics(h,&c,x,p->y,z,to.room,1000) || to.base_floor!=p->y)return 0;
    if(!pull && to.type)return 0;
    Sector head=actor_sector(&query,x,p->y-1024+(pull?0:100),z);
    if((pull?head.base_ceiling:head.ceiling)>p->y-1024+(pull?0:100))return 0;
    if(pull){
        Sector back=actor_sector(&query,x+dx,p->y,z+dz);
        if(back.base_floor!=p->y)return 0;
        back=actor_sector(&query,x+dx,p->y-762,z+dz);
        if(back.base_ceiling>p->y-762)return 0;
        back=actor_sector(h,h->x+dx,h->y,h->z+dz);
        c.radius=100;c.quadrant=(int16_t)((quadrant-2)&3);
        if(contact_statics(h,&c,h->x+dx,h->y,h->z+dz,back.room,762))return 0;
    }
    p->item_flags[0]=(int16_t)(h->yaw+(pull?32768:0));return 1;
}
static int world_block_bounds(const Tr3Home *h,const Tr3HomeItem *p){
    int dx=h->x-p->x,dz=h->z-p->z;
    int x=(dx*sine(p->yaw+16384)-dz*sine(p->yaw))>>14,z=(dz*sine(p->yaw+16384)+dx*sine(p->yaw))>>14;
    return abs(x)<=300 && z>=-692 && z<=-512 && h->y==p->y && abs(h->pitch)<=1820 && abs(h->roll)<=1820 && abs((int16_t)(h->yaw-p->yaw))<=5460;
}
static void world_blocks_collision(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled || !(keys&TR3_ACTION) || h->gravity)return;
    for(unsigned i=0;i<w->count;i++){
        Tr3HomeItem *p=w->items+i;if(p->object<97 || p->object>100 || p->status==1 || p->status==3 || h->y!=p->y)continue;
        int q=((uint16_t)(h->yaw+8192))>>14;
        if(h->state==2 && !h->hands_busy){
            p->yaw=(int16_t)(q*16384);
            if(!world_block_bounds(h,p))continue;
            if(actor_sector(h,p->x,p->y,p->z).room!=p->room)continue;
            if(q&1)h->x=(h->x&~1023)+(q==1?924:100);
            else h->z=(h->z&~1023)+(q==0?924:100);
            h->yaw=p->yaw;h->goal=38;advance(h);
            if(h->state==38)h->hands_busy=1;
        }else if(h->state==38 && h->frame==tr3_i16(h->level->animations.data+32*120+16)+19 && world_block_bounds(h,p)){
            int pull=!(keys&TR3_FORWARD);
            if(!(keys&(TR3_FORWARD|TR3_BACK)) || !world_block_test(h,p,q,pull))continue;
            p->goal=pull?3:2;h->goal=pull?37:36;
            world_activate(w,p);world_block_floor_set(h,p,0);world_animate(h->level,p);advance(h);
            h->head_yaw=h->head_pitch=h->torso_yaw=h->torso_pitch=0;
        }
    }
}
static void world_block_control(Tr3Home *h,Tr3HomeItem *p){
    if(p->flags&0x100){world_block_floor_set(h,p,0);p->status=3;world_deactivate(h->level->home_world,p);return;}
    world_animate(h->level,p);
    Tr3Home query=*h;query.room=p->room;Sector at=actor_sector(&query,p->x,p->y,p->z);
    if(p->y<at.floor)p->gravity=1;
    else if(p->gravity){p->gravity=0;p->status=2;p->y=at.floor;world_sound(h,70,p->room,p->x,p->y,p->z,0);}
    p->room=at.room;world_link_room(h->level->home_world,p);
    if(p->status==2){
        p->status=0;world_deactivate(h->level->home_world,p);world_block_floor_set(h,p,1);
        query.x=p->x;query.y=p->y;query.z=p->z;query.room=p->room;world_triggers_kind(&query,p->room,1);
    }
}
