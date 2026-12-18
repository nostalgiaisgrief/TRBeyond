#ifndef TR3_OBJECT_BOUNDS_H
#define TR3_OBJECT_BOUNDS_H
#include <stdint.h>
/* S_GetObjectBounds 48a4c0. Matrix is original row-major 14-bit fixed point;
   clip is left, top, right, bottom in the original top-left coordinate system. */
static int tr3_object_bounds(const int16_t b[6],const int32_t m[12],int width,int height,int perspective,int near_z,int far_z,int outside,const int clip[4]){
    if(m[11]>=far_z && !outside)return 0;
    int xmin=0x3fffffff,ymin=0x3fffffff,xmax=-0x3fffffff,ymax=-0x3fffffff,count=0;
    for(int k=0;k<8;k++){
        int x=b[(k&1)!=0],y=b[2+((k&2)!=0)],z=b[4+((k&4)!=0)];
        int32_t depth=(int32_t)((uint32_t)m[8]*x+(uint32_t)m[9]*y+(uint32_t)m[10]*z+(uint32_t)m[11]);
        if(depth<=near_z || depth>=far_z)continue;
        int divisor=depth/perspective;
        int px=(int32_t)((uint32_t)m[0]*x+(uint32_t)m[1]*y+(uint32_t)m[2]*z+(uint32_t)m[3])/divisor;
        int py=(int32_t)((uint32_t)m[4]*x+(uint32_t)m[5]*y+(uint32_t)m[6]*z+(uint32_t)m[7])/divisor;
        if(px<xmin)xmin=px;if(px>xmax)xmax=px;if(py<ymin)ymin=py;if(py>ymax)ymax=py;count++;
    }
    xmin+=width/2;xmax+=width/2;ymin+=height/2;ymax+=height/2;
    if(count<8 || xmin<0 || ymin<0 || xmax>width || ymax>height)return -1;
    if(!count || xmin>clip[2] || ymin>clip[3] || xmax<clip[0] || ymax<clip[1])return 0;
    return 1;
}
#endif
