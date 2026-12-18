#ifndef TR3_GLOBE_H
#define TR3_GLOBE_H
#include <stdint.h>
/* Owned table 4c7068, GetWorldOptions 436fc0 and DoGlobeOptions 4878d5. */
static const int16_t tr3_globe_angles[7][4]={{-1536,-7936,1536,85},{1024,-512,-256,87},{2560,21248,-4096,86},{-3328,29440,1024,89},{3072,-20992,6400,85},{-5120,-15360,-18688,88},{0,0,0,0}};
static inline int tr3_globe_turn(int slot,int16_t angles[3]){
 int aligned=0;for(int i=0;i<3;i++){int16_t target=tr3_globe_angles[slot][i],delta=(int16_t)(target-angles[i]);if(delta>=128 || delta<=-128)angles[i]=(int16_t)(angles[i]+(delta>>3));else{angles[i]=target;aligned++;}}return aligned==3;
}
static inline int tr3_globe_worlds(unsigned flags,uint8_t out[6]){
 out[0]=(flags>>5)&1;out[1]=(flags>>6)&1;out[2]=(flags>>8)&1;out[3]=255;out[4]=(flags>>7)&1;out[5]=(out[0] && out[1] && out[2] && out[4])?(flags>>9)&1:255;
 for(int i=0;i<6;i++)if(!out[i])return i;return -1;
}
#endif
