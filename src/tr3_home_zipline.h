/* Owned tomb3.exe: ZiplineCollision 4448a0, ZiplineControl 444980. */
static void world_zipline_mount(Tr3Home *h,unsigned keys){
    HomeWorld *w=h->level->home_world;
    if(!w || !w->enabled || !(keys&TR3_ACTION) || h->gravity || h->hands_busy || h->state!=2)return;
    for(unsigned i=0;i<w->count;i++){
        Tr3HomeItem *p=w->items+i;if(p->object!=127 || p->status)continue;
        int dx=h->x-p->x,dz=h->z-p->z;
        int x=(dx*sine(p->yaw+16384)-dz*sine(p->yaw))>>14,z=(dz*sine(p->yaw+16384)+dx*sine(p->yaw))>>14;
        if(x< -256 || x>256 || z<256 || z>512 || abs(h->y-p->y)>100 || h->pitch || h->roll || abs((int16_t)(h->yaw-p->yaw))>4550)continue;
        h->yaw=p->yaw;h->pitch=h->roll=0;
        int ax=p->x+((371*sine(p->yaw))>>14),az=p->z+((371*sine(p->yaw+16384))>>14);
        Sector dest=actor_sector(h,ax,p->y,az);
        if(abs(dest.floor-h->y)<=256 && abs(dest.ceiling-h->y)>=762){h->x=ax;h->y=p->y;h->z=az;}
        h->hands_busy=1;h->goal=70;
        for(int tick=0;tick<256 && h->state!=19;tick++)advance(h);
        world_activate(w,p);p->status=1;p->flags|=0x100;return;
    }
}
static void world_zipline_control(Tr3Home *h,Tr3HomeItem *p){
    if(p->status!=1)return;
    if(!(p->flags&0x100)){
        HomeWorld *w=h->level->home_world;const uint8_t *raw=h->level->items.data+24*(p-w->items);
        p->x=tr3_i32(raw+4);p->y=tr3_i32(raw+8);p->z=tr3_i32(raw+12);p->room=tr3_u16(raw+2);
        const uint8_t *m=tr3_model(h->level,127);p->animation=tr3_u16(m+16);p->frame=tr3_u16(h->level->animations.data+32*p->animation+16);
        p->state=p->goal=1;p->status=0;world_deactivate(h->level->home_world,p);world_link_room(w,p);return;
    }
    int waiting=p->state==1;world_animate(h->level,p);if(waiting)return;
    if(p->fall<100)p->fall+=5;
    p->x+=(p->fall*sine(p->yaw))>>14;p->z+=(p->fall*sine(p->yaw+16384))>>14;p->y+=p->fall>>2;
    Tr3Home query=*h;query.room=p->room;
    Sector at=actor_sector(&query,p->x,p->y,p->z);if(at.room>=0)p->room=at.room;
    world_link_room(h->level->home_world,p);
    int riding=h->state==70;
    if(riding){h->x=p->x;h->y=p->y;h->z=p->z;}
    query.room=p->room;int x=p->x+((1024*sine(p->yaw))>>14),z=p->z+((1024*sine(p->yaw+16384))>>14),y=p->y+64;
    Sector ahead=actor_sector(&query,x,y,z);
    if(ahead.floor>y+256 && ahead.ceiling<y-256){world_sound(h,280,p->room,p->x,p->y,p->z,0);return;}
    if(riding){h->goal=3;advance(h);h->gravity=1;h->speed=p->fall;h->fall=p->fall>>2;}
    world_sound(h,281,p->room,p->x,p->y,p->z,0);
    p->status=0;world_deactivate(h->level->home_world,p);p->flags=(uint16_t)(p->flags-0x100);
}
