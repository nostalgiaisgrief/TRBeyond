/* CreatureCollision 41ea60, ObjectCollision 41ebd0, TestBoundsCollide 41f0e0,
   TestCollision 467e40 and ItemPushLara 41eda0. */
static Tr3HomeItem creature_lara_item(const Tr3Home *h){
    return (Tr3HomeItem){.object=0,.x=h->x,.y=h->y,.z=h->z,.yaw=h->yaw,.pitch=h->pitch,.roll=h->roll,.animation=h->animation,.frame=h->frame};
}
static int creature_bounds(const Tr3Home *h,const Tr3HomeItem *p,int radius){
    Tr3HomeItem lara=creature_lara_item(h);const uint8_t *f=world_item_frame(h->level,p),*g=world_item_frame(h->level,&lara);
    if(p->y+tr3_i16(f+6)<=h->y+tr3_i16(g+4) || p->y+tr3_i16(f+4)>=h->y+tr3_i16(g+6))return 0;
    int dx=h->x-p->x,dz=h->z-p->z,s=sine(p->yaw),c=sine(p->yaw+16384);
    int x=(dx*c-dz*s)>>14,z=(dz*c+dx*s)>>14;
    return x>=tr3_i16(f)-radius && x<=tr3_i16(f+2)+radius && z>=tr3_i16(f+8)-radius && z<=tr3_i16(f+10)+radius;
}
static unsigned creature_touch(const Tr3Home *h,const Tr3HomeItem *p){
    int a[32][4],b[32][4],origin[3]={0,0,0};Tr3HomeItem lara=creature_lara_item(h);
    int na=gun_spheres(h->level,p,origin,0,0,a),nb=gun_spheres(h->level,&lara,origin,0,0,b);unsigned mask=0;
    for(int i=0;i<na;i++)if(a[i][3]>0)for(int j=0;j<nb;j++)if(b[j][3]>0){
        int dx=a[i][0]-b[j][0],dy=a[i][1]-b[j][1],dz=a[i][2]-b[j][2],radius=a[i][3]+b[j][3];
        if((int64_t)dx*dx+(int64_t)dy*dy+(int64_t)dz*dz<(int64_t)radius*radius){mask|=1u<<i;break;}
    }
    return mask;
}
static void creature_flinch(Tr3Home *h,const Tr3HomeItem *p,int pushing){
    const uint8_t *f=world_item_frame(h->level,p);if(tr3_i16(f+6)-tr3_i16(f+4)<=256)return;
    HomeWorld *w=h->level->home_world;int s=sine(p->yaw),c=sine(p->yaw+16384);
    int mx=(tr3_i16(f)+tr3_i16(f+2))/2,mz=(tr3_i16(f+8)+tr3_i16(f+10))/2;
    int angle=tr3_angle(h->z-p->z-((c*mz-s*mx)>>14),h->x-p->x-((c*mx+s*mz)>>14));
    w->hit_direction=((uint16_t)(h->yaw+32768-angle+8192))>>14;
    /* 41eba4: no-push branch is silent and caps at 30; 41efbd caps at 34. */
    if(pushing && !w->hit_frame)world_sound(h,31,h->room,h->x,h->y,h->z,0);
    int cap=pushing?34:30;if(++w->hit_frame>cap)w->hit_frame=cap;
}
static void creature_push_spaz(Tr3Home *h,const Tr3HomeItem *p,HomeContact *coll,int spaz){
    const uint8_t *f=world_item_frame(h->level,p);int s=sine(p->yaw),c=sine(p->yaw+16384),dx=h->x-p->x,dz=h->z-p->z;
    int enemy=p->object==106 || p->object==49 || p->object==40 || p->object==44 || p->object==45 || p->object==46 || p->object==42 || p->object==50 || p->object==57 || ((p->object==56 || p->object==39) || (p->object==61 || p->object==64)) || (p->object==51 || p->object==63) || (p->object==53 || (p->object==65 || (p->object==62 || p->object==60))) || (p->object==22 || p->object==41) || p->object==23 || p->object==27 || p->object==20 || p->object==21 || p->object==26 || p->object==25 || p->object==32 || p->object==35 || p->object==36 || p->object==34 || p->object==288 || p->object==37 || p->object==287 || p->object==73 || p->object==29 || p->object==70 || p->object==69 || p->object==28 || p->object==71;
    int x=(dx*c-dz*s)>>14,z=(dz*c+dx*s)>>14,r=enemy?0:coll->radius;
    int xmin=tr3_i16(f)-r,xmax=tr3_i16(f+2)+r,zmin=tr3_i16(f+8)-r,zmax=tr3_i16(f+10)+r;
    if(abs(dx)>4608 || abs(dz)>4608 || x<xmin || x>xmax || z<zmin || z>zmax)return;
    if(spaz && (enemy || world_door(p->object)))creature_flinch(h,p,1);
    int left=x-xmin,right=xmax-x,front=zmax-z,back=z-zmin;
    if(left<=right && left<=front && left<=back)x-=left;
    else if(right<=left && right<=front && right<=back)x+=right;
    else if(front<=left && front<=right && front<=back)z+=front;
    else z-=back;
    h->x=p->x+((c*x+s*z)>>14);h->z=p->z+((c*z-s*x)>>14);
    int facing=coll->facing;coll->positive=32512;coll->negative=-384;coll->ceiling=0;
    coll->facing=(int16_t)tr3_angle(h->z-coll->old[2],h->x-coll->old[0]);
    home_contact(h,coll,h->x,h->y,h->z,h->room,762);coll->facing=(int16_t)facing;
    if(coll->type){h->x=coll->old[0];h->z=coll->old[2];}
    else {coll->old[0]=h->x;coll->old[1]=h->y;coll->old[2]=h->z;Sector sector=actor_sector(h,h->x,h->y-10,h->z);if(sector.room>=0)h->room=sector.room;}
}
static void creature_push(Tr3Home *h,const Tr3HomeItem *p,HomeContact *coll){creature_push_spaz(h,p,coll,1);}
/* Above-water state control routines set collision bits 0x10 (push) and
   0x20 (flinch) separately. Crawling and swan dives retain push only. */
