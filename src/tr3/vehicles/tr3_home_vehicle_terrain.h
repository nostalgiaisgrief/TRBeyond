#ifndef TR3_HOME_VEHICLE_TERRAIN_H
#define TR3_HOME_VEHICLE_TERRAIN_H
/* TestHeight 45f640 and CanGetOff 4606a0. Uses the same Home sector
   resolver as Lara, including dynamic door geometry. */
typedef struct {int x,y,z,pitch,yaw,roll,room;} Tr3VehiclePose;
static int tr3_quad_height(const Tr3Home *h,const Tr3VehiclePose *p,int forward,int side,int out[3]){
    out[1]=p->y+((side*sine(p->roll))>>14)-((forward*sine(p->pitch))>>14);
    int c=sine(p->yaw+16384),s=sine(p->yaw);
    out[0]=p->x+((forward*s+side*c)>>14);out[2]=p->z+((forward*c-side*s)>>14);
    Tr3Home probe=*h;probe.room=p->room;Sector sector=actor_sector(&probe,out[0],out[1],out[2]);
    return sector.ceiling==-32512 || out[1]<sector.ceiling?-32512:sector.floor;
}
static int tr3_quad_can_exit(const Tr3Home *h,const Tr3VehiclePose *p,int side){
    int yaw=(int16_t)(p->yaw+(side<0?-16384:16384));
    Tr3Home probe=*h;probe.room=p->room;
    Sector s=actor_sector(&probe,p->x+((512*sine(yaw))>>14),p->y,p->z+((512*sine(yaw+16384))>>14));
    return s.type!=2 && s.type!=3 && s.floor!=-32512 && abs(s.floor-p->y)<=512 && s.ceiling-p->y<=-762 && s.floor-s.ceiling>=762;
}
#endif
