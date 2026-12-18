#ifndef TOMB_LIGHTNING_H
#define TOMB_LIGHTNING_H
#include <stdint.h>
#include <string.h>
#include "../math/fixed.h"
/* DOS DrawLightning 2c050 uses view-space 14-bit fixed-point coordinates.
   Offsets accumulate during a pulse; branch roots are selected by its controller. */
typedef struct TombLightning {
    int32_t offset[3][8][3];
    int branch[2];
    uint32_t random;
} TombLightning;
typedef struct TombLightningSegment {
    int32_t a[3],b[3];
    int branch;
} TombLightningSegment;
static inline unsigned tomb_lightning_random(uint32_t *seed){
    *seed=*seed*UINT32_C(1103515245)+12345;
    return (*seed>>10)&32767;
}
static inline void tomb_lightning_step(TombLightning *bolt){
    for(int path=0;path<3;path++){
        int count=path?8-bolt->branch[path-1]:8;
        for(int i=0;i<count;i++){
            for(int axis=0;axis<3;axis++)
                bolt->offset[path][i][axis]=tomb_long((int64_t)bolt->offset[path][i][axis]+
                    (int)tomb_lightning_random(&bolt->random)*32-524288);
            if(i==count-1)bolt->offset[path][i][1]=0;
        }
    }
}
static inline int tomb_lightning_build(const TombLightning *bolt,const int32_t start[3],
        const int32_t ends[3][3],TombLightningSegment segments[24]){
    int32_t roots[8][3];int used=0;
    for(int path=0;path<3;path++){
        int count=path?8-bolt->branch[path-1]:8;
        int32_t point[3],step[3];
        memcpy(point,path?roots[bolt->branch[path-1]]:start,sizeof point);
        for(int axis=0;axis<3;axis++)step[axis]=tomb_long((int64_t)ends[path][axis]-point[axis])/count;
        for(int i=0;i<count;i++){
            TombLightningSegment *s=segments+used++;s->branch=path!=0;
            memcpy(s->a,point,sizeof point);
            if(i)s->a[1]=tomb_long((int64_t)s->a[1]+bolt->offset[path][i-1][1]);
            for(int axis=0;axis<3;axis++){
                point[axis]=tomb_long((int64_t)point[axis]+step[axis]);
                s->b[axis]=tomb_long((int64_t)point[axis]+bolt->offset[path][i][axis]);
                if(axis!=1)point[axis]=s->b[axis];
            }
            if(!path)memcpy(roots[i],s->b,sizeof s->b);
        }
    }
    return used;
}
#endif