static int creature_spaz_enabled(int state){
    return state!=52 && state!=53 && state!=80 && state!=81 && state!=84 && state!=85 && state!=86;
}
static int creature_push_enabled(int state){
    switch(state){
    case 8:case 10:case 19:case 30:case 31:case 36:case 37:case 38:case 39:case 40:case 41:case 42:case 43:
    case 54:case 55:case 56:case 57:case 58:case 59:case 60:case 61:case 67:case 75:case 76:case 77:case 78:case 79:return 0;
    default:return 1;
    }
}
static void creature_contact_response(Tr3Home *h,const Tr3HomeItem *p,HomeContact *coll,int flags){
    if(flags&0x10)creature_push_spaz(h,p,coll,(flags&0x20)!=0);
    else if(flags&0x20)creature_flinch(h,p,0);
}
static void world_creature_contacts(Tr3Home *h,int state,int old_x,int old_y,int old_z){
    HomeWorld *w=h->level->home_world;if(!w || !w->enabled)return;w->hit_direction=-1;w->hit_duck=state==71 || state==72;
    if(h->health<=0 || (unsigned)h->room>=h->level->room_count)return;
    const Tr3Room *room=h->level->rooms+h->room;
    HomeContact coll={0};coll.radius=100;coll.old[0]=old_x;coll.old[1]=old_y;coll.old[2]=old_z;
    for(unsigned ri=0;ri<=room->portals.count;ri++){
        int number=ri?tr3_u16(room->portals.data+(ri-1)*32):h->room;
        for(unsigned before=UINT32_MAX;;){
            Tr3HomeItem *p=NULL;
            for(int n=0;n<HOME_CREATURES;n++){int index=w->creatures[n].index;if(index<0)continue;Tr3HomeItem *q=w->items+index;
                if(q->room==number && q->room_order<before && (!p || q->room_order>p->room_order))p=q;}
            if(!p)break;before=p->room_order;
            if(p->object==58)continue; /* ObjectCollision, handled with the hazards. */
            /* CreatureDie 41583b clears collidable (0x20); LaraBaddieCollision
               41e995 skips the corpse. Keep collision during the death animation. */
            if((p->object==49 || p->object==40 || p->object==44 || p->object==45 || p->object==46 || p->object==42 || p->object==50 || p->object==57 || ((p->object==56 || p->object==39) || (p->object==61 || p->object==64)) || (p->object==51 || p->object==63) || (p->object==53 || (p->object==65 || (p->object==62 || p->object==60))) || (p->object==22 || p->object==41) || p->object==23 || p->object==27 || p->object==20 || p->object==21 || p->object==26 || p->object==25 || p->object==32 || p->object==35 || p->object==36 || p->object==34 || p->object==288 || p->object==37 || p->object==287 || p->object==73 || p->object==29 || p->object==70 || p->object==69 || p->object==71 || p->object==28) && p->status==2){p->touch=0;continue;}
            if(p->object==287 && p->health<=0){p->touch=0;continue;}
            if(p->status==3 || abs(h->x-p->x)>=4096 || abs(h->y-p->y)>=4096 || abs(h->z-p->z)>=4096 || !creature_bounds(h,p,100))continue;
            p->touch=(int)creature_touch(h,p);
            if((p->object==49 || p->object==40 || p->object==44 || p->object==45 || p->object==46 || p->object==42 || p->object==50 || p->object==57 || ((p->object==56 || p->object==39) || (p->object==61 || p->object==64)) || (p->object==51 || p->object==63) || (p->object==53 || (p->object==65 || (p->object==62 || p->object==60))) || (p->object==22 || p->object==41) || p->object==23 || p->object==27 || p->object==20 || p->object==21 || p->object==26 || p->object==25 || p->object==32 || p->object==35 || p->object==36 || p->object==34 || p->object==288 || p->object==37 || p->object==287 || p->object==73 || p->object==29 || p->object==70 || p->object==69 || p->object==71 || p->object==28) && h->water==1)continue;
            if(p->touch){
                int push=creature_push_enabled(state),spaz=push && creature_spaz_enabled(state);
                creature_contact_response(h,p,&coll,(push?0x10:0)|(spaz?0x20:0));
            }
        }
    }
    if(w->hit_direction<0)w->hit_frame=0;
}
