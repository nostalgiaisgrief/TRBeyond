#ifndef TR3_HOME_GUN_GEOMETRY_H
#define TR3_HOME_GUN_GEOMETRY_H
/* Boolean visibility used by targeting (422370, 422410, 422700).
   The impact-point clipping API is kept separate from this predicate. */
static int gun_los_axis(const Tr3Home *h,const int from[3],const int to[3],int start_room,int axis,int *end_room){
    int other=axis==0?2:0,delta=to[axis]-from[axis];if(!delta)return 1;
    int step=delta>0?1:-1,du=(to[other]-from[other])*1024/delta,dy=(to[1]-from[1])*1024/delta;
    int edge=step>0?from[axis]|1023:from[axis]&~1023,offset=edge-from[axis];
    int u=from[other]+((int32_t)((uint32_t)du*(uint32_t)offset)>>10),y=from[1]+((int32_t)((uint32_t)dy*(uint32_t)offset)>>10),room=start_room;
    while(step>0?edge<to[axis]:edge>to[axis]){
        for(int side=0;side<2;side++){
            int xyz[3];xyz[axis]=edge+side*step;xyz[other]=u;xyz[1]=y;Tr3Home probe=*h;probe.room=room;
            Sector s=actor_sector(&probe,xyz[0],y,xyz[2]);room=s.room;
            if(y>s.floor || y<s.ceiling)return 0;
        }
        edge+=step*1024;u+=step*du;y+=step*dy;
    }
    *end_room=room;return 1;
}
static int gun_los(const Tr3Home *h,const int from[3],const int to[3],int from_room,int to_room){
    int first=abs(to[2]-from[2])>abs(to[0]-from[0])?0:2,room=to_room;
    if(!gun_los_axis(h,from,to,from_room,first,&room) || !gun_los_axis(h,from,to,from_room,2-first,&room))return 0;
    Tr3Home probe=*h;probe.room=room;Sector s=actor_sector(&probe,to[0],to[1],to[2]);
    return to[1]<=s.floor && to[1]>=s.ceiling;
}
/* Mutable LOS endpoint, 422370. The two axis passes run even if the
   first clips; -1 means blocked on the near face, 0 on the far face. */
static int gun_rooms[1024],gun_room_count;
static int gun_clip_axis(const Tr3Home *h,const int from[4],int to[4],int axis){
    int other=2-axis,delta=to[axis]-from[axis];if(!delta)return 1;
    gun_rooms[0]=from[3];gun_room_count=1;
    int step=delta>0?1:-1,du=(to[other]-from[other])*1024/delta,dy=(to[1]-from[1])*1024/delta;
    int edge=step>0?from[axis]|1023:from[axis]&~1023,offset=edge-from[axis];
    int u=from[other]+((int32_t)((uint32_t)du*(uint32_t)offset)>>10),y=from[1]+((int32_t)((uint32_t)dy*(uint32_t)offset)>>10),room=from[3],previous=room;
    while(step>0?edge<to[axis]:edge>to[axis]){
        for(int side=0;side<2;side++){
            int xyz[3];xyz[axis]=edge+side*step;xyz[other]=u;xyz[1]=y;Tr3Home probe=*h;probe.room=room;
            Sector sector=actor_sector(&probe,xyz[0],y,xyz[2]);room=sector.room;
            if(y>sector.floor || y<sector.ceiling){to[axis]=edge;to[other]=u;to[1]=y;to[3]=side?previous:room;return side?0:-1;}
            if(!side){previous=room;if(gun_rooms[gun_room_count-1]!=room && gun_room_count<1024)gun_rooms[gun_room_count++]=room;}
        }
        edge+=step*1024;u+=step*du;y+=step*dy;
    }
    to[3]=room;return 1;
}
static int gun_clip(const Tr3Home *h,const int from[4],int to[4]){
    gun_rooms[0]=from[3];gun_room_count=1;
    int axis=abs(to[2]-from[2])>abs(to[0]-from[0])?0:2;
    int first=gun_clip_axis(h,from,to,axis),second=gun_clip_axis(h,from,to,2-axis);if(!second)return 0;
    Tr3Home probe=*h;probe.room=to[3];Sector sector=actor_sector(&probe,to[0],to[1],to[2]);to[3]=sector.room;probe.room=to[3];
    sector=actor_sector(&probe,to[0],to[1],to[2]);int floor=to[1]>sector.floor,ceiling=to[1]<sector.ceiling;
    if(floor || ceiling){
        int base[3],point[3];for(int k=0;k<3;k++)base[k]=from[k]+(((to[k]-from[k])*7)>>3);
        for(int n=3;n>0;n--){
            for(int k=0;k<3;k++)point[k]=base[k]+(((to[k]-base[k])*n)>>2);
            sector=actor_sector(&probe,point[0],point[1],point[2]);probe.room=sector.room;
            if(floor?point[1]<sector.floor:point[1]>sector.ceiling)break;
        }
        memcpy(to,point,sizeof point);to[3]=sector.room;return 0;
    }
    return first==1 && second==1;
}
static void gun_angles(int x,int y,int z,int out[2]){
    out[0]=(int16_t)tr3_angle(z,x);
    while((int16_t)x!=x || (int16_t)y!=y || (int16_t)z!=z){x>>=2;y>>=2;z>>=2;}
    int a=(int16_t)tr3_angle((int)sqrt((double)x*x+(double)z*z),y);
    if((y>0 && a>0) || (y<0 && a<0))a=-a;out[1]=(int16_t)a;
}
#endif

