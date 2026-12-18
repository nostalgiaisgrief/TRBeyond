#ifndef TR4_TEXTURE_ANIMATION_H
#define TR4_TEXTURE_ANIMATION_H
#include <stdint.h>
/* AnimateTextures 480070: normal 30 Hz frames advance two 60 Hz units.
   Rotations happen only while the accumulator exceeds five (not >= five). */
static inline unsigned tr4g_texture_rotation(unsigned ticks,unsigned count){
 return ticks&&count?(unsigned)(((uint64_t)ticks*2-1)/5%count):0;
}
static inline float tr4g_texture_v(float base,unsigned ticks,int speed,int corner){
 unsigned offset=(0u-ticks*(unsigned)speed)&31;
 return (base+offset*(1.f/256))+(corner>=2?.125f:0.f);
}
#endif
