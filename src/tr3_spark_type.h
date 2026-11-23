#ifndef TR3_SPARK_TYPE_H
#define TR3_SPARK_TYPE_H
#include <stdint.h>
typedef struct {
    int x,y,z;
    int16_t vx,vy,vz,gravity,rotation;
    uint16_t flags;
    uint8_t sw,dw,sh,dh,friction,width,height,scalar,sprite;
    int8_t rotation_speed,max_y;
    uint8_t on,sr,sg,sb,dr,dg,db,r,g,b,fade,fade_black,life,start_life,blend,extras,dynamic,fx,node,pad[2];
} Tr3Spark;
#endif
