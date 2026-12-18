/* Ground contact reconstruction from owned tomb3.exe 41d500 / 41e170.
   Keep the six probes and response separate: collision is not a boolean
   permission to move. The original can correct a side while moving forward. */
typedef struct {int floor,ceiling,type;} HomeProbe;
typedef struct {
    HomeProbe mid,front,left,right,left2,right2;
    int radius,positive,negative,ceiling,shift[3],old[3];
    int16_t old_state,old_animation,old_frame,facing,quadrant,type;
    uint32_t trigger;
    int8_t tilt_x,tilt_z;
    uint8_t hit_ceiling,hit_static;
    uint16_t flags,padding;
} HomeContact;
static int contact_grid_shift(int a,int b){
    if((a>>10)==(b>>10))return 0;
    return (b>>10)>(a>>10)?1025-(a&1023):-1-(a&1023);
}
static HomeProbe contact_probe(const Tr3Home *h,int x,int y,int z,int height,int *room){
    Tr3Home probe=*h;probe.room=*room;
    Sector s=actor_sector(&probe,x,y-height-160,z);if(s.room>=0)*room=s.room;
    return (HomeProbe){s.floor==-32512?-32512:s.floor-y,s.ceiling==-32512?-32512:s.ceiling-(y-height),s.type};
}
static int contact_bad(const HomeContact *c,HomeProbe p){return p.floor>c->positive || p.floor<c->negative || p.ceiling>c->ceiling;}
static void contact_slope(HomeContact *c,HomeProbe *p){
    if((c->flags&3)==1 && (p->type==2 || p->type==3) && p->floor<0)p->floor=-32767;
    else if((c->flags&4) && (p->type==2 || p->type==3) && p->floor>0)p->floor=512;
}
static int contact_statics(const Tr3Home *h,HomeContact *c,int x,int y,int z,int room,int height){
    int rooms[9],count=1;rooms[0]=room;c->hit_static=0;
    for(int v=0;v<2;v++)for(int i=0;i<4;i++){
        int xx=x+(i&1?-1:1)*(c->radius+50),zz=z+(i&2?-1:1)*(c->radius+50);
        Tr3Home sample=*h;sample.room=room;Sector s=actor_sector(&sample,xx,y-v*(height+50),zz);
        int j=0;while(j<count && rooms[j]!=s.room)j++;
        if(j==count && s.room>=0)rooms[count++]=s.room;
    }
    for(int n=0;n<count;n++){
        if((unsigned)rooms[n]>=h->level->room_count)continue;
        const Tr3Room *r=h->level->rooms+rooms[n];
        for(unsigned i=0;i<r->statics.count;i++){
            const uint8_t *p=r->statics.data+20*i,*m=NULL;
            for(unsigned j=0;j<h->level->statics.count;j++)if(tr3_u32(h->level->statics.data+32*j)==tr3_u16(p+18)){m=h->level->statics.data+32*j;break;}
            if(!m || (tr3_u16(m+30)&1))continue;
            int yaw=tr3_i16(p+12),xmin=tr3_i16(m+18),xmax=tr3_i16(m+20),zmin=tr3_i16(m+26),zmax=tr3_i16(m+28);
            int a=xmin,b=xmax;
            if(yaw==16384){xmin=zmin;xmax=zmax;zmin=-b;zmax=-a;}
            else if(yaw==-16384){xmin=-zmax;xmax=-zmin;zmin=a;zmax=b;}
            else if(yaw==-32768){xmin=-b;xmax=-a;a=zmin;zmin=-zmax;zmax=-a;}
            xmin+=tr3_i32(p);xmax+=tr3_i32(p);zmin+=tr3_i32(p+8);zmax+=tr3_i32(p+8);
            if(x+c->radius<=xmin || x-c->radius>=xmax || z+c->radius<=zmin || z-c->radius>=zmax ||
               y<=tr3_i32(p+4)+tr3_i16(m+22) || y-height>=tr3_i32(p+4)+tr3_i16(m+24))continue;
            int dx=x+c->radius-xmin < xmax-(x-c->radius)?xmin-x-c->radius:xmax-x+c->radius;
            int dz=z+c->radius-zmin < zmax-(z-c->radius)?zmin-z-c->radius:zmax-z+c->radius;
            if(!(c->quadrant&1)){
                if(abs(dx)>c->radius){c->shift[0]=c->old[0]-x;c->shift[2]=dz;c->type=1;}
                else if(dx){c->shift[0]=dx;c->shift[2]=0;c->type=(dx>0)==(c->quadrant==0)?2:4;}
            }else{
                if(abs(dz)>c->radius){c->shift[0]=dx;c->shift[2]=c->old[2]-z;c->type=1;}
                else if(dz){c->shift[0]=0;c->shift[2]=dz;c->type=(dz>0)==(c->quadrant==3)?2:4;}
            }
            c->hit_static=1;return 1;
        }
    }
    return 0;
}
static void home_contact(const Tr3Home *h,HomeContact *c,int x,int y,int z,int room,int height){
    c->type=0;c->shift[0]=c->shift[1]=c->shift[2]=0;c->quadrant=((uint16_t)(c->facing+8192))>>14;
    int midroom=room;c->mid=contact_probe(h,x,y,z,height,&midroom);
    Tr3Home sample=*h;sample.room=room;Sector mid=actor_sector(&sample,x,y-height-160,z);
    Sector tilt=sector_read(h->level,mid.room,x,z,0);
    for(unsigned i=0;i<h->level->room_count && tilt.pit!=255 && tilt.pit_split!=1;i++)tilt=sector_read(h->level,tilt.pit,x,z,0);
    c->tilt_x=h->y+512<tilt.base_floor?0:(int8_t)tilt.tilt_x;c->tilt_z=h->y+512<tilt.base_floor?0:(int8_t)tilt.tilt_z;
    int radius=c->radius,fx=(radius*sine(c->facing))>>14,fz=(radius*sine(c->facing+16384))>>14;
    int lx, lz, rx, rz;
    switch(c->quadrant){
    case 0:fz=radius;lx=-radius;lz=radius;rx=radius;rz=radius;break;
    case 1:fx=radius;lx=radius;lz=radius;rx=radius;rz=-radius;break;
    case 2:fz=-radius;lx=radius;lz=-radius;rx=-radius;rz=-radius;break;
    default:fx=-radius;lx=-radius;lz=-radius;rx=-radius;rz=radius;break;
    }
    c->front=contact_probe(h,x+fx,y,z+fz,height,&midroom);
    HomeProbe farther=contact_probe(h,x+2*fx,y,z+2*fz,height,&midroom);
    if((c->flags&3) && (c->front.type==2 || c->front.type==3) && c->front.floor<c->mid.floor && farther.floor<c->front.floor)c->front.floor=-32767;
    else if((c->flags&4) && (c->front.type==2 || c->front.type==3) && c->front.floor>c->mid.floor)c->front.floor=512;
    int side=room;c->left=contact_probe(h,x+lx,y,z+lz,height,&side);contact_slope(c,&c->left);
    c->left2=contact_probe(h,x+lx,y,z+lz,height,&midroom);contact_slope(c,&c->left2);
    side=room;c->right=contact_probe(h,x+rx,y,z+rz,height,&side);contact_slope(c,&c->right);
    c->right2=contact_probe(h,x+rx,y,z+rz,height,&midroom);contact_slope(c,&c->right2);
    int spread=abs(h->yaw-c->facing)>28672?12288:16384;
    side=room;HomeProbe flank1=contact_probe(h,x+((250*sine(c->facing-spread))>>14),y,z+((250*sine(c->facing-spread+16384))>>14),height,&side);
    side=room;HomeProbe flank2=contact_probe(h,x+((250*sine(c->facing+spread))>>14),y,z+((250*sine(c->facing+spread+16384))>>14),height,&side);
    if(contact_statics(h,c,x,y,z,midroom,height)){
        sample.room=midroom;Sector s=actor_sector(&sample,x+c->shift[0],y,z+c->shift[2]);
        if(s.floor<y-512 || s.ceiling>y-height){c->shift[0]=-c->shift[0];c->shift[2]=-c->shift[2];}
    }
    if(c->mid.floor==-32512 || c->mid.floor-c->mid.ceiling<=0){
        c->shift[0]=c->old[0]-x;c->shift[1]=c->old[1]-y;c->shift[2]=c->old[2]-z;c->type=c->mid.floor==-32512?1:32;return;
    }
    if(c->mid.ceiling>=0){c->flags|=64;c->shift[1]=c->mid.ceiling;c->type=8;}
    if(contact_bad(c,flank1) && contact_bad(c,flank2)){c->shift[0]=c->old[0]-x;c->shift[2]=c->old[2]-z;c->type=1;return;}
    if(contact_bad(c,c->front)){
        if(c->front.type==3 || c->front.type==4){c->shift[0]=c->old[0]-x;c->shift[2]=c->old[2]-z;}
        else if(c->quadrant&1){c->shift[0]=contact_grid_shift(x+fx,x);c->shift[2]=c->old[2]-z;}
        else{c->shift[0]=c->old[0]-x;c->shift[2]=contact_grid_shift(z+fz,z);}
        c->type=1;return;
    }
    if(c->front.ceiling==c->ceiling){c->shift[0]=c->old[0]-x;c->shift[1]=c->old[1]-y;c->shift[2]=c->old[2]-z;c->type=16;return;}
    int left=contact_bad(c,c->left),right=contact_bad(c,c->right);
    if(left || right){
        HomeProbe p=left?c->left:c->right;
        if(p.type==4){c->shift[0]=c->old[0]-x;c->shift[2]=c->old[2]-z;}
        else if(c->quadrant&1)c->shift[2]=contact_grid_shift(z+(left?lz:rz),z+fz);
        else c->shift[0]=contact_grid_shift(x+(left?lx:rx),x+fx);
        c->type=left?2:4;
    }
}
